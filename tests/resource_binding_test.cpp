#include "acceptance_evidence.hpp"
#include <array>
#include <cassert>
#include <future>
#include <iostream>
#include <latch>
#include <thread>
#include <tllib/core/operation_contract.hpp>
#include <tllib/runtime/registry.hpp>
#include <tllib/runtime/resources/array_lease.hpp>
#include <tllib/shared/reference_resolution.hpp>
#include <vector>

using namespace tllib;
using namespace tllib::runtime::resources;
namespace p = providers;
namespace r = runtime;
static p::CapabilityId cap(std::string_view id) {
  return *p::CapabilityId::parse(id).value_if();
}
static core::FeatureId feature() {
  return *core::FeatureId::parse("TLC-FC-00-MASTER-003").value_if();
}
static p::ProviderRequest request(std::string cid, std::string id) {
  return {feature(), cap(cid),      "fixture.op",
          "input",   "data",        "8d45656a9384c437bc972e0414735e2b689617c2",
          "corr",    std::move(id), "output"};
}
template <class T> static bool is_error(const core::Result<T>& result, std::string_view code) {
  return !result && result.error_if()->stable_code == code;
}
class Callback final : public p::Provider {
public:
  using Fn = std::function<core::Result<p::ProviderResponse>(const p::ProviderRequest&,
                                                             const r::ExecutionContext&)>;
  explicit Callback(Fn fn) : fn_(std::move(fn)) {}
  core::Result<p::ProviderResponse> invoke(const p::ProviderRequest& req,
                                           const r::ExecutionContext& ctx) const override {
    return fn_(req, ctx);
  }

private:
  Fn fn_;
};
static p::ProviderRegistration registration(std::string cid, std::string pid,
                                            ResourceBinding binding,
                                            std::shared_ptr<const p::Provider> provider) {
  return {{cap(cid), {1, 0, 0}, std::move(pid), "input", "output", "technical fixture", true},
          std::move(provider),
          [](std::string_view) { return true; },
          [](std::string_view) { return true; },
          std::move(binding)};
}
static ResourceAccess access(const std::shared_ptr<const void>& owner, bool concurrent = false) {
  auto result = ResourceAccess::create(owner, concurrent);
  assert(result);
  return std::move(result).take_value();
}
static std::shared_ptr<Callback> echo() {
  return std::make_shared<Callback>(
      [](const auto& req, const auto&) { return p::ProviderResponse{"output", req.payload}; });
}
static void explicit_selection() {
  auto owner_a = std::make_shared<int>(1), owner_b = std::make_shared<int>(2);
  auto a = access(owner_a), b = access(owner_b);
  auto callback = std::make_shared<Callback>([](const auto& req, const auto&) {
    assert(req.configuration.at("selector") == req.resource_id);
    return p::ProviderResponse{"output", req.resource_id};
  });
  p::ProviderRegistry::Builder builder;
  assert(builder.add(registration("cap", "provider-a",
                                  {"a", a, {true, false}, AccessMode::read, {{"selector", "a"}}},
                                  callback)));
  assert(builder.add(registration("cap", "provider-b",
                                  {"b", b, {true, false}, AccessMode::read, {{"selector", "b"}}},
                                  callback)));
  auto registry = builder.freeze();
  assert(registry);
  assert(!registry.value_if()->find(cap("cap")));
  assert(is_error(registry.value_if()->invoke(request("cap", ""), {1, 0, 0}, {}),
                  "PROVIDER_REQUIRED"));
  auto req = request("cap", "b");
  req.configuration["selector"] = "forged";
  auto response = registry.value_if()->invoke(req, {1, 0, 0}, {});
  assert(response && response.value_if()->payload == "b" &&
         response.value_if()->resource_id == "b" &&
         response.value_if()->provider_id == "provider-b");
  req.expected_output_contract = "wrong";
  assert(is_error(registry.value_if()->invoke(req, {1, 0, 0}, {}), "PROVIDER_INCOMPATIBLE"));
  assert(is_error(registry.value_if()->invoke(request("cap", "unknown"), {1, 0, 0}, {}),
                  "PROVIDER_REQUIRED"));
}
static void aliases_and_expiration() {
  auto owner = std::make_shared<int>(1), independent = std::make_shared<int>(2);
  auto a = access(owner), b = access(independent), bad = access(owner);
  std::latch entered(1), release(1);
  auto callback = std::make_shared<Callback>([&](const auto& req, const auto&) {
    entered.count_down();
    release.wait();
    return p::ProviderResponse{"output", req.payload};
  });
  p::ProviderRegistry::Builder builder;
  assert(builder.add(registration("first", "a", {"shared", a, {true, false}}, callback)));
  assert(
      is_error(builder.add(registration("second", "bad", {"shared", bad, {true, false}}, echo())),
               "RESOURCE_ALIAS_MISMATCH"));
  assert(builder.add(registration("second", "b", {"shared", a, {true, false}}, echo())));
  assert(builder.add(registration("second", "c", {"independent", b, {true, false}}, echo())));
  assert(builder.add(registration("denied", "d", {"shared", a, {false, false}}, echo())));
  auto registry = builder.freeze();
  assert(registry);
  auto& reg = *registry.value_if();
  std::thread worker([&] { assert(reg.invoke(request("first", "shared"), {1, 0, 0}, {})); });
  entered.wait();
  owner.reset();
  assert(a.available()); // owner is pinned by the active lease
  assert(is_error(reg.invoke(request("second", "shared"), {1, 0, 0}, {}), "RESOURCE_BUSY"));
  assert(reg.invoke(request("second", "independent"), {1, 0, 0}, {}));
  assert(
      is_error(reg.invoke(request("denied", "shared"), {1, 0, 0}, {}), "RESOURCE_ACCESS_DENIED"));
  release.count_down();
  worker.join();
  assert(!a.available());
  assert(
      is_error(reg.invoke(request("second", "shared"), {1, 0, 0}, {}), "RESOURCE_OWNER_EXPIRED"));
}
static void metadata_stream_and_cancellation() {
  auto owner = std::make_shared<int>(7);
  auto gate = access(owner);
  int calls = 0;
  r::CancellationSource cancellation;
  auto callback = std::make_shared<Callback>([&](const auto& req, const auto&) {
    ++calls;
    cancellation.request_stop();
    return p::ProviderResponse{"output", req.payload};
  });
  p::ProviderRegistry::Builder builder;
  assert(builder.add(registration(
      "stream", "provider",
      {"stream", gate, {true, false}, AccessMode::read, {}, Replayability::non_replayable},
      callback)));
  auto registry = builder.freeze();
  assert(registry);
  const auto& reg = *registry.value_if();
  assert(reg.binding(cap("stream"), "stream")->replayability == Replayability::non_replayable);
  assert(reg.find(cap("stream"), "stream") && calls == 0);
  const auto case_name = "tllib_resource_binding.metadata_stream_and_cancellation";
  tllib::test::emit_acceptance("AF13-T09", case_name);
  r::ExecutionContext ctx;
  ctx.cancellation = cancellation.token();
  assert(
      is_error(reg.invoke(request("stream", "stream"), {1, 0, 0}, ctx), "OUTCOME_INDETERMINATE"));
  assert(calls == 1);
  assert(is_error(reg.invoke(request("stream", "stream"), {1, 0, 0}, ctx), "CANCELLED"));
  assert(calls == 1);
}
static void native_views_and_aligned_rows() {
  auto values =
      std::make_shared<std::array<double, 6>>(std::array<double, 6>{10, 11, 20, 21, 30, 31});
  auto targets =
      std::make_shared<std::array<std::int32_t, 3>>(std::array<std::int32_t, 3>{1, 2, 3});
  auto a = access(values), b = access(targets);
  ResourceBinding data{"data", a, {true, true}}, label{"label", b, {true, false}};
  const std::array<std::size_t, 2> shape{3, 2};
  const std::array<std::ptrdiff_t, 2> strides{16, 8};
  const std::array<std::size_t, 1> target_shape{3};
  const std::array<std::ptrdiff_t, 1> target_strides{4};
  auto x = ArrayLease::borrow_read(data, std::as_bytes(std::span(*values)), 0, core::DType::float64,
                                   shape, strides, {});
  auto y = ArrayLease::borrow_read(label, std::as_bytes(std::span(*targets)), 0, core::DType::int32,
                                   target_shape, target_strides, {});
  assert(x && y &&
         x.value_if()->view().data() == reinterpret_cast<const std::byte*>(values->data()));
  const std::array<std::size_t, 3> indices{2, 0, 2};
  auto selection = AlignedRows::create(std::move(x).take_value(), std::move(y).take_value(),
                                       "partition-a", "partition-a", indices);
  assert(selection && selection.value_if()->indices()[0] == 2 &&
         selection.value_if()->indices()[2] == 2);
  const std::array<std::size_t, 2> selected_row{selection.value_if()->indices()[0], 1};
  auto address = selection.value_if()->data().view().element_data(selected_row);
  assert(address && *address.value_if() == reinterpret_cast<const std::byte*>(&(*values)[5]));
  assert(selection.value_if()->scope() == "partition-a");
  assert(selection.value_if()->data().resource_id() == "data");
  assert(selection.value_if()->targets().resource_id() == "label");
  for (const auto row : selection.value_if()->indices()) {
    const std::array<std::size_t, 1> target_index{row};
    const auto target = selection.value_if()->targets().view().element_data(target_index);
    assert(target && *target.value_if() == reinterpret_cast<const std::byte*>(&(*targets)[row]));
  }
  auto y_owner = targets;
  targets.reset();
  y_owner.reset();
  assert(b.available());
  tllib::test::emit_acceptance("AF13-T07", "tllib_resource_binding.native_views_and_aligned_rows");
}
static void negative_stride_and_mutability() {
  auto values = std::make_shared<std::array<double, 3>>(std::array<double, 3>{1, 2, 3});
  auto gate = access(values);
  ResourceBinding read{"data", gate, {true, false}},
      write{"data", gate, {true, true}, AccessMode::write};
  const std::array<std::size_t, 1> shape{3};
  const std::array<std::ptrdiff_t, 1> strides{-8};
  {
    auto view = ArrayLease::borrow_read(read, std::as_bytes(std::span(*values)), 16,
                                        core::DType::float64, shape, strides, {});
    assert(view && view.value_if()->view().origin_offset() == 16 &&
           view.value_if()->view().allocation_size() == 24);
    const std::array<std::size_t, 1> index{2};
    auto pos = view.value_if()->view().byte_offset(index);
    assert(pos && *pos.value_if() == 0);
    auto ptr = view.value_if()->view().element_data(index);
    assert(ptr && *ptr.value_if() == reinterpret_cast<const std::byte*>(values->data()));
    assert(is_error(ArrayLease::borrow_write(write, std::as_writable_bytes(std::span(*values)), 16,
                                             core::DType::float64, shape, strides, {}),
                    "RESOURCE_BUSY"));
  }
  assert(is_error(ArrayLease::borrow_read(read, std::as_bytes(std::span(*values)), 0,
                                          core::DType::float64, shape, strides, {}),
                  "BUFFER_OUT_OF_RANGE"));
  assert(is_error(ArrayLease::borrow_write(write, std::as_writable_bytes(std::span(*values)), 16,
                                           core::DType::float64, shape, strides, {}),
                  "BUFFER_ALIASING"));
}
static void feature_dispatch_selection() {
  class Handler final : public r::FeatureHandler {
    core::Result<std::string> execute(const r::Invocation& request, r::ProviderAccess& providers,
                                      const r::ExecutionContext&) const override {
      auto result = providers.invoke(cap("cap"), request.payload);
      if (!result)
        return *result.error_if();
      return result.value_if()->payload;
    }
  };
  auto owner = std::make_shared<int>(1);
  auto gate = access(owner);
  std::vector<std::string> calls;
  auto provider = std::make_shared<Callback>([&](const auto& req, const auto&) {
    calls.push_back(req.feature_id.str());
    return p::ProviderResponse{"output", req.payload};
  });
  p::ProviderRegistry::Builder pb;
  assert(pb.add(registration("cap", "provider", {"resource", gate, {true, false}}, provider)));
  auto registry = pb.freeze();
  assert(registry);
  auto fingerprint =
      *core::Fingerprint::parse("8d45656a9384c437bc972e0414735e2b689617c2").value_if();
  r::FeatureRegistry::Builder fb(fingerprint);
  r::FeatureImplementation f{feature(),
                             *core::DomainId::parse("master").value_if(),
                             {1, 0, 0},
                             fingerprint,
                             core::ExecutionStatus::conditionally_executable,
                             "fixture",
                             "fixture.op",
                             {{cap("cap"), {1, 0, 0}, "input", "output"}},
                             {},
                             std::make_shared<Handler>(),
                             [](std::string_view) { return true; },
                             [](std::string_view) { return true; },
                             true,
                             core::PackageStatus::finalized,
                             core::ScientificStatus::external_provider_required};
  auto second = f;
  second.id = *core::FeatureId::parse("TLC-FC-00-MASTER-007").value_if();
  auto incompatible = f;
  incompatible.id = *core::FeatureId::parse("TLC-FC-00-MASTER-008").value_if();
  incompatible.capabilities.front().version = {2, 0, 0};
  auto wrong_contract = f;
  wrong_contract.id = *core::FeatureId::parse("TLC-FC-00-MASTER-009").value_if();
  wrong_contract.capabilities.front().input_contract = "different";
  assert(fb.add(std::move(f)));
  assert(fb.add(second));
  assert(fb.add(incompatible));
  assert(fb.add(wrong_contract));
  auto dispatch = fb.freeze();
  assert(dispatch);
  r::Invocation req{feature(), "fixture.op", "data", "corr"};
  assert(
      is_error(dispatch.value_if()->dispatch(req, *registry.value_if(), {}), "PROVIDER_REQUIRED"));
  req.resource_selection = {{"cap", "resource"}};
  auto result = dispatch.value_if()->dispatch(req, *registry.value_if(), {});
  assert(result && *result.value_if() == "data");
  req.feature_id = second.id;
  const auto reused = dispatch.value_if()->dispatch(req, *registry.value_if(), {});
  assert(reused && *reused.value_if() == "data");
  req.feature_id = incompatible.id;
  assert(is_error(dispatch.value_if()->dispatch(req, *registry.value_if(), {}),
                  "PROVIDER_INCOMPATIBLE"));
  req.feature_id = wrong_contract.id;
  assert(is_error(dispatch.value_if()->dispatch(req, *registry.value_if(), {}),
                  "PROVIDER_INCOMPATIBLE"));
  req.feature_id = second.id;
  req.resource_selection = {{"wrong", "resource"}};
  assert(is_error(dispatch.value_if()->dispatch(req, *registry.value_if(), {}),
                  "INVALID_RESOURCE_SELECTION"));
  assert((calls == std::vector<std::string>{feature().str(), second.id.str()}));

  // PC11: pure native invocation uses the typed signature, not a bytes port.
  const core::RepresentationSignature scalar{
      {"fixture-space", "fixture-basis", "fixture-domain", "fixture-unit", "fixture-convention"},
      {},
      "int32"};
  const core::OperationContract pure{
      "fixture.pure", {{"input", scalar}}, {}, {{"output", scalar}}, core::OperationEffect::pure};
  int local_calls = 0;
  auto local = [&](std::int32_t value) -> core::Result<std::int32_t> {
    ++local_calls;
    return value + 1;
  };
  const auto local_result = core::invoke_local_pure<std::int32_t>(pure, pure, {}, local, 2);
  assert(local_result && *local_result.value_if() == 3 && local_calls == 1);
  auto nonlocal = pure;
  nonlocal.effect = core::OperationEffect::external;
  assert(!core::invoke_local_pure<std::int32_t>(pure, nonlocal, {}, local, 2));
  auto wrong_domain = pure;
  wrong_domain.inputs.front().representation.space.domain = "other-domain";
  assert(!core::invoke_local_pure<std::int32_t>(pure, wrong_domain, {}, local, 2));
  assert(local_calls == 1 && calls.size() == 2);
  tllib::test::emit_acceptance("AF13-T18", "tllib_resource_binding.feature_dispatch_selection");
}
// Design fixtures: model internals and scientific acquisition are deliberately
// not inferred from host resources, and no scientific effect is simulated.
static void shared_reference_unavailable() {
  const shared::ScientificReference reference{"fixtures/external", "shared-source", {}, {}, {}, {}};
  const shared::OpaqueValue carrier_a{"fixture.carrier", "retained-a", reference, {}};
  const shared::OpaqueValue carrier_b{"fixture.carrier", "retained-b", reference, {}};
  const auto before_a = carrier_a.canonical();
  const auto before_b = carrier_b.canonical();
  auto source = std::make_shared<shared::OpaqueValue>(
      shared::OpaqueValue{"fixture.source", "external-content", reference, {}});
  const auto gate = access(source);
  const std::weak_ptr<const shared::OpaqueValue> weak = source;
  int calls = 0;
  shared::DocumentaryResolver resolver =
      [&](const auto& requested) -> core::Result<shared::OpaqueValue> {
    auto lease = gate.acquire(AccessMode::read, {true, false}, {});
    if (!lease)
      return *lease.error_if();
    auto retained = weak.lock();
    assert(retained && requested == retained->source_reference);
    ++calls;
    return *retained;
  };
  auto observed_a = shared::resolve_documentary_reference(carrier_a.source_reference, resolver);
  auto observed_b = shared::resolve_documentary_reference(carrier_b.source_reference, resolver);
  assert(observed_a && observed_b && calls == 2);
  assert(observed_a.value_if()->canonical() == observed_b.value_if()->canonical());
  const auto previous_observation = observed_a.value_if()->canonical();
  source.reset();
  assert(!gate.available());
  assert(is_error(shared::resolve_documentary_reference(carrier_a.source_reference, resolver),
                  "RESOURCE_OWNER_EXPIRED"));
  assert(is_error(shared::resolve_documentary_reference(carrier_b.source_reference, resolver),
                  "RESOURCE_OWNER_EXPIRED"));
  assert(calls == 2);
  assert(carrier_a.canonical() == before_a && carrier_b.canonical() == before_b);
  assert(observed_a.value_if()->canonical() == previous_observation);
  const auto testcase = "tllib_resource_binding.shared_reference_unavailable";
  tllib::test::emit_acceptance("AF11-T19", testcase);
  tllib::test::emit_acceptance("AF13-T05", testcase);
}

