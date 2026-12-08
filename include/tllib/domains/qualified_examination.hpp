#pragma once
#include <span>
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
        &request.scope.subject, &request.scope.property, &request.scope.rule, &request.scope.domain,
        &method};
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

// Mathematical quantifier chosen by the scientific consumer, not inferred from
// the property. The caller supplies the complete finite population for this
// exact domain reference. No claim is made about a wider or unknown domain.
enum class FiniteQuantifier { exists, for_all };

enum class FiniteCoverage { partial, complete };

struct FiniteExaminationDomain {
  shared::ScientificReference reference;
  std::span<const shared::OpaqueValue> members;
  // Completeness is supplied explicitly by the domain consumer, never inferred
  // from the number of samples or the exhaustion of an observation budget.
  FiniteCoverage coverage = FiniteCoverage::partial;
};

// Evaluate an explicitly supplied finite domain with a compatible pure predicate.
// The observation budget limits invocations; exhaustion of a budget is not
// exhaustion of the domain. A decisive witness/counterexample can end early.
// Empty domains are not interpreted by this generic path.
[[nodiscard]] inline core::Result<ExaminationResult> examine_finite_predicate(
    const Request& request, const Scope& evaluator_scope, const shared::ScientificReference& method,
    const core::OperationContract& expected, const core::OperationContract& actual,
    const runtime::ExecutionContext& context, FiniteExaminationDomain domain,
    FiniteQuantifier quantifier, std::size_t observation_budget,
    const std::function<core::Result<bool>(const shared::OpaqueValue&)>& evaluator) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (request.mode == Mode::inspect)
    return inspect(request);
  if (evaluator_scope != request.scope || domain.reference != request.scope.domain ||
      method.validate())
    return detail::error(request.scope, core::ErrorCode::invalid_domain,
                         "Finite examination scope differs", "EXAMINATION_INCOMPATIBLE_SCOPE");
  if (request.execution_status != core::ExecutionStatus::executable || !evaluator)
    return detail::error(request.scope, core::ErrorCode::unavailable_capability,
                         "Compatible finite evaluator unavailable",
                         "EXAMINATION_MEANS_UNAVAILABLE");
  if (quantifier != FiniteQuantifier::exists && quantifier != FiniteQuantifier::for_all)
    return core::invalid("Unknown finite quantifier");
  if (domain.coverage != FiniteCoverage::partial && domain.coverage != FiniteCoverage::complete)
    return core::invalid("Unknown finite-domain coverage");
  if (domain.members.empty())
    return core::invalid("Empty finite examination requires an explicit consumer rule");

  // Own the validated population before invoking any callback. This preserves
  // occurrence identities and prevents a callback changing the supplied range.
  const std::vector<shared::OpaqueValue> members(domain.members.begin(), domain.members.end());
  std::vector<shared::ScientificReference> identities;
  identities.reserve(members.size());
  for (const auto& member : members) {
    if (member.validate() || std::find(identities.begin(), identities.end(),
                                       member.source_reference) != identities.end())
      return detail::error(request.scope, core::ErrorCode::invalid_argument,
                           "Invalid or duplicate finite member", "EXAMINATION_INVALID_EVIDENCE");
    identities.push_back(member.source_reference);
  }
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
    return annotate(core::invalid("Finite local predicate must be pure"));
  if (auto error = context.check())
    return annotate(*error);

  Evidence evidence{request.scope, EvidenceKind::incomplete_search, method, {}, {}, {}, {}};
  const auto count = std::min(observation_budget, members.size());
  try {
    for (std::size_t i = 0; i < count; ++i) {
      auto observed =
          core::invoke_local_pure<bool>(expected, actual, context, evaluator, members[i]);
      if (!observed)
        return annotate(*observed.error_if());
      evidence.observations.push_back(members[i].source_reference);
      const bool value = *observed.value_if();
      if ((quantifier == FiniteQuantifier::exists && value) ||
          (quantifier == FiniteQuantifier::for_all && !value)) {
        evidence.kind = EvidenceKind::witness_found;
        evidence.content = members[i];
        evidence.reported_predicate = value;
        return ExaminationResult{request.scope, request.property,
                                 value ? Conclusion::satisfied : Conclusion::refuted,
                                 std::move(evidence)};
      }
    }
    if (count == members.size() && domain.coverage == FiniteCoverage::complete) {
      const bool value = quantifier == FiniteQuantifier::for_all;
      evidence.kind = EvidenceKind::finite_exhaustive;
      evidence.reported_predicate = value;
      return ExaminationResult{request.scope, request.property,
                               value ? Conclusion::satisfied : Conclusion::refuted,
                               std::move(evidence)};
    }
    return ExaminationResult{request.scope, request.property, Conclusion::not_established,
                             std::move(evidence)};
  } catch (...) {
    return detail::error(request.scope, core::ErrorCode::internal_error, "Local evaluator failed",
                         "EXAMINATION_EVALUATOR_FAILED");
  }
}
} // namespace tllib::examination
