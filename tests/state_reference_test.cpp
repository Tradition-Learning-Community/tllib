#include "detail/state/situation.hpp"
#include <cassert>
#include <string>
#include <utility>

using namespace tllib::detail::state;

namespace {
InstanceRef ref(const char* system, InstanceKind kind, const char* key) {
  return {{system}, {kind, key}};
}
Change put(const InstanceRef& target, std::optional<RevisionRef> expected, RecordData data) {
  return {{target, std::move(expected)}, std::move(data)};
}
} // namespace

int main() {
  const auto individual = ref("S", InstanceKind::individual, "one");
  const auto other = ref("S", InstanceKind::individual, "two");
  const auto object = ref("S", InstanceKind::object, "one");
  const auto link = ref("S", InstanceKind::association, "link");
  const RecordData empty{InstanceData{}, "origin"};
  const std::vector<Participation> participants{
      {individual, "first"}, {other, "second"}, {object, "third"}, {individual, "fourth"}};
  const AssociationData data{"test-relation", participants, object};
  const RecordData relation{data, "source"};
  Situation state({"S"}, "branch-A");
  const auto initial = state.inspect();
  const std::vector<Change> changes{put(individual, {}, empty), put(other, {}, empty),
                                    put(object, {}, empty), put(link, {}, relation)};
  auto made = state.apply({{}, changes}, {});
  assert(made);
  auto old = *made.value_if();
  assert(old.publication() == 1 && initial.publication() == 0);
  assert(!initial.current(individual));
  auto first = *old.current(individual).value_if();
  auto second = *old.current(other).value_if();
  assert(first->ref != second->ref);
  assert((*old.current(object).value_if())->ref.target.id.kind == InstanceKind::object);
  const auto relation_revision = *old.current(link).value_if();
  const auto& association = std::get<AssociationData>(relation_revision->data->value);
  assert(association.participants.size() == 4);
  const auto& last = association.participants.back();
  assert(association.participants.front().participant == last.participant);
  assert(association.participants.back().role == "fourth");

  Situation foreign({"X"}, "branch-X");
  assert(!foreign.inspect().current(individual));
  assert(foreign.inspect().current(individual).error_if()->stable_code == "STATE_SCOPE_MISMATCH");
  Situation another({"S"}, "branch-B");
  assert(another.apply({{}, {put(individual, {}, empty)}}, {}));
  assert(!another.inspect().historical(first->ref));

  const RecordData modified{InstanceData{}, "other-source"};
  auto updated = state.apply({{}, {put(individual, first->ref, modified)}}, {});
  assert(updated);
  auto current = *updated.value_if()->current(individual).value_if();
  assert(current->ref != first->ref);
  assert(current->data->provenance == "other-source");
  assert((*updated.value_if()->historical(first->ref).value_if())->data->provenance == "origin");
  assert((*old.current(individual).value_if())->ref == first->ref);
  auto missing = updated.value_if()->historical({individual, "branch-A", 99});
  assert(!missing && missing.error_if()->stable_code == "STATE_REVISION_UNAVAILABLE");

  Change remove{{link, relation_revision->ref}, std::nullopt};
  auto retired = state.apply({{}, {remove}}, {});
  assert(retired && !retired.value_if()->current(link));
  assert(retired.value_if()->current(link).error_if()->stable_code == "STATE_ASSOCIATION_RETIRED");
  assert(retired.value_if()->historical(relation_revision->ref));
  assert(retired.value_if()->current(individual) && retired.value_if()->current(object));
  assert(!state.apply({{}, {put(link, {}, relation)}}, {}));
}
