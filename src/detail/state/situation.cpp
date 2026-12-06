#include "situation.hpp"
#include <limits>
#include <set>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace tllib::detail::state {
namespace {
using core::Error;
using core::ErrorCode;
using History = std::vector<RevisionView>;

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
  std::map<InstanceId, std::shared_ptr<const History>> histories;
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
  const auto it = index_->histories.find(ref.id);
  if (it == index_->histories.end())
    return failure("STATE_INSTANCE_ABSENT", "Key is absent from the local index");
  const auto& revision = it->second->back();
  if (!revision->data)
    return failure("STATE_ASSOCIATION_RETIRED", "Association is no longer current");
  return revision;
}

core::Result<RevisionView> SituationView::historical(const RevisionRef& ref) const {
  if (ref.target.system != index_->system || ref.authority != index_->authority)
    return failure("STATE_SCOPE_MISMATCH", "Revision is outside the selected authority");
  if (!valid_ref(ref.target, index_->system))
    return failure("STATE_INVALID_REFERENCE", "Invalid local instance reference");
  const auto it = index_->histories.find(ref.target.id);
  if (it == index_->histories.end() || ref.number == 0 || ref.number > it->second->size())
    return failure("STATE_REVISION_UNAVAILABLE", "Requested revision is not retained");
  return (*it->second)[static_cast<std::size_t>(ref.number - 1)];
}

Situation::Situation(SystemId system, std::string revision_authority) {
  if (!valid_key(system.key) || !valid_key(revision_authority))
    throw std::invalid_argument("System and revision authority keys must be nonempty");
  index_ = std::make_shared<const SituationView::Index>(
      SituationView::Index{std::move(system), std::move(revision_authority), 0, {}});
}

SituationView Situation::inspect() const {
  const std::lock_guard lock(mutex_);
  return SituationView(index_);
}

core::Result<SituationView> Situation::apply(const ChangeSet& set,
                                             const runtime::ExecutionContext& context) {
  if (const auto error = context.check())
    return *error;
  const std::lock_guard lock(mutex_);
  const auto& before = *index_;
  const auto check_read = [&before](const ReadDependency& read) -> std::optional<Error> {
    if (!valid_ref(read.target, before.system))
      return failure("STATE_INVALID_REFERENCE", "Invalid or out-of-scope dependency");
    const auto it = before.histories.find(read.target.id);
    if (!read.expected) {
      if (it != before.histories.end())
        return failure("STATE_REVISION_CONFLICT", "Expected an unallocated key");
    } else if (it == before.histories.end() || it->second->back()->ref != *read.expected) {
      return failure("STATE_REVISION_CONFLICT", "Relevant revision has changed");
    }
    return {};
  };
  for (const auto& read : set.reads)
    if (const auto error = check_read(read))
      return *error;
  std::set<InstanceId> touched;
  for (const auto& change : set.changes) {
    const auto& ref = change.dependency.target;
    if (const auto error = check_read(change.dependency))
      return *error;
    if (!touched.insert(ref.id).second)
      return failure("STATE_DUPLICATE_CHANGE", "A batch may update each instance once");
    if (change.dependency.expected && !before.histories.at(ref.id)->back()->data)
      return failure("STATE_ASSOCIATION_RETIRED", "A retired identity cannot be reused");
    if (change.replacement) {
      if (!valid_data(*change.replacement, ref))
        return failure("STATE_INVALID_RECORD", "Invalid local record or association reference");
    } else if (ref.id.kind != InstanceKind::association || !change.dependency.expected) {
      return failure("STATE_INVALID_RETIREMENT", "Only a current association can be retired");
    }
  }
  if (set.changes.empty())
    return SituationView(index_);
  if (before.publication == std::numeric_limits<std::uint64_t>::max())
    return failure("STATE_REVISION_OVERFLOW", "Publication counter exhausted");

  // The first in-memory implementation copies metadata indices and shares
  // immutable revisions. It never copies model/resource payloads. All allocations
  // and validation precede the single publication; no callback runs under lock.
  auto next = std::make_shared<SituationView::Index>(before);
  for (const auto& change : set.changes) {
    const auto& ref = change.dependency.target;
    const auto it = before.histories.find(ref.id);
    auto history = it == before.histories.end() ? std::make_shared<History>()
                                                : std::make_shared<History>(*it->second);
    if (history->size() == std::numeric_limits<std::uint64_t>::max())
      return failure("STATE_REVISION_OVERFLOW", "Instance revision counter exhausted");
    const RevisionRef revision_ref{ref, before.authority,
                                   static_cast<std::uint64_t>(history->size()) + 1};
    auto revision = std::make_shared<const Revision>(Revision{revision_ref, change.replacement});
    history->push_back(std::move(revision));
    next->histories.insert_or_assign(ref.id, std::move(history));
  }
  ++next->publication;
  if (const auto error = context.check())
    return *error;
  index_ = std::move(next);
  return SituationView(index_);
}

} // namespace tllib::detail::state
