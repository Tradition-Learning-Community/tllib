// Out-of-tree installed-package smoke, using public API only.
// The inputs are technical fixtures, not scientific observations.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <tllib/domains/cohort/metrics.hpp>
#include <tllib/domains/evaluation/health.hpp>
#include <tllib/domains/expansion/resistance.hpp>
#include <tllib/domains/fairness/contextual_threshold.hpp>
#include <tllib/domains/master/opaque_examination.hpp>
#include <tllib/domains/message/preexistence.hpp>
#include <tllib/domains/robustness/health_threshold.hpp>
#include <tllib/domains/scientific_boundaries/boundaries.hpp>
#include <tllib/domains/situated_examination.hpp>
#include <tllib/runtime/resources/array_lease.hpp>

namespace {
using namespace tllib;
namespace master = domains::master;
namespace p = providers;
namespace rs = runtime::resources;

void require(bool condition, std::string_view label) {
  if (!condition) {
    std::cerr << label << '\n';
    std::exit(1);
  }
}
template <class T> void error_is(const core::Result<T>& result, std::string_view code) {
  require(!result && result.error_if()->stable_code == code, code);
}
shared::ScientificReference reference(std::string id) {
  return {"fixture/m01-consumer", std::move(id), {}, {}, std::string(generated::specs_commit), {}};
}

void message_claim() {
  using namespace domains::message;
  const shared::ScientificReference source{"maths/07-message/message.md",
                                           "TLC-SO-MESSAGE-013",
                                           "Nature du Message fondamental",
                                           "Préexistence du Message",
                                           {},
                                           shared::LineRange{58, 60}};
  shared::Traceability trace;
  trace.categories[0].push_back(source);
  const std::array<std::string_view, 6> paths{
      "registry/math-contracts/TLC-FC-07-MESSAGE-002/contract.yaml",
      "registry/ir/TLC-FC-07-MESSAGE-002/ir.yaml",
      "registry/optimized-ir/message/TLC-FC-07-MESSAGE-002/ir.yaml",
      "registry/algorithms/message/TLC-FC-07-MESSAGE-002/algorithm.yaml",
      "registry/test-plans/TLC-FC-07-MESSAGE-002/test-plan.yaml",
      "registry/oracles/message/TLC-FC-07-MESSAGE-002/oracle.yaml"};
  for (std::size_t i = 0; i < paths.size(); ++i)
    trace.categories[i + 1].push_back({std::string(paths[i]), {}, {}, {}, {}, {}});
  for (auto file : {"feature-status.yaml", "module-specification.yaml", "patterns.yaml",
                    "implementation-tasks.yaml", "decision-required.yaml", "manifest.yaml"})
    trace.categories[7].push_back(
        {std::string("registry/domain-finalization/message/") + file, {}, {}, {}, {}, {}});
  PreexistenceEvidence request{"TLC-FC-07-MESSAGE-002",
                               "TLC-SO-MESSAGE-013",
                               source,
                               {"TLC-SO-MESSAGE-013", std::string("a\0b", 3), source, {}},
                               trace,
                               "unevaluated_candidate",
                               false};
  const auto claim = register_message_preexistence_claim(request);
  require(claim && claim.value_if()->verification_status() == "unavailable_without_oracle",
          "T-A: claim");
  const auto wire = claim.value_if()->canonical();
  const auto restored = UnevaluatedPreexistenceClaim::from_wire(wire);
  require(restored && restored.value_if()->canonical() == wire, "T-A: exact round-trip");
  request.evaluation_requested = true;
  error_is(register_message_preexistence_claim(request), "OracleEvaluationRequested");
}

void local_operations() {
  std::array<double, 12> a{}, b{}, zero{};
  a[0] = 3.;
  a[1] = 4.;
  b[0] = 4.;
  b[1] = 3.;
  const auto metrics = domains::cohort::cohort_metrics(a, b);
  require(metrics && std::abs(metrics.value_if()->euclidean_distance - std::sqrt(2.)) < 1e-14 &&
              std::abs(metrics.value_if()->cosine_similarity - 24. / 25.) < 1e-14,
          "T-C: cohort");
  error_is(domains::cohort::cohort_metrics(a, zero), "ZeroCosineNorm");
  const auto health = domains::evaluation::system_health({1., 2., 3., 4., 5., 2., 3., 4., 5., 6.});
  require(health && *health.value_if() == 70., "T-C: health");
  error_is(domains::evaluation::system_health({}), "HealthMetricOperandRequired");
  const auto equal = domains::fairness::assess_fairness_017(.6);
  const auto above = domains::fairness::assess_fairness_017(.61);
  const auto robust_equal = domains::robustness::evaluate_robustness_034(.75);
  const auto robust_above = domains::robustness::evaluate_robustness_034(.7500001);
  require(equal && !*equal.value_if() && above && *above.value_if() && robust_equal &&
              !*robust_equal.value_if() && robust_above && *robust_above.value_if(),
          "T-D: strict predicates");
  const auto resistance = domains::expansion::resistance_total({1., 2., 3., 4.});
  require(resistance && *resistance.value_if() == 10., "T-F: four supplied operands");
  error_is(domains::expansion::resistance_total({1., 2., 3., {}}), "ResistanceOperandUnavailable");
}

shared::ReferenceCollection references(std::initializer_list<std::string_view> ids) {
  shared::ReferenceCollection out;
  out.kind = shared::CollectionKind::ordered_set;
  out.minimum = ids.size();
  out.maximum = ids.size();
  out.membership = "exact";
  out.ordering = "required";
  out.duplicates = "forbidden";
  for (const auto id : ids)
    out.members.emplace_back(reference(std::string(id)));
  return out;
}

class Echo final : public p::Provider {
public:
  mutable int calls = 0;
  core::Result<p::ProviderResponse> invoke(const p::ProviderRequest& request,
                                           const runtime::ExecutionContext&) const override {
    ++calls;
    require(request.operation_id == "EVALUATE-ADMISSIBLE-MASTER-CONSTRAINTS" &&
                request.examination.reference_bundle && request.examination.external_symbol,
            "T-E: context");
    return p::ProviderResponse{"fixture.output", request.payload, {}, {}, "unresolved"};
  }
};

void provider_and_resource() {
  const auto fid = core::FeatureId::parse("TLC-FC-00-MASTER-003");
  require(bool(fid), "T-E: feature");
  master::OpaqueExaminationRequest request{
      *fid.value_if(),
      references({"TLC-SO-MASTER-007", "TLC-SO-MASTER-032", "TLC-SO-MASTER-033"}),
      references({"TLC-SR-MASTER-006", "TLC-SR-MASTER-030"}),
      {},
      {}};
  request.source_provenance.categories[0].push_back(reference("MASTER-003"));
  request.opaque_inputs =
      shared::OpaqueValue{"fixture.opaque", std::string("a\0b", 3), reference("input"), "bytes"};
  auto owner = std::make_shared<std::array<std::int32_t, 2>>(std::array<std::int32_t, 2>{4, 8});
  const auto access = rs::ResourceAccess::create(owner);
  require(bool(access), "resource owner");
  const rs::ResourceBinding binding{"fixture.resource", *access.value_if(), {true, false}};
  const std::array<std::size_t, 1> shape{2};
  const std::array<std::ptrdiff_t, 1> strides{sizeof(std::int32_t)};
  {
    const auto lease = rs::ArrayLease::borrow_read(binding, std::as_bytes(std::span(*owner)), 0,
                                                   core::DType::int32, shape, strides, {});
    require(lease && lease.value_if()->view().shape()[0] == 2 &&
                !lease.value_if()->view().writable(),
            "resource view");
  }
  error_is(binding.access.acquire(rs::AccessMode::write, binding.rights, {}),
           "RESOURCE_ACCESS_DENIED");

  const auto capability = p::CapabilityId::parse("fixture.examination");
  require(bool(capability), "capability identity");
  auto echo = std::make_shared<Echo>();
  p::ProviderRegistry::Builder builder;
  require(bool(builder.add({{*capability.value_if(),
                             {1, 0, 0},
                             "fixture.echo",
                             "fixture.input",
                             "fixture.output",
                             "fixture only",
                             false},
                            echo,
                            [](std::string_view) { return true; },
                            [](std::string_view) { return true; },
                            binding})),
          "T-E: provider registration");
  const auto registry = builder.freeze();
  require(bool(registry), "T-E: registry");
  const master::OpaqueEvaluationSelection selection{
      {*capability.value_if(), {1, 0, 0}, "fixture.input", "fixture.output"}, "fixture.resource"};
  const master::SuppliedReadOnlySymbol symbol{"community", reference("community")};
  const auto& reg = *registry.value_if();
  const auto unresolved = master::examine_opaque(fid.value_if()->str(), request,
                                                 master::ExaminationMode::unresolved, reg, {});
  require(unresolved && !unresolved.value_if()->provider_response() && echo->calls == 0,
          "T-E: inspection without invocation");
  error_is(master::examine_opaque(fid.value_if()->str(), request,
                                  master::ExaminationMode::evaluated, reg, {}, selection),
           "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE");
  const auto observed =
      master::examine_opaque(fid.value_if()->str(), request, master::ExaminationMode::evaluated,
                             reg, {}, selection, symbol);
  require(observed && echo->calls == 1 && observed.value_if()->provider_response() &&
              observed.value_if()->provider_response()->payload == std::string("a\0b", 3) &&
              observed.value_if()->descriptor().canonical() ==
                  unresolved.value_if()->descriptor().canonical(),
          "T-E: opaque result with selected resource");
}

void declarations_and_revisions() {
  namespace sb = domains::scientific_boundaries;
  const auto boundary_id = core::FeatureId::parse("TLC-FC-17-CASCADE-TRANSMISSION-040");
  require(bool(boundary_id), "boundary identity");
  const auto boundary = sb::inspect(*boundary_id.value_if());
  require(boundary && boundary.value_if()->dependencies.unresolved == std::vector<int>{4} &&
              boundary.value_if()->feature_scientific_unresolved.empty(),
          "documentary dependency scope");
  error_is(sb::request_execution(*boundary_id.value_if()), "ScientificBoundaryUnresolved");

  namespace ex = examination;
  const state::InstanceRef subject{{"fixture-system"},
                                   {state::InstanceKind::individual, "subject"}};
  state::Situation situation({"fixture-system"}, "authority");
  const state::RecordData first{state::InstanceData{}, "first"};
  const state::RecordData second{state::InstanceData{}, "second"};
  const auto created = situation.apply({{}, {{{subject, {}}, first}}}, {});
  require(bool(created), "revision creation");
  const auto previous = created.value_if()->current(subject);
  require(bool(previous), "revision reference");
  const auto revision = (*previous.value_if())->ref;
  require(bool(situation.apply({{}, {{{subject, revision}, second}}}, {})), "revision update");
  const auto view = situation.inspect();
  const auto id = core::FeatureId::parse("TLC-FC-21-FAIRNESS-017");
  const auto snapshot = core::Fingerprint::parse(generated::specs_commit);
  require(id && snapshot, "examination identity");
  const ex::Scope scope{*id.value_if(),
                        *snapshot.value_if(),
                        {1, 0, 0},
                        reference("subject"),
                        reference("property"),
                        reference("rule"),
                        reference("domain"),
                        "fixture",
                        {}};
  ex::Request request{scope,
                      core::ExecutionStatus::executable,
                      ex::Mode::evaluate,
                      {"property", "opaque", scope.property, {}}};
  const ex::SituatedScope target{scope, revision};
  const core::OperationContract operation{
      "fixture.predicate", {}, {}, {}, core::OperationEffect::pure};
  int calls = 0;
  const auto result = ex::examine_situated_predicate(
      request, target, target, view, reference("method"), operation, operation, {},
      [&](const state::Revision& value) -> core::Result<bool> {
        ++calls;
        require(value.ref == revision && value.data->provenance == "first", "revision retained");
        return false;
      });
  require(result && result.value_if()->examination.conclusion == ex::Conclusion::refuted &&
              calls == 1 && situation.inspect().publication() == view.publication(),
          "contextual examination without mutation");
}
} // namespace

int main() {
  message_claim();
  local_operations();
  provider_and_resource();
  declarations_and_revisions();
  std::cout
      << "M01 installed C++ T-A through T-F and contextual resource/reference recipe passed\n";
}
