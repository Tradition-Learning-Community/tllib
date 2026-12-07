#pragma once

#include <algorithm>
#include <concepts>
#include <functional>
#include <optional>
#include <string>
#include <tllib/domains/examination.hpp>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/shared/contracts.hpp>
#include <utility>
#include <vector>

namespace tllib::examination {

// Situated examination metadata, not a live scientific entity or a proof engine.
struct Scope {
  core::FeatureId feature;
  core::Fingerprint snapshot;
  core::Version contract_version;
  shared::ScientificReference subject;
  shared::ScientificReference property;
  shared::ScientificReference rule;
  shared::ScientificReference domain;
  std::string occurrence;
  std::optional<std::string> revision;

  friend bool operator==(const Scope&, const Scope&) = default;
};

enum class Conclusion { not_examined, not_established, satisfied, refuted };
enum class EvidenceKind {
  supplied_result,
  witness_found,
  incomplete_search,
  sampled_test,
  finite_exhaustive,
  supplied_proof,
  opaque_result,
  local_predicate
};

struct Request {
  Scope scope;
  // Must match the mode in the locked catalogue; not a caller-defined permission.
  core::ExecutionStatus execution_status;
  Mode mode;
  shared::OpaqueValue property;
};

struct Evidence {
  Scope scope;
  EvidenceKind kind;
  shared::ScientificReference method;
  std::optional<shared::OpaqueValue> content;
  std::optional<bool> reported_predicate;
  std::vector<shared::ScientificReference> observations;
  std::vector<shared::OpaqueValue> limits;
};

// A successful transport is distinct from satisfaction of a condition.
// Supplied evidence, even a proof label, is not independently verified here.
struct ExaminationResult {
  const Scope scope;
  const shared::OpaqueValue property;
  const Conclusion conclusion;
  const std::optional<Evidence> evidence;
};

namespace detail {
inline core::Error error(const Scope& scope, core::ErrorCode category, const char* message,
                         const char* code) {
  return {category, message, scope.feature.str(), scope.snapshot.str(), {}, code};
}

inline std::optional<core::Error> validate_scope(const Scope& scope) {
  if (scope.occurrence.empty() || (scope.revision && scope.revision->empty()))
    return error(scope, core::ErrorCode::invalid_argument, "Missing examination occurrence/revision",
                 "EXAMINATION_INVALID_SCOPE");
  for (const auto* ref : {&scope.subject, &scope.property, &scope.rule, &scope.domain}) {
    if (ref->validate())
      return error(scope, core::ErrorCode::invalid_argument, "Invalid examination reference",
                   "EXAMINATION_INVALID_SCOPE");
  }
  return {};
}

inline std::optional<core::Error> validate_request(const Request& request) {
  if (auto failure = validate_scope(request.scope))
    return failure;
  if (request.property.validate() || request.property.source_reference != request.scope.property)
    return error(request.scope, core::ErrorCode::invalid_argument, "Property reference differs",
                 "EXAMINATION_INCOMPATIBLE_SCOPE");
  if (request.scope.contract_version.str() != shared::contract_version)
    return error(request.scope, core::ErrorCode::unsupported_version, "Contract version differs",
                 "EXAMINATION_INCOMPATIBLE_SCOPE");
  if (request.scope.snapshot.str() != generated::specs_commit)
    return error(request.scope, core::ErrorCode::unsupported_version, "Snapshot differs",
                 "EXAMINATION_INCOMPATIBLE_SCOPE");
  const auto found = std::find_if(generated::features.begin(), generated::features.end(),
                                  [&](const auto& entry) {
                                    return entry.feature_id == request.scope.feature.str();
                                  });
  if (found == generated::features.end())
    return error(request.scope, core::ErrorCode::invalid_identifier, "Unknown feature",
                 "EXAMINATION_INVALID_SCOPE");
  const auto status = core::parse_execution_status(found->execution_status);
  if (!status || *status.value_if() != request.execution_status)
    return error(request.scope, core::ErrorCode::invalid_domain, "Catalogue mode differs",
                 "EXAMINATION_INCOMPATIBLE_SCOPE");
  const auto mode = check_mode(*status.value_if(), request.mode);
  if (!mode) {
    auto failure = *mode.error_if();
    failure.feature_id = request.scope.feature.str();
    failure.provenance = request.scope.snapshot.str();
    return failure;
  }
  return {};
}

inline std::optional<core::Error> validate_evidence(const Request& request, const Evidence& evidence) {
  if (evidence.scope != request.scope)
    return error(request.scope, core::ErrorCode::invalid_domain, "Evidence scope differs",
                 "EXAMINATION_INCOMPATIBLE_SCOPE");
  if (evidence.method.validate() || (evidence.content && evidence.content->validate()))
    return error(request.scope, core::ErrorCode::invalid_argument, "Invalid evidence provenance",
                 "EXAMINATION_INVALID_EVIDENCE");
  for (const auto& observation : evidence.observations)
    if (observation.validate())
      return error(request.scope, core::ErrorCode::invalid_argument, "Invalid observation reference",
                   "EXAMINATION_INVALID_EVIDENCE");
  for (const auto& limit : evidence.limits)
    if (limit.validate())
      return error(request.scope, core::ErrorCode::invalid_argument, "Invalid evidence limit",
                   "EXAMINATION_INVALID_EVIDENCE");
  switch (evidence.kind) {
  case EvidenceKind::incomplete_search:
    if (!evidence.reported_predicate)
      return {};
    break;
  case EvidenceKind::opaque_result:
  case EvidenceKind::witness_found:
  case EvidenceKind::supplied_proof:
    if (evidence.content && !evidence.reported_predicate)
      return {};
    break;
  case EvidenceKind::sampled_test:
  case EvidenceKind::finite_exhaustive:
  case EvidenceKind::supplied_result:
    if (evidence.content || evidence.reported_predicate)
      return {};
    break;
  case EvidenceKind::local_predicate:
    // This kind is produced by the local invocation path, not by supplied evidence.
    break;
  }
  return error(request.scope, core::ErrorCode::invalid_argument, "Invalid evidence kind/content",
               "EXAMINATION_INVALID_EVIDENCE");
}
} // namespace detail

[[nodiscard]] inline core::Result<ExaminationResult> inspect(const Request& request) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (request.mode != Mode::inspect)
    return detail::error(request.scope, core::ErrorCode::invalid_argument,
                         "Inspection requires inspection mode", "EXAMINATION_MODE_MISMATCH");
  return ExaminationResult{request.scope, request.property, Conclusion::not_examined, {}};
}

