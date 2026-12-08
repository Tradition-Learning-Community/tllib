#include "acceptance_evidence.hpp"
#include <array>
#include <cassert>
#include <future>
#include <iostream>
#include <latch>
#include <thread>
#include <tllib/runtime/registry.hpp>
#include <tllib/runtime/resources/array_lease.hpp>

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
  p::ProviderRegistry::Builder pb;
  assert(pb.add(registration("cap", "provider", {"resource", gate, {true, false}}, echo())));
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
  assert(fb.add(std::move(f)));
  auto dispatch = fb.freeze();
  assert(dispatch);
  r::Invocation req{feature(), "fixture.op", "data", "corr"};
  assert(
      is_error(dispatch.value_if()->dispatch(req, *registry.value_if(), {}), "PROVIDER_REQUIRED"));
  req.resource_selection = {{"cap", "resource"}};
  auto result = dispatch.value_if()->dispatch(req, *registry.value_if(), {});
  assert(result && *result.value_if() == "data");
  req.resource_selection = {{"wrong", "resource"}};
  assert(is_error(dispatch.value_if()->dispatch(req, *registry.value_if(), {}),
                  "INVALID_RESOURCE_SELECTION"));
}
int main(int argc, char** argv) {
  const std::map<std::string, void (*)()> cases{
      {"explicit_selection", explicit_selection},
      {"aliases_and_expiration", aliases_and_expiration},
      {"metadata_stream_and_cancellation", metadata_stream_and_cancellation},
      {"native_views_and_aligned_rows", native_views_and_aligned_rows},
      {"negative_stride_and_mutability", negative_stride_and_mutability},
      {"feature_dispatch_selection", feature_dispatch_selection}};
  if (argc == 2) {
    cases.at(argv[1])();
    return 0;
  }
  for (const auto& entry : cases) {
    entry.second();
    std::cout << entry.first << " OK\n";
  }
}
