#include "acceptance_evidence.hpp"
#include <cassert>
#include <tllib/domains/qualified_examination.hpp>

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

  request.scope.feature = *core::FeatureId::parse("TLC-FC-06-THEOREMS-004").value_if();
  request.execution_status = core::ExecutionStatus::structural_only;
  assert(!run() && calls == 1);
}
