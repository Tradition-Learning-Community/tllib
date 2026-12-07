#pragma once
#include <tllib/core/operation_contract.hpp>
#include <tllib/domains/contextual_examination.hpp>
#include <tllib/shared/reference_resolution.hpp>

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

// Owned resolved source evidence for one examination, not a scientific object.
struct ResolvedScope {
  shared::OpaqueValue subject, property, rule, domain, method;
};

// The resolver must be explicitly supplied and read-only. It must resolve the exact
// requested reference, including any revision information. An old reference is never
// substituted with a current one. This path does not resolve living instance identity.
[[nodiscard]] inline core::Result<ExaminationResult> examine_resolved_predicate(
    const Request& request, const Scope& evaluator_scope, const shared::ScientificReference& method,
    const core::OperationContract& expected, const core::OperationContract& actual,
    const runtime::ExecutionContext& context, const shared::DocumentaryResolver& resolver,
    const std::function<core::Result<bool>(const ResolvedScope&)>& evaluator) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (request.mode == Mode::inspect)
    return inspect(request);
  if (!evaluator)
    return examine_local_predicate(request, evaluator_scope, method, {});
  return examine_local_predicate(request, evaluator_scope, method, [&]() -> core::Result<bool> {
    auto annotate = [&](core::Error error) {
      if (!error.feature_id)
        error.feature_id = request.scope.feature.str();
      if (!error.provenance)
        error.provenance = request.scope.snapshot.str();
      return error;
    };
    auto match = core::require_operation_signature(expected, actual);
    if (!match)
      return annotate(*match.error_if());
    if (expected.effect != core::OperationEffect::pure)
      return annotate(core::invalid("Resolved local predicate must be pure"));
    std::array<shared::OpaqueValue, 5> resolved;
    const std::array<const shared::ScientificReference*, 5> references{
        &request.scope.subject, &request.scope.property, &request.scope.rule,
        &request.scope.domain, &method};
    for (std::size_t i = 0; i < references.size(); ++i) {
      auto value = shared::resolve_documentary_reference(*references[i], resolver, context);
      if (!value)
        return annotate(*value.error_if());
      resolved[i] = std::move(value).take_value();
    }
    if (resolved[1].canonical() != request.property.canonical())
      return detail::error(request.scope, core::ErrorCode::invalid_domain,
                           "Resolved property differs from supplied property",
                           "EXAMINATION_INCOMPATIBLE_SCOPE");
    const ResolvedScope values{std::move(resolved[0]), std::move(resolved[1]),
                               std::move(resolved[2]), std::move(resolved[3]),
                               std::move(resolved[4])};
    auto result = core::invoke_local_pure<bool>(expected, actual, context, evaluator, values);
    if (!result)
      return annotate(*result.error_if());
    return result;
  });
}
} // namespace tllib::examination
