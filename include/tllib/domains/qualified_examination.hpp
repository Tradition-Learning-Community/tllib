#pragma once
#include <tllib/core/operation_contract.hpp>
#include <tllib/domains/contextual_examination.hpp>

namespace tllib::examination {
// PC29 uses PC11's explicit operation signature and PC06's owned Result.
// The scientific consumer still binds the property and its prerequisites to the
// expected operation. Signature compatibility does not prove the property.
[[nodiscard]] inline core::Result<ExaminationResult> examine_qualified_predicate(
    const Request& request, const Scope& evaluator_scope, const shared::ScientificReference& method,
    const core::OperationContract& expected, const core::OperationContract& actual,
    const runtime::ExecutionContext& context,
    const std::function<core::Result<bool>()>& evaluator) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (request.mode == Mode::inspect)
    return inspect(request);
  if (!evaluator)
    return examine_local_predicate(request, evaluator_scope, method, {});
  return examine_local_predicate(request, evaluator_scope, method, [&]() -> core::Result<bool> {
    auto result = core::invoke_local_pure<bool>(expected, actual, context, evaluator);
    if (!result) {
      auto error = *result.error_if();
      if (!error.feature_id)
        error.feature_id = request.scope.feature.str();
      if (!error.provenance)
        error.provenance = request.scope.snapshot.str();
      return error;
    }
    return result;
  });
}
} // namespace tllib::examination
