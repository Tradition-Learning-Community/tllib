#pragma once
#include <tllib/core/composition.hpp>
#include <tllib/state/situation.hpp>

namespace tllib::state {
// A structural selection from one immutable revision. Aliasing shared_ptr
// retains the owning revision, even after the original Situation is destroyed.
inline core::Result<std::vector<std::shared_ptr<const Participation>>>
select_participants(const RevisionView& revision, std::span<const std::size_t> indices) {
  if (!revision || !revision->data)
    return core::Error{
        core::ErrorCode::invalid_argument, "Association revision unavailable", {}, {}, {},
        "STATE_REVISION_UNAVAILABLE"};
  const auto* relation = std::get_if<AssociationData>(&revision->data->value);
  if (!relation)
    return core::Error{core::ErrorCode::invalid_argument,
                       "Not an association revision",
                       {},
                       {},
                       {},
                       "STATE_INVALID_RECORD"};
  auto selected = core::select_indices(relation->participants.size(), indices);
  if (!selected)
    return *selected.error_if();
  std::vector<std::shared_ptr<const Participation>> output;
  output.reserve(indices.size());
  for (auto i : *selected.value_if())
    output.emplace_back(revision, &relation->participants[i]);
  return output;
}
} // namespace tllib::state
