#ifdef TLLIB_EVIDENCE_COMMIT
#include "../acceptance_evidence.hpp"
#endif
#include <array>
#include <cassert>
#include <string_view>
#include <thread>
#include <tllib/state/selection.hpp>
using namespace tllib::state;
using namespace tllib::core;
namespace {
InstanceRef ref(std::string system, InstanceKind kind, std::string key) {
  return {{std::move(system)}, {kind, std::move(key)}};
}
Change put(InstanceRef ref, std::optional<RevisionRef> expected, RecordData data) {
  return {{std::move(ref), std::move(expected)}, std::move(data)};
}
void references() {
  const auto a = ref("s", InstanceKind::individual, "k");
  const auto b = ref("s", InstanceKind::object, "k");
  const auto foreign = ref("t", InstanceKind::individual, "k");
  const auto absent = ref("s", InstanceKind::individual, "missing");
  Situation state({"s"}, "first");
  const auto before = state.inspect();
  const RecordData data{InstanceData{}, "p"};
  auto created = state.apply({{}, {put(a, {}, data), put(b, {}, data)}}, {});
  assert(created);
  auto after = *created.value_if();
  const auto ra = *after.current(a).value_if();
  assert(ra->ref != (*after.current(b).value_if())->ref);
  assert(!before.current(a));
  assert(after.current(foreign).error_if()->stable_code == "STATE_SCOPE_MISMATCH");
  assert(after.current(absent).error_if()->stable_code == "STATE_INSTANCE_ABSENT");
  auto future = ra->ref;
  ++future.number;
  assert(after.historical(future).error_if()->stable_code == "STATE_REVISION_UNAVAILABLE");
  Situation other({"t"}, "second");
  assert(other.apply({{}, {put(foreign, {}, data)}}, {}));
  assert((*other.inspect().current(foreign).value_if())->ref != ra->ref);
  const auto x = ref("s", InstanceKind::object, "x");
  const auto y = ref("s", InstanceKind::object, "y");
  const RecordData equal_x{InstanceData{{a}}, "source-x"};
  const RecordData equal_y{InstanceData{{a}}, "source-y"};
  assert(state.apply({{}, {put(x, {}, equal_x), put(y, {}, equal_y)}}, {}));
  auto rx = *state.inspect().current(x).value_if();
  auto ry = *state.inspect().current(y).value_if();
  assert(rx->ref != ry->ref);
  assert(std::get<InstanceData>(rx->data->value).references ==
         std::get<InstanceData>(ry->data->value).references);
  assert(rx->data->provenance == "source-x" && ry->data->provenance == "source-y");
  Situation independent({"s"}, "independent");
  assert(independent.apply({{}, {put(x, {}, equal_x)}}, {}));
  auto independent_x = *independent.inspect().current(x).value_if();
  assert(independent_x->ref != rx->ref);
  assert(independent_x->ref.target == rx->ref.target);
  assert(independent_x->ref.authority != rx->ref.authority);
  assert(independent_x->data->provenance == rx->data->provenance);
#ifdef TLLIB_EVIDENCE_COMMIT
  tllib::test::emit_acceptance("AF11-T05", "m01_state_references");
  tllib::test::emit_acceptance("AF16-T02", "m01_state_references");
#endif
}
void history() {
  const auto a = ref("s", InstanceKind::individual, "a");
  const auto b = ref("s", InstanceKind::object, "b");
  const auto r = ref("s", InstanceKind::association, "relation");
  std::vector<std::shared_ptr<const Participation>> retained;
  {
    Situation state({"s"}, "origin");
    const RecordData data{InstanceData{}, "same"};
    const RecordData relation{
        AssociationData{"usage", {{a, "actor"}, {b, "object"}, {a, "again"}}, b}, "old"};
    assert(state.apply({{}, {put(a, {}, data), put(b, {}, data), put(r, {}, relation)}}, {}));
    const auto view = state.inspect();
    const auto old = *view.current(r).value_if();
    const std::array<std::size_t, 3> order{2, 0, 2};
    auto selection = select_participants(old, order);
    assert(selection);
    retained = std::move(selection).take_value();
    assert(retained[0] == retained[2]);
    const auto second = ref("s", InstanceKind::association, "second");
    auto distinct = relation;
    std::get<AssociationData>(distinct.value).relation = "other-usage";
    distinct.provenance = "separate";
    assert(state.apply({{}, {put(second, {}, distinct)}}, {}));
    const auto second_revision = *state.inspect().current(second).value_if();
    assert(second_revision->ref != old->ref);
    const auto& first_data = std::get<AssociationData>(old->data->value);
    const auto& second_data = std::get<AssociationData>(second_revision->data->value);
    assert(first_data.relation != second_data.relation);
    assert(first_data.participants.size() == second_data.participants.size());
    for (std::size_t i = 0; i < first_data.participants.size(); ++i) {
      assert(first_data.participants[i].participant == second_data.participants[i].participant);
      assert(first_data.participants[i].role == second_data.participants[i].role);
    }
    assert(second_revision->data->provenance == "separate");
    auto replacement = relation;
    replacement.provenance = "new";
    replacement.revision_references = {old->ref};
    replacement.observed_at = TimePoint{{TimeKind::scientific, "model-A"}, 7};
    assert(state.apply({{}, {put(r, old->ref, replacement)}}, {}));
    const auto next = state.inspect();
    const auto latest = *next.current(r).value_if();
    assert(latest->ref != old->ref && latest->data->revision_references[0] == old->ref);
    assert(latest->data->observed_at->ticks == 7);
    assert(*next.historical(old->ref).value_if() == old);
    assert(*view.current(r).value_if() == old);
    auto invalid = replacement;
    invalid.observed_at->convention.identity.clear();
    assert(!state.apply({{}, {put(r, latest->ref, invalid)}}, {}));
    assert(state.inspect().publication() == next.publication());
    assert(state.apply({{}, {{{r, latest->ref}, std::nullopt}}}, {}));
    assert(!state.inspect().current(r));
    assert(state.inspect().current(a) && state.inspect().current(b));
    assert(*state.inspect().historical(old->ref).value_if() == old);
  }
  assert(retained[0]->role == "again" && retained[1]->role == "actor");
#ifdef TLLIB_EVIDENCE_COMMIT
  tllib::test::emit_acceptance("AF11-T10", "m01_state_history");
  tllib::test::emit_acceptance("AF11-T12", "m01_state_history");
#endif
}
void atomicity() {
  const auto a = ref("s", InstanceKind::object, "a");
  const auto b = ref("s", InstanceKind::object, "b");
  Situation state({"s"}, "origin");
  const RecordData data{InstanceData{}, "v"};
  assert(state.apply({{}, {put(a, {}, data), put(b, {}, data)}}, {}));
  const auto before = state.inspect();
  const auto ra = (*before.current(a).value_if())->ref;
  const auto rb = (*before.current(b).value_if())->ref;
  tllib::runtime::CancellationSource stop;
  stop.request_stop();
  tllib::runtime::ExecutionContext context;
  context.cancellation = stop.token();
  const ChangeSet changes{{}, {put(a, ra, data), put(b, rb, data)}};
  assert(!state.apply(changes, context));
  assert(state.inspect().publication() == before.publication());
  std::thread reader([&] {
    for (int i = 0; i < 2000; ++i) {
      auto snapshot = state.inspect();
      assert((*snapshot.current(a).value_if())->ref.number ==
             (*snapshot.current(b).value_if())->ref.number);
    }
  });
  for (int i = 0; i < 50; ++i) {
    auto snapshot = state.inspect();
    assert(state.apply({{},
                        {put(a, (*snapshot.current(a).value_if())->ref, data),
                         put(b, (*snapshot.current(b).value_if())->ref, data)}},
                       {}));
  }
  reader.join();
  assert(!state.apply(changes, {}));
}
} // namespace
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string_view c = argv[1];
  if (c == "references")
    references();
  else if (c == "history")
    history();
  else if (c == "atomicity")
    atomicity();
  else
    return 1;
}
