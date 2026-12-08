#include "situation.hpp"
#include "persistent_index.hpp"
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <set>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace tllib::state {
namespace {
using core::Error;
using core::ErrorCode;
using detail::state::PersistentIndex;
struct History {
  PersistentIndex<std::uint64_t, RevisionView> revisions;
  RevisionView latest;
};

Error failure(std::string code, std::string message) {
  return {ErrorCode::invalid_argument, std::move(message), {}, {}, {}, std::move(code)};
}

bool valid_key(std::string_view key) {
  return !key.empty() && key.find('\0') == std::string_view::npos;
}

bool valid_ref(const InstanceRef& ref, const SystemId& system) {
  return ref.system == system && valid_key(ref.id.key) &&
         static_cast<unsigned>(ref.id.kind) <= static_cast<unsigned>(InstanceKind::observation);
}

bool valid_data(const RecordData& data, const InstanceRef& target) {
  if (data.observed_at && !core::valid_time_convention(data.observed_at->convention))
    return false;
  for (const auto& revision : data.revision_references)
    if (!valid_ref(revision.target, target.system) || !valid_key(revision.authority) ||
        revision.number == 0)
      return false;
  if (const auto* instance = std::get_if<InstanceData>(&data.value)) {
    if (target.id.kind == InstanceKind::association)
      return false;
    for (const auto& ref : instance->references)
      if (!valid_ref(ref, target.system))
        return false;
    return true;
  }
  const auto& association = std::get<AssociationData>(data.value);
  if (target.id.kind != InstanceKind::association || !valid_key(association.relation))
    return false;
  if (association.context && !valid_ref(*association.context, target.system))
    return false;
  for (const auto& participant : association.participants)
    if (!valid_ref(participant.participant, target.system))
      return false;
  // Order, repetitions, context, and roles are preserved, not inferred.
  return true;
}
} // namespace

struct SituationView::Index {
  SystemId system;
  std::string authority;
  std::uint64_t publication = 0;
  PersistentIndex<InstanceId, History> histories;
};

SituationView::SituationView(std::shared_ptr<const Index> index) : index_(std::move(index)) {}

std::uint64_t SituationView::publication() const noexcept {
  return index_->publication;
}

core::Result<RevisionView> SituationView::current(const InstanceRef& ref) const {
  if (ref.system != index_->system)
    return failure("STATE_SCOPE_MISMATCH", "Reference is outside the selected system");
  if (!valid_ref(ref, index_->system))
    return failure("STATE_INVALID_REFERENCE", "Invalid local instance reference");
  const auto* history = index_->histories.find(ref.id);
  if (!history)
    return failure("STATE_INSTANCE_ABSENT", "Key is absent from the local index");
  const auto& revision = history->latest;
  if (!revision->data)
    return failure("STATE_ASSOCIATION_RETIRED", "Association is no longer current");
  return revision;
}

core::Result<RevisionView> SituationView::historical(const RevisionRef& ref) const {
  if (ref.target.system != index_->system || ref.authority != index_->authority)
    return failure("STATE_SCOPE_MISMATCH", "Revision is outside the selected authority");
  if (!valid_ref(ref.target, index_->system))
    return failure("STATE_INVALID_REFERENCE", "Invalid local instance reference");
  const auto* history = index_->histories.find(ref.target.id);
  const auto* revision = history ? history->revisions.find(ref.number) : nullptr;
  if (!revision)
    return failure("STATE_REVISION_UNAVAILABLE", "Requested revision is not retained");
  return *revision;
}

Situation::Situation(SystemId system, std::string revision_authority) {
  if (!valid_key(system.key) || !valid_key(revision_authority))
    throw std::invalid_argument("System and revision authority keys must be nonempty");
  index_.store(std::make_shared<const SituationView::Index>(
                   SituationView::Index{std::move(system), std::move(revision_authority), 0, {}}),
               std::memory_order_release);
}

SituationView Situation::inspect() const {
  return SituationView(index_.load(std::memory_order_acquire));
}

core::Result<SituationView> Situation::apply(const ChangeSet& set,
                                             const runtime::ExecutionContext& context) {
  if (const auto error = context.check())
    return *error;
  const std::lock_guard lock(mutex_);
  if (const auto error = context.check())
    return *error;
  const auto base = index_.load(std::memory_order_acquire);
  const auto& before = *base;
  const auto check_read = [&before](const ReadDependency& read,
                                    const History** resolved = nullptr) -> std::optional<Error> {
    if (!valid_ref(read.target, before.system))
      return failure("STATE_INVALID_REFERENCE", "Invalid or out-of-scope dependency");
    const auto* history = before.histories.find(read.target.id);
    if (resolved)
      *resolved = history;
    if (!read.expected) {
      if (history)
        return failure("STATE_REVISION_CONFLICT", "Expected an unallocated key");
    } else if (!history || history->latest->ref != *read.expected) {
      return failure("STATE_REVISION_CONFLICT", "Relevant revision has changed");
    }
    return {};
  };
  for (const auto& read : set.reads)
    if (const auto error = check_read(read))
      return *error;
  // Scratch storage is scoped to this publication; borrowed keys remain in set.
  alignas(std::max_align_t) std::byte scratch_buffer[4096];
  std::pmr::monotonic_buffer_resource scratch(scratch_buffer, sizeof(scratch_buffer));
  const auto less = [](const InstanceId* lhs, const InstanceId* rhs) { return *lhs < *rhs; };
  std::pmr::set<const InstanceId*, decltype(less)> touched(less, &scratch);
  // Reuse validated lookups against the immutable base. They remain valid
  // until publication; no pointer is retained by the next index.
  std::pmr::vector<const History*> previous(&scratch);
  previous.reserve(set.changes.size());
  for (const auto& change : set.changes) {
    const auto& ref = change.dependency.target;
    const History* history = nullptr;
    if (const auto error = check_read(change.dependency, &history))
      return *error;
    if (!touched.insert(&ref.id).second)
      return failure("STATE_DUPLICATE_CHANGE", "A batch may update each instance once");
    if (history && !history->latest->data)
      return failure("STATE_ASSOCIATION_RETIRED", "A retired identity cannot be reused");
    if (change.replacement) {
      if (!valid_data(*change.replacement, ref))
        return failure("STATE_INVALID_RECORD", "Invalid local record or association reference");
    } else if (ref.id.kind != InstanceKind::association || !change.dependency.expected) {
      return failure("STATE_INVALID_RETIREMENT", "Only a current association can be retired");
    }
    previous.push_back(history);
  }
  if (const auto error = context.check())
    return *error;
  if (set.changes.empty())
    return SituationView(base);
  if (before.publication == std::numeric_limits<std::uint64_t>::max())
    return failure("STATE_REVISION_OVERFLOW", "Publication counter exhausted");

  // Each private persistent index copies only changed paths; old views keep
  // their immutable roots. All allocations precede the single publication.
  // Model/resource payloads are not copied and no callback runs under lock.
  auto next = std::make_shared<SituationView::Index>(before);
  const bool initial = before.histories.empty();
  using Entry = PersistentIndex<InstanceId, History>::SortedEntry;
  std::pmr::vector<Entry> entries(&scratch);
  if (initial)
    entries.reserve(set.changes.size());
  for (std::size_t i = 0; i < set.changes.size(); ++i) {
    const auto& change = set.changes[i];
    const auto& ref = change.dependency.target;
    if (const auto error = context.check())
      return *error;
    History history = previous[i] ? *previous[i] : History{};
    const auto number = history.latest ? history.latest->ref.number : 0;
    if (number == std::numeric_limits<std::uint64_t>::max())
      return failure("STATE_REVISION_OVERFLOW", "Instance revision counter exhausted");
    const RevisionRef revision_ref{ref, before.authority, number + 1};
    auto revision = std::make_shared<const Revision>(Revision{revision_ref, change.replacement});
    history.revisions.insert_or_assign(revision_ref.number, revision);
    history.latest = std::move(revision);
    if (initial)
      entries.emplace_back(&ref.id, std::move(history));
    else
      next->histories.insert_or_assign(ref.id, history);
  }
  // An empty index has no existing subtree to share. Build one balanced AVL
  // root from the already validated unique keys, without path-copying N times.
  // All revisions were constructed in the original change order.
  if (initial) {
    if (const auto error = context.check())
      return *error;
    std::sort(entries.begin(), entries.end(),
              [&less](const Entry& lhs, const Entry& rhs) { return less(lhs.first, rhs.first); });
    if (const auto error = context.check())
      return *error;
    next->histories.assign_sorted_unique(entries);
  }
  ++next->publication;
  if (const auto error = context.check())
    return *error;
  std::shared_ptr<const SituationView::Index> published = std::move(next);
  index_.store(published, std::memory_order_release);
  return SituationView(std::move(published));
}

} // namespace tllib::state