static void opaque_host_and_restricted_access() {
  // The host offers only an operation. There is no weights/activations/schemes API.
  using HostOperation = std::function<std::string(std::string_view)>;
  auto model = std::make_shared<HostOperation>(
      [](std::string_view input) { return std::string(input.rbegin(), input.rend()); });
  auto independent =
      std::make_shared<HostOperation>([](std::string_view input) { return std::string(input); });
  const auto shared_gate = access(model);
  const auto independent_gate = access(independent);
  const std::weak_ptr<const HostOperation> model_handle = model;
  const std::weak_ptr<const HostOperation> other_handle = independent;
  int model_calls = 0, independent_calls = 0;
  auto model_provider = std::make_shared<Callback>([&](const auto& req, const auto&) {
    const auto host = model_handle.lock();
    assert(host && req.resource_id == "D0-resource");
    ++model_calls;
    return p::ProviderResponse{"output", (*host)(req.payload)};
  });
  auto other_provider = std::make_shared<Callback>([&](const auto& req, const auto&) {
    const auto host = other_handle.lock();
    assert(host && req.resource_id == "D1-resource");
    ++independent_calls;
    return p::ProviderResponse{"output", (*host)(req.payload)};
  });
  p::ProviderRegistry::Builder builder;
  assert(builder.add(registration("offered", "model", {"D0-resource", shared_gate, {true, false}},
                                  model_provider)));
  assert(builder.add(registration("restricted", "denied",
                                  {"D0-resource", shared_gate, {false, false}}, model_provider)));
  assert(builder.add(registration(
      "restricted", "other", {"D1-resource", independent_gate, {true, false}}, other_provider)));
  const auto registry = builder.freeze();
  assert(registry);
  const auto& reg = *registry.value_if();
  assert(reg.binding(cap("offered"), "D0-resource")->access.available());
  assert(!reg.find(cap("absent"), "D0-resource"));
  assert(
      is_error(reg.invoke(request("absent", "D0-resource"), {1, 0, 0}, {}), "PROVIDER_REQUIRED"));
  auto incompatible = request("offered", "D0-resource");
  incompatible.expected_output_contract = "other-output";
  assert(is_error(reg.invoke(incompatible, {1, 0, 0}, {}), "PROVIDER_INCOMPATIBLE"));
  assert(is_error(reg.invoke(request("offered", "D0-resource"), {2, 0, 0}, {}),
                  "PROVIDER_INCOMPATIBLE"));
  assert(is_error(reg.invoke(request("restricted", "D0-resource"), {1, 0, 0}, {}),
                  "RESOURCE_ACCESS_DENIED"));
  assert(model_calls == 0 && independent_calls == 0);
  // Retain a caller-supplied opaque record; absence of an internal observation
  // is not evidence that the Disciple has no acquisitions.
  const shared::ScientificReference reference{"fixtures/acquired", "record", {}, {}, {}, {}};
  const shared::OpaqueValue retained{"fixture.acquired-record", "supplied", reference, {}};
  const auto before = retained.canonical();
  const auto predicted = reg.invoke(request("offered", "D0-resource"), {1, 0, 0}, {});
  assert(predicted && predicted.value_if()->payload == "atad" && model_calls == 1);
  assert(predicted.value_if()->provider_id == "model" && !predicted.value_if()->evaluation_status);
  const auto other = reg.invoke(request("restricted", "D1-resource"), {1, 0, 0}, {});
  assert(other && other.value_if()->payload == "data" && independent_calls == 1);
  assert(other.value_if()->resource_id == "D1-resource" && !other.value_if()->evaluation_status);
  assert(retained.canonical() == before);
  const auto testcase = "tllib_resource_binding.opaque_host_and_restricted_access";
  tllib::test::emit_acceptance("AF13-T06", testcase);
  tllib::test::emit_acceptance("AF13-T14", testcase);
  tllib::test::emit_acceptance("AF14-T41", testcase);
  tllib::test::emit_acceptance("AF16-T23", testcase);
}

