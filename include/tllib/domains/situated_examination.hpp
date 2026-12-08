#pragma once

#include <tllib/domains/qualified_examination.hpp>
#include <tllib/state/situation.hpp>

namespace tllib::examination {

// Documentary provenance and a living subject revision are different identities.
// Both are supplied explicitly by the scientific consumer, never inferred from
// the payload, a FeatureId or a host model key.
struct SituatedScope {
  Scope declaration;
  state::RevisionRef subject;
  friend bool operator==(const SituatedScope&, const SituatedScope&) = default;
};

struct SituatedExaminationResult {
  const state::RevisionRef subject;
  const std::uint64_t publication;
  const ExaminationResult examination;
};

// Resolve the requested immutable revision in a caller-selected view. No
// automatic fallback to the current revision, no mutation or authorization of
// scientific effects. The consumer remains responsible for prerequisites.
[[nodiscard]] inline core::Result<SituatedExaminationResult> examine_situated_predicate(
    const Request& request, const SituatedScope& subject, const SituatedScope& evaluator_scope,
    const state::SituationView& view, const shared::ScientificReference& method,
    const core::OperationContract& expected, const core::OperationContract& actual,
    const runtime::ExecutionContext& context,
    const std::function<core::Result<bool>(const state::Revision&)>& evaluator) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (subject.declaration != request.scope ||
      (request.mode == Mode::evaluate && evaluator_scope != subject))
    return detail::error(request.scope, core::ErrorCode::invalid_domain,
                         "Living examination scope differs", "EXAMINATION_INCOMPATIBLE_SCOPE");
  if (auto failure = context.check())
    return *failure;
  auto resolved = view.historical(subject.subject);
  if (!resolved)
    return *resolved.error_if();
  const auto& revision = **resolved.value_if();
  if (!revision.data)
    return detail::error(request.scope, core::ErrorCode::unavailable_capability,
                         "Subject revision has no accessible record",
                         "EXAMINATION_SUBJECT_UNAVAILABLE");
  std::function<core::Result<bool>()> invoke;
  if (evaluator)
    invoke = [&] { return evaluator(revision); };
  auto result = examine_qualified_predicate(request, subject.declaration, method, expected, actual,
                                            context, invoke);
  if (!result)
    return *result.error_if();
  return SituatedExaminationResult{revision.ref, view.publication(),
                                   std::move(result).take_value()};
}
} // namespace tllib::examination
