#include <cassert>
#include <tllib/domains/situated_examination.hpp>

using namespace tllib;
using namespace tllib::examination;

int main() {
  const state::InstanceRef subject{{"system"}, {state::InstanceKind::individual, "subject"}};
  state::Situation situation({"system"}, "authority");
  const state::RecordData first{state::InstanceData{}, "first"};
  const state::RecordData second{state::InstanceData{}, "second"};
  const auto created = situation.apply({{}, {{{subject, {}}, first}}}, {});
  assert(created);
  const auto old = created.value_if()->current(subject);
  assert(old);
  const auto revision = (*old.value_if())->ref;
  assert(situation.apply({{}, {{{subject, revision}, second}}}, {}));
  const auto view = situation.inspect();
  const auto latest = view.current(subject);
  assert(latest && (*latest.value_if())->ref != revision);
  const auto ref = [](const char* name) {
    return shared::ScientificReference{"fixtures/situated", std::string(name), {}, {}, {}, {}};
  };
  const auto id = core::FeatureId::parse("TLC-FC-21-FAIRNESS-017");
  const auto snapshot = core::Fingerprint::parse(generated::specs_commit);
  assert(id && snapshot);
  const Scope scope{*id.value_if(),
                    *snapshot.value_if(),
                    {1, 0, 0},
                    ref("subject"),
                    ref("property"),
                    ref("rule"),
                    ref("domain"),
                    "fixture",
                    {}};
  Request request{scope,
                  core::ExecutionStatus::executable,
                  Mode::evaluate,
                  {"property", "opaque", scope.property, {}}};
  const SituatedScope situated{scope, revision};
  const core::OperationContract operation{
      "fixture.predicate", {}, {}, {}, core::OperationEffect::pure};
  int calls = 0;
  const auto evaluator = [&](const state::Revision& value) -> core::Result<bool> {
    ++calls;
    assert(value.ref == revision && value.data->provenance == "first");
    return false;
  };
  const auto run = [&](const SituatedScope& target, const SituatedScope& evaluator_target) {
    return examine_situated_predicate(request, target, evaluator_target, view, ref("method"),
                                      operation, operation, {}, evaluator);
  };
  const auto observed = run(situated, situated);
  assert(observed && observed.value_if()->subject == revision);
  assert(observed.value_if()->publication == view.publication());
  assert(observed.value_if()->examination.conclusion == Conclusion::refuted && calls == 1);
  auto other = situated;
  other.subject = (*latest.value_if())->ref;
  const auto wrong = run(situated, other);
  assert(!wrong && wrong.error_if()->stable_code == "EXAMINATION_INCOMPATIBLE_SCOPE");
  other.subject.number += 1;
  const auto missing = run(other, other);
  assert(!missing && missing.error_if()->stable_code == "STATE_REVISION_UNAVAILABLE");
  other = situated;
  other.subject.authority = "different";
  const auto foreign = run(other, other);
  assert(!foreign && foreign.error_if()->stable_code == "STATE_SCOPE_MISMATCH");
  request.mode = Mode::inspect;
  const auto inspection = run(situated, situated);
  assert(inspection && inspection.value_if()->examination.conclusion == Conclusion::not_examined);
  assert(calls == 1 && situation.inspect().publication() == view.publication());
}