static void strided_and_higher_rank_host() {
  auto values = std::make_shared<std::array<std::int32_t, 8>>(
      std::array<std::int32_t, 8>{0, 1, 2, 3, 4, 5, 6, 7});
  const auto gate = access(values);
  const ResourceBinding binding{"tensor", gate, {true, false}};
  const std::array<std::size_t, 2> shape{2, 2};
  const std::array<std::ptrdiff_t, 2> strides{4 * sizeof(std::int32_t), 2 * sizeof(std::int32_t)};
  {
    auto view = ArrayLease::borrow_read(binding, std::as_bytes(std::span(*values)), 0,
                                        core::DType::int32, shape, strides, {});
    assert(view && view.value_if()->view().layout() == core::Layout::strided);
    const std::array<std::size_t, 2> index{1, 1};
    const auto element = view.value_if()->view().element_data(index);
    assert(element && *element.value_if() == reinterpret_cast<const std::byte*>(&(*values)[6]));
    assert(!view.value_if()->view().writable());
  }
  const std::array<std::size_t, 3> shape3{2, 2, 2};
  const std::array<std::ptrdiff_t, 3> strides3{4 * sizeof(std::int32_t), 2 * sizeof(std::int32_t),
                                               sizeof(std::int32_t)};
  assert(is_error(ArrayLease::borrow_read(binding, std::as_bytes(std::span(*values)), 0,
                                          core::DType::int32, shape3, strides3, {}),
                  "INVALID_SHAPE"));
  // The higher-rank resource stays in its own backend. The only exchange is
  // the explicitly chosen operation's scalar result, not a copied tensor.
  const std::weak_ptr<const std::array<std::int32_t, 8>> handle = values;
  int calls = 0;
  auto lookup = std::make_shared<Callback>([&](const auto& req, const auto&) {
    const auto tensor = handle.lock();
    assert(tensor && req.resource_id == "tensor");
    ++calls;
    return p::ProviderResponse{"output", std::to_string((*tensor)[5])};
  });
  p::ProviderRegistry::Builder builder;
  assert(builder.add(registration("rank3.lookup", "backend", binding, lookup)));
  const auto registry = builder.freeze();
  assert(registry);
  const auto& reg = *registry.value_if();
  assert(
      is_error(reg.invoke(request("gpu.transfer", "tensor"), {1, 0, 0}, {}), "PROVIDER_REQUIRED"));
  assert(calls == 0);
  const auto original = *values;
  const auto result = reg.invoke(request("rank3.lookup", "tensor"), {1, 0, 0}, {});
  assert(result && result.value_if()->payload == "5" && calls == 1);
  assert(*values == original);
  const auto testcase = "tllib_resource_binding.strided_and_higher_rank_host";
  tllib::test::emit_acceptance("AF12-T31", testcase);
  tllib::test::emit_acceptance("AF13-T27", testcase);
}

