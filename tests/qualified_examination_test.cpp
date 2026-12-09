#include "acceptance_evidence.hpp"
#include <cassert>
#include <tllib/domains/qualified_examination.hpp>
#include <tllib/shared/expression.hpp>

using namespace tllib;
using namespace tllib::examination;

int main() {
  auto reference = [](const char* id) {
    return shared::ScientificReference{"fixtures/pc29", std::string(id), {}, {}, {}, {}};
  };
  const auto id = core::FeatureId::parse("TLC-FC-21-FAIRNESS-017");
  const auto snapshot = core::Fingerprint::parse(generated::specs_commit);
  assert(id && snapshot);
  Request request{{*id.value_if(),
                   *snapshot.value_if(),
                   {1, 0, 0},
                   reference("subject"),
                   reference("property"),
                   reference("rule"),
                   reference("domain"),
                   "occurrence",
                   "revision"},
                  core::ExecutionStatus::executable,
                  Mode::evaluate,
                  {"property", "opaque", reference("property"), {}}};
  core::OperationContract expected{
      "predicate",
      {{"input", {{"space", "basis", "domain", "unit", "convention"}, {}, "float64"}}},
      {},
      {{"result", {{"bool-space", "basis", "domain", "unit", "convention"}, {}, "bool"}}},
      core::OperationEffect::pure};
  auto actual = expected;
  int calls = 0;
  auto evaluate = [&]() -> core::Result<bool> {
    ++calls;
    return false;
  };
  auto run = [&](const runtime::ExecutionContext& context = {}) {
    return examine_qualified_predicate(request, request.scope, reference("method"), expected,
                                       actual, context, evaluate);
  };
  actual.inputs.front().representation.space.unit = "other";
  assert(!run() && calls == 0);
  actual = expected;
  actual.outputs.front().representation.shape = {2};
  assert(!run() && calls == 0);
  actual = expected;
  actual.identity = "other";
  assert(!run() && calls == 0);
  actual = expected;
  actual.effect = expected.effect = core::OperationEffect::writes;
  assert(!run() && calls == 0);
  actual.effect = expected.effect = core::OperationEffect::pure;
  runtime::CancellationSource cancellation;
  cancellation.request_stop();
  runtime::ExecutionContext cancelled;
  cancelled.cancellation = cancellation.token();
  assert(!run(cancelled) && calls == 0);
  request.mode = Mode::inspect;
  auto inspection = run();
  assert(inspection && inspection.value_if()->conclusion == Conclusion::not_examined && calls == 0);
  request.mode = Mode::evaluate;
  auto observed = run();
  assert(observed && observed.value_if()->conclusion == Conclusion::refuted && calls == 1);
  // Resolve exact documentary references before calling the supplied predicate.
  const auto method = reference("method");
  int resolutions = 0;
  int evaluations = 0;
  shared::DocumentaryResolver resolver = [&](const auto& ref) -> core::Result<shared::OpaqueValue> {
    ++resolutions;
    if (ref == request.scope.property)
      return request.property;
    return shared::OpaqueValue{"reference-content", "opaque", ref, {}};
  };
  auto resolved_evaluator = [&](const ResolvedScope& values) -> core::Result<bool> {
    ++evaluations;
    assert(values.subject.source_reference == request.scope.subject);
    assert(values.property.canonical() == request.property.canonical());
    assert(values.method.source_reference == method);
    return false;
  };
  auto resolve = [&](const shared::DocumentaryResolver& adapter) {
    return examine_resolved_predicate(request, request.scope, method, expected, actual, {}, adapter,
                                      resolved_evaluator);
  };
  auto result = resolve(resolver);
  assert(result && result.value_if()->conclusion == Conclusion::refuted && resolutions == 5 &&
         evaluations == 1);
  const auto unavailable = resolve({});
  assert(!unavailable && unavailable.error_if()->stable_code == "REFERENCE_RESOLVER_UNAVAILABLE" &&
         evaluations == 1);
  shared::DocumentaryResolver failed = [](const auto&) -> core::Result<shared::OpaqueValue> {
    return core::Error{core::ErrorCode::internal_error, "fixture resolver failure", {}, {}};
  };
  const auto failure = resolve(failed);
  assert(!failure && failure.error_if()->code == core::ErrorCode::internal_error &&
         evaluations == 1);
  shared::DocumentaryResolver stale = [](const auto& ref) -> core::Result<shared::OpaqueValue> {
    auto other = ref;
    other.source_commit = "other-revision";
    return shared::OpaqueValue{"reference-content", "opaque", other, {}};
  };
  const auto mismatch = resolve(stale);
  assert(!mismatch && mismatch.error_if()->stable_code == "REFERENCE_RESOLUTION_MISMATCH" &&
         evaluations == 1);
  actual.inputs.front().representation.space.basis = "incompatible";
  assert(!resolve(resolver) && resolutions == 5 && evaluations == 1);
  actual = expected;
  request.mode = Mode::inspect;
  auto resolved_inspection = resolve(resolver);
  assert(resolved_inspection &&
         resolved_inspection.value_if()->conclusion == Conclusion::not_examined &&
         resolutions == 5 && evaluations == 1);
  request.mode = Mode::evaluate;
  tllib::test::emit_acceptance("AF15-T05", "DEV4-PC29-qualified");

  // AF12-T08: the same supplied property, expression or compatible callable.
  // The evaluator below is explicit and deliberately restricted to this fixture;
  // the descriptive expression record has no implicit execution semantics.
  const auto original_property = request.property;
  request.property.payload = "x > 0.6";
  const auto expression = shared::ExpressionDescriptor::create({*id.value_if(),
                                                                "fairness-fixture",
                                                                "literal-fixture",
                                                                request.property,
                                                                "domain",
                                                                "bool-space",
                                                                {},
                                                                {},
                                                                {},
                                                                {}});
  assert(expression);
  for (const double input : {0.59, 0.6, 0.61}) {
    const auto callable =
        examine_qualified_predicate(request, request.scope, method, expected, actual, {},
                                    [&]() -> core::Result<bool> { return input > 0.6; });
    const auto interpreted = examine_qualified_predicate(
        request, request.scope, method, expected, actual, {}, [&]() -> core::Result<bool> {
          const auto& declared = expression.value_if()->evidence();
          if (declared.expression.canonical() != request.property.canonical() ||
              declared.expression.payload != "x > 0.6")
            return core::invalid("Unsupported fixture expression");
          return input > 0.6;
        });
    assert(callable && interpreted);
    assert(callable.value_if()->conclusion == interpreted.value_if()->conclusion);
    assert(callable.value_if()->scope == interpreted.value_if()->scope);
    assert(callable.value_if()->property.canonical() ==
           interpreted.value_if()->property.canonical());
    assert(callable.value_if()->evidence->kind == EvidenceKind::local_predicate);
    assert(interpreted.value_if()->evidence->kind == EvidenceKind::local_predicate);
  }
  request.property = original_property;
  tllib::test::emit_acceptance("AF12-T08", "DEV4-PC29-qualified");

  // Finite search tests: the supplied domain is exactly these three occurrences.
  expected.inputs.front().representation.scalar_type = "fixture";
  actual = expected;
  const std::vector<shared::OpaqueValue> members{{"fixture", "no", reference("candidate-1"), {}},
                                                 {"fixture", "yes", reference("candidate-2"), {}},
                                                 {"fixture", "no", reference("candidate-3"), {}}};
  int visits = 0;
  auto predicate = [&](const shared::OpaqueValue& candidate) -> core::Result<bool> {
    ++visits;
    return candidate.payload == "yes";
  };
  auto finite = [&](FiniteQuantifier quantifier, std::size_t budget,
                    const std::function<core::Result<bool>(const shared::OpaqueValue&)>& check) {
    return examine_finite_predicate(request, request.scope, method, expected, actual, {},
                                    {request.scope.domain, members, FiniteCoverage::complete},
                                    quantifier, budget, check);
  };
  const auto partial = finite(FiniteQuantifier::exists, 1, predicate);
  assert(partial && partial.value_if()->conclusion == Conclusion::not_established);
  assert(partial.value_if()->evidence->kind == EvidenceKind::incomplete_search);
  assert(!partial.value_if()->evidence->reported_predicate && visits == 1);
  const auto witness = finite(FiniteQuantifier::exists, 3, predicate);
  assert(witness && witness.value_if()->conclusion == Conclusion::satisfied && visits == 3);
  assert(witness.value_if()->evidence->kind == EvidenceKind::witness_found);
  assert(witness.value_if()->evidence->content->canonical() == members[1].canonical());
  assert(witness.value_if()->evidence->observations.size() == 2);
  const auto absent =
      finite(FiniteQuantifier::exists, 3, [](const auto&) -> core::Result<bool> { return false; });
  assert(absent && absent.value_if()->conclusion == Conclusion::refuted);
  assert(absent.value_if()->evidence->kind == EvidenceKind::finite_exhaustive);
  assert(absent.value_if()->evidence->observations.size() == members.size());
  const auto all_true = [](const auto&) -> core::Result<bool> { return true; };
  const auto sample = finite(FiniteQuantifier::for_all, 2, all_true);
  assert(sample && sample.value_if()->conclusion == Conclusion::not_established);
  const auto exhaustive = finite(FiniteQuantifier::for_all, 3, all_true);
  assert(exhaustive && exhaustive.value_if()->conclusion == Conclusion::satisfied);
  assert(exhaustive.value_if()->evidence->kind == EvidenceKind::finite_exhaustive);
  const auto sampled_domain =
      examine_finite_predicate(request, request.scope, method, expected, actual, {},
                               {request.scope.domain, members, FiniteCoverage::partial},
                               FiniteQuantifier::for_all, 3, all_true);
  assert(sampled_domain && sampled_domain.value_if()->conclusion == Conclusion::not_established);
  assert(sampled_domain.value_if()->evidence->kind == EvidenceKind::incomplete_search);
  assert(!sampled_domain.value_if()->evidence->reported_predicate);
  const auto partial_absence = examine_finite_predicate(
      request, request.scope, method, expected, actual, {}, {request.scope.domain, members},
      FiniteQuantifier::exists, 3, [](const auto&) -> core::Result<bool> { return false; });
  assert(partial_absence && partial_absence.value_if()->conclusion == Conclusion::not_established);
  const auto counterexample = finite(FiniteQuantifier::for_all, 3, predicate);
  assert(counterexample && counterexample.value_if()->conclusion == Conclusion::refuted);
  assert(counterexample.value_if()->evidence->content->canonical() == members[0].canonical());
  const auto failed_search =
      finite(FiniteQuantifier::exists, 3,
             [](const auto&) -> core::Result<bool> { return core::invalid("fixture failure"); });
  assert(!failed_search && !failed_search.value_if());
  const auto before = visits;
  actual.effect = core::OperationEffect::writes;
  assert(!finite(FiniteQuantifier::exists, 3, predicate) && visits == before);
  actual = expected;
  assert(!examine_finite_predicate(request, request.scope, method, expected, actual, {},
                                   {reference("wrong-domain"), members}, FiniteQuantifier::exists,
                                   3, predicate));
  assert(visits == before);
  auto duplicates = members;
  duplicates[1] = duplicates[0];
  assert(!examine_finite_predicate(request, request.scope, method, expected, actual, {},
                                   {request.scope.domain, duplicates}, FiniteQuantifier::exists, 3,
                                   predicate));
  assert(visits == before);
  const auto zero_budget = finite(FiniteQuantifier::exists, 0, predicate);
  assert(zero_budget && zero_budget.value_if()->conclusion == Conclusion::not_established);
  assert(visits == before);
  const auto forbidden_search = [&] { return finite(FiniteQuantifier::exists, 3, predicate); };
  request.scope.feature = *core::FeatureId::parse("TLC-FC-06-THEOREMS-004").value_if();
  request.execution_status = core::ExecutionStatus::structural_only;
  assert(!forbidden_search() && visits == before);
  tllib::test::emit_acceptance("AF12-T10", "DEV4-PC29-qualified");
  tllib::test::emit_acceptance("AF15-T08", "DEV4-PC29-qualified");
  tllib::test::emit_acceptance("AF15-T09", "DEV4-PC29-qualified");
  assert(!run() && calls == 1);
}
