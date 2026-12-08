#include "detail/state/persistent_index.hpp"
#include "detail/state/situation.hpp"
#include <algorithm>
#include <cassert>
#include <numeric>
#include <random>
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
  // Sorted and shuffled keys exercise both rotation directions and replacement.
  PersistentIndex<int, int> index;
  std::vector<int> keys(2048);
  std::iota(keys.begin(), keys.end(), 0);
  for (int key : keys)
    index.insert_or_assign(key, key);
  const auto snapshot = index;
  std::mt19937 rng(372);
  std::shuffle(keys.begin(), keys.end(), rng);
  for (int key : keys)
    assert(index.find(key) && *index.find(key) == key);
  index.insert_or_assign(1024, -1);
  assert(*index.find(1024) == -1 && *snapshot.find(1024) == 1024);
  std::size_t shared = 0;
  for (int key : keys)
    if (index.find(key) == snapshot.find(key))
      ++shared;
  // Structural test, not a timing threshold: a single replacement shares most nodes.
  assert(shared > 2000);
  PersistentIndex<int, int> shuffled;
  for (int key : keys)
    shuffled.insert_or_assign(key, key * 2);
  for (int key : keys)
    assert(shuffled.find(key) && *shuffled.find(key) == key * 2);
  assert(!shuffled.find(-1));

  // Bulk construction produces the same index semantics and supports later
  // persistent updates without changing a retained root.
  std::sort(keys.begin(), keys.end());
  std::vector<PersistentIndex<int, int>::SortedEntry> entries;
  for (const int& key : keys)
    entries.emplace_back(&key, key * 2);
  PersistentIndex<int, int> bulk;
  assert(bulk.empty());
  bulk.assign_sorted_unique(entries);
  assert(!bulk.empty());
  for (int key : keys)
    assert(bulk.find(key) && *bulk.find(key) == key * 2);
  const auto bulk_snapshot = bulk;
  bulk.insert_or_assign(1024, -2);
  bulk.insert_or_assign(2048, 4096);
  assert(*bulk.find(1024) == -2 && *bulk_snapshot.find(1024) == 2048);
  assert(*bulk.find(2048) == 4096 && !bulk_snapshot.find(2048));
  bulk.assign_sorted_unique({});
  assert(bulk.empty() && bulk_snapshot.find(0));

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

  // Retained snapshots and old revisions survive a long sequence of publications.
  auto retained = state.inspect();
  auto revision = (*retained.current(individual).value_if())->ref;
  const auto original = revision;
  for (int i = 0; i < 1024; ++i) {
    auto published = state.apply({{}, {put(individual, revision, modified)}}, {});
    assert(published);
    revision = (*published.value_if()->current(individual).value_if())->ref;
  }
  const auto final_view = state.inspect();
  assert(revision.number == original.number + 1024);
  assert((*retained.current(individual).value_if())->ref == original);
  for (std::uint64_t n = original.number; n <= revision.number; ++n)
    assert(final_view.historical({individual, "branch-A", n}));
  assert(!retained.historical(revision));

  // A native snapshot and its revision remain valid independently of the writer.
  std::optional<SituationView> surviving_view;
  RevisionView surviving_revision;
  {
    Situation temporary({"S"}, "temporary");
    auto created = temporary.apply({{}, {put(individual, {}, empty)}}, {});
    assert(created);
    surviving_view = *created.value_if();
    surviving_revision = *surviving_view->current(individual).value_if();
  }
  assert(surviving_view->current(individual));
  surviving_view.reset();
  assert(surviving_revision->data->provenance == "origin");
}
