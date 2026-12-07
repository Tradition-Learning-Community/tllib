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
  request.scope.feature = *core::FeatureId::parse("TLC-FC-06-THEOREMS-004").value_if();
  request.execution_status = core::ExecutionStatus::structural_only;
  assert(!run() && calls == 1);
}