static void shared_mutable_capabilities() {
  struct HostModel {
    int revision;
    int value;
  };
  auto model = std::make_shared<HostModel>(HostModel{1, 7});
  auto independent = std::make_shared<HostModel>(HostModel{1, 9});
  const auto gate = access(model);
  const auto other_gate = access(independent);
  const std::weak_ptr<const HostModel> handle = model;
  int read_calls = 0, write_callbacks = 0;
  auto read = std::make_shared<Callback>([&](const auto&, const auto&) {
    const auto host = handle.lock();
    assert(host);
    ++read_calls;
    return p::ProviderResponse{"output",
                               std::to_string(host->revision) + ":" + std::to_string(host->value)};
  });
  auto write = std::make_shared<Callback>([&](const auto& req, const auto&) {
    ++write_callbacks;
    return p::ProviderResponse{"output", req.payload};
  });
  p::ProviderRegistry::Builder builder;
  assert(builder.add(registration("read", "reader", {"model", gate, {true, false}}, read)));
  assert(builder.add(
      registration("read-other", "other-reader", {"model", gate, {true, false}}, read)));
  assert(builder.add(registration("write-a", "writer-a",
                                  {"model", gate, {true, true}, AccessMode::write}, write)));
  assert(builder.add(registration("write-b", "writer-b",
                                  {"model", gate, {true, true}, AccessMode::write}, write)));
  assert(builder.add(registration("write-b", "independent-writer",
                                  {"independent", other_gate, {true, true}, AccessMode::write},
                                  write)));
  const auto registry = builder.freeze();
  assert(registry);
  const auto& reg = *registry.value_if();
  const auto* a = reg.binding(cap("write-a"), "model");
  const auto* b = reg.binding(cap("write-b"), "model");
  const auto* other = reg.binding(cap("write-b"), "independent");
  assert(a && b && other && a->access.same_resource(b->access));
  assert(!a->access.same_resource(other->access));
  const auto initial = reg.invoke(request("read", "model"), {1, 0, 0}, {});
  const auto initial_other = reg.invoke(request("read-other", "model"), {1, 0, 0}, {});
  assert(initial && initial.value_if()->payload == "1:7");
  assert(initial_other && initial_other.value_if()->payload == "1:7" && read_calls == 2);
  // No external mutation can bypass #351. The following updates are local,
  // host-owned fixture operations protected by the declared resource leases.
  assert(is_error(reg.invoke(request("write-a", "model"), {1, 0, 0}, {}),
                  "EXTERNAL_MUTATION_UNSUPPORTED"));
  assert(is_error(reg.invoke(request("write-b", "model"), {1, 0, 0}, {}),
                  "EXTERNAL_MUTATION_UNSUPPORTED"));
  assert(write_callbacks == 0);
  std::latch writer_held(1), release_writer(1);
  std::jthread worker([&] {
    auto lease = a->access.acquire(a->mode, a->rights, {});
    assert(lease);
    model->revision = 2;
    model->value = 11;
    writer_held.count_down();
    release_writer.wait();
  });
  writer_held.wait();
  assert(is_error(b->access.acquire(b->mode, b->rights, {}), "RESOURCE_BUSY"));
  assert(is_error(reg.invoke(request("read", "model"), {1, 0, 0}, {}), "RESOURCE_BUSY"));
  assert(is_error(reg.invoke(request("read-other", "model"), {1, 0, 0}, {}), "RESOURCE_BUSY"));
  assert(read_calls == 2);
  {
    auto lease = other->access.acquire(other->mode, other->rights, {});
    assert(lease);
    independent->value = 10;
  }
  release_writer.count_down();
  worker.join();
  {
    auto lease = b->access.acquire(b->mode, b->rights, {});
    assert(lease && model->revision == 2 && model->value == 11);
    model->revision = 3;
    model->value = 12;
    assert(is_error(a->access.acquire(a->mode, a->rights, {}), "RESOURCE_BUSY"));
  }
  const auto observed = reg.invoke(request("read", "model"), {1, 0, 0}, {});
  const auto observed_other = reg.invoke(request("read-other", "model"), {1, 0, 0}, {});
  assert(observed && observed.value_if()->payload == "3:12");
  assert(observed_other && observed_other.value_if()->payload == "3:12" && read_calls == 4);
  assert(initial.value_if()->payload == "1:7" && initial_other.value_if()->payload == "1:7");
  // A read lease on one capability excludes writes on both aliases.
  {
    const auto* reader = reg.binding(cap("read-other"), "model");
    assert(reader);
    auto lease = reader->access.acquire(reader->mode, reader->rights, {});
    assert(lease);
    assert(is_error(a->access.acquire(a->mode, a->rights, {}), "RESOURCE_BUSY"));
    assert(is_error(b->access.acquire(b->mode, b->rights, {}), "RESOURCE_BUSY"));
  }
  assert(independent->revision == 1 && independent->value == 10 && write_callbacks == 0);
  const auto testcase = "tllib_resource_binding.shared_mutable_capabilities";
  tllib::test::emit_acceptance("AF13-T29", testcase);
  tllib::test::emit_acceptance("AF13-T30", testcase);
  tllib::test::emit_acceptance("AF16-T03", testcase);
}

int main(int argc, char** argv) {
  const std::map<std::string, void (*)()> cases{
      {"explicit_selection", explicit_selection},
      {"aliases_and_expiration", aliases_and_expiration},
      {"metadata_stream_and_cancellation", metadata_stream_and_cancellation},
      {"native_views_and_aligned_rows", native_views_and_aligned_rows},
      {"negative_stride_and_mutability", negative_stride_and_mutability},
      {"feature_dispatch_selection", feature_dispatch_selection},
      {"shared_reference_unavailable", shared_reference_unavailable},
      {"opaque_host_and_restricted_access", opaque_host_and_restricted_access},
      {"strided_and_higher_rank_host", strided_and_higher_rank_host},
      {"shared_mutable_capabilities", shared_mutable_capabilities}};
  if (argc == 2) {
    cases.at(argv[1])();
    return 0;
  }
  for (const auto& entry : cases) {
    entry.second();
    std::cout << entry.first << " OK\n";
  }
}