// The consumer may attach a supplied result, witness, search trace or proof, without
// an implicit evaluation. The consumer's contract remains responsible for its meaning.
[[nodiscard]] inline core::Result<ExaminationResult> capture_supplied(const Request& request,
                                                                    const Evidence& evidence) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (auto failure = detail::validate_evidence(request, evidence))
    return *failure;
  return ExaminationResult{request.scope, request.property,
                           request.mode == Mode::inspect ? Conclusion::not_examined
                                                         : Conclusion::not_established,
                           evidence};
}

// Local typed invocation only. The consumer must have checked the operation contract,
// inputs and scientific prerequisites; an exact scope match is not a substitute for PC11.
// Conditional/external invocation belongs to the explicit provider/consumer path.
// The result describes a predicate in its tested scope, never universal equivalence.
[[nodiscard]] inline core::Result<ExaminationResult>
examine_local_predicate(const Request& request, const Scope& evaluator_scope,
                        const shared::ScientificReference& method,
                        const std::function<core::Result<bool>()>& evaluator) {
  if (auto failure = detail::validate_request(request))
    return *failure;
  if (request.mode == Mode::inspect)
    return inspect(request);
  if (evaluator_scope != request.scope || method.validate())
    return detail::error(request.scope, core::ErrorCode::invalid_domain,
                         "Evaluator scope or provenance differs", "EXAMINATION_INCOMPATIBLE_SCOPE");
  if (request.execution_status != core::ExecutionStatus::executable || !evaluator)
    return detail::error(request.scope, core::ErrorCode::unavailable_capability,
                         "Compatible local executable evaluator unavailable",
                         "EXAMINATION_MEANS_UNAVAILABLE");
  try {
    const auto observed = evaluator();
    if (!observed)
      return *observed.error_if();
    const auto value = *observed.value_if();
    return ExaminationResult{request.scope, request.property,
                             value ? Conclusion::satisfied : Conclusion::refuted,
                             Evidence{request.scope, EvidenceKind::local_predicate, method, {}, value,
                                      {}, {}}};
  } catch (...) {
    return detail::error(request.scope, core::ErrorCode::internal_error, "Local evaluator failed",
                         "EXAMINATION_EVALUATOR_FAILED");
  }
}

// Provenance of a scientific value is independent of the value's numeric payload.
enum class ValuePurpose { observation, scientific_calibration, ml_parameter_learning, decision };
struct ValueIdentity {
  shared::ScientificReference quantity;
  std::string occurrence;
  shared::ScientificReference context;
  std::optional<std::string> unit;
  friend bool operator==(const ValueIdentity&, const ValueIdentity&) = default;
};
struct ScientificValue {
  ValueIdentity identity;
  ValuePurpose purpose;
  std::optional<shared::OpaqueValue> value;
  std::optional<shared::ScientificReference> method;
  std::vector<shared::ScientificReference> observations;
  std::vector<shared::OpaqueValue> limits;
};

// Conservative exact identity check; permitted explicit conversions are supplied by PC09.
// An absent quantity remains absent; no replacement value or calibration is inferred.
[[nodiscard]] inline core::Result<ScientificValue>
check_value(const ScientificValue& value, const ValueIdentity& expected,
            ValuePurpose expected_purpose) {
  if (value.identity != expected || value.purpose != expected_purpose)
    return core::Error{core::ErrorCode::invalid_domain, "Scientific value identity differs", {}, {},
                       {}, "EXAMINATION_INCOMPATIBLE_VALUE"};
  if (value.identity.occurrence.empty() || value.identity.quantity.validate() ||
      value.identity.context.validate() || (value.value && value.value->validate()) ||
      (value.method && value.method->validate()) || static_cast<unsigned>(value.purpose) > 3)
    return core::invalid("Invalid scientific value provenance");
  for (const auto& observation : value.observations)
    if (observation.validate())
      return core::invalid("Invalid scientific value observation");
  for (const auto& limit : value.limits)
    if (limit.validate())
      return core::invalid("Invalid scientific value limit");
  return value;
}

} // namespace tllib::examination
