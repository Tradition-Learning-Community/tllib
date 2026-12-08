#include "m01_local_numeric.hpp"
#include "detail/numeric/vector.hpp"
#include <cmath>
#include <initializer_list>
#include <string>
#include <string_view>
#include <tllib/domains/cohort/trait_profile.hpp>
#include <tllib/domains/drift_and_correction/continuity.hpp>
#include <tllib/domains/examination.hpp>
#include <tllib/domains/values/coherence_matrix.hpp>
#include <tllib/generated/feature_metadata.hpp>

namespace tllib::detail::m01 {
namespace n = tllib::detail::numeric;
using core::Error;
using core::ErrorCode;
namespace {
constexpr auto snapshot = "8d45656a9384c437bc972e0414735e2b689617c2";
constexpr auto cohort = "TLC-FC-16-COHORT-002";
constexpr auto values = "TLC-FC-09-VALUES-018";
constexpr auto evaluation = "TLC-FC-18-EVALUATION-016";
constexpr auto expansion = "TLC-FC-30-EXPANSION-014";
constexpr auto fid6 = "TLC-FC-35-FIDELITY-TO-INVARIANT-CORE-006";
constexpr auto fid7 = "TLC-FC-35-FIDELITY-TO-INVARIANT-CORE-007";
constexpr auto fid8 = "TLC-FC-35-FIDELITY-TO-INVARIANT-CORE-008";
constexpr auto fid9 = "TLC-FC-35-FIDELITY-TO-INVARIANT-CORE-009";
constexpr auto dri15 = "TLC-FC-32-DRIFT-AND-CORRECTION-015";
constexpr auto dri16 = "TLC-FC-32-DRIFT-AND-CORRECTION-016";
constexpr auto gp9 = "TLC-FC-29-GENERATIONAL-PROPAGATION-009";
constexpr auto gp10 = "TLC-FC-29-GENERATIONAL-PROPAGATION-010";
constexpr auto gp11 = "TLC-FC-29-GENERATIONAL-PROPAGATION-011";
Error error(const char* feature, const char* code,
            ErrorCode category = ErrorCode::invalid_argument) {
  return {category, code, feature, snapshot, {}, code};
}
// Technical float64 boundary, not a scientific threshold or new normative code.
Error numeric_failure(const char* feature) {
  return {ErrorCode::out_of_range,
          "Invalid or unrepresentable float64 arithmetic",
          feature,
          snapshot,
          {},
          {}};
}
auto lazy_error(const char* feature, const char* code,
                ErrorCode category = ErrorCode::invalid_argument) {
  return [=] { return error(feature, code, category); };
}
auto lazy_numeric_failure(const char* feature) {
  return [=] { return numeric_failure(feature); };
}
Result<bool> count_guard(std::size_t count, const auto& zero) {
  if (count == 0)
    return zero();
  return true;
}
Result<bool> denominator_guard(double v, const auto& zero, const auto& invalid) {
  if (!std::isfinite(v))
    return invalid();
  if (v == 0)
    return zero();
  return true;
}
} // namespace
Result<CohortMetrics> cohort_metrics(Values a, Values b) {
  const auto shape = lazy_error(cohort, "InvalidTraitCoordinateCount", ErrorCode::invalid_shape);
  const auto bad = lazy_numeric_failure(cohort);
  if (!domains::cohort::validate_profile_coordinates(domains::cohort::trait_profile_id, a.size()) ||
      !domains::cohort::validate_profile_coordinates(domains::cohort::trait_profile_id, b.size()))
    return shape();
  auto d = n::euclidean(a, b, shape, shape, bad);
  if (!d)
    return *d.error_if();
  auto c = n::cosine(a, b, shape, shape, lazy_error(cohort, "ZeroCosineNorm"), bad);
  if (!c)
    return *c.error_if();
  return CohortMetrics{*d.value_if(), *c.value_if()};
}
Result<double> health(const HealthInputs& x) {
  const auto missing = lazy_error(evaluation, "HealthMetricOperandRequired");
  const auto bad = lazy_numeric_failure(evaluation);
  const std::array components{x.cohesion, x.diversity, x.resilience, x.adaptability, x.synergy};
  const std::array weights{x.cohesion_weight, x.diversity_weight, x.resilience_weight,
                           x.adaptability_weight, x.synergy_weight};
  for (std::size_t i = 0; i < components.size(); ++i)
    if (!components[i] || !weights[i])
      return missing();
  std::array<double, 5> v{}, w{};
  for (std::size_t i = 0; i < v.size(); ++i) {
    v[i] = *components[i];
    w[i] = *weights[i];
  }
  return n::weighted_sum_nonempty(v, w, missing, missing, bad);
}
Result<double> resistance(const ResistanceInputs& x) {
  const auto missing = lazy_error(expansion, "ResistanceOperandUnavailable");
  if (!x.cultural || !x.social || !x.political || !x.economic)
    return missing();
  const std::array v{*x.cultural, *x.social, *x.political, *x.economic};
  return n::sum_nonempty(v, missing, lazy_numeric_failure(expansion));
}
Result<bool> matrix_structure(std::size_t order, std::span<const Values> rows) {
  if (order == 0)
    return error(values, "VALUES_DECLARED_ORDER_MISMATCH", ErrorCode::invalid_shape);
  for (const auto row : rows)
    if (row.size() != rows.size())
      return error(values, "VALUES_NON_SQUARE_MATRIX", ErrorCode::invalid_shape);
  if (rows.size() != order)
    return error(values, "VALUES_DECLARED_ORDER_MISMATCH", ErrorCode::invalid_shape);
  for (const auto row : rows)
    for (const double v : row)
      if (!(v >= -1 && v <= 1))
        return error(values, "VALUES_ENTRY_OUTSIDE_CLOSED_INTERVAL", ErrorCode::out_of_range);
  return true;
}
Result<bool> artifact_count_guard(std::size_t count) {
  return count_guard(count, lazy_error(fid7, "EmptyValidatedArtifactSet"));
}
Result<bool> elder_count_guard(std::size_t count) {
  return count_guard(count, lazy_error(fid9, "EmptyElderCouncil"));
}
Result<double> artifact_reference(std::span<const ArtifactDistance> candidates) {
  auto guard = artifact_count_guard(candidates.size());
  if (!guard)
    return error(fid6, "EmptyValidatedArtifactSet");
  for (const auto& x : candidates)
    if (!x.projection_available)
      return error(fid6, "ProjectionProviderUnavailable", ErrorCode::unavailable_capability);
  for (const auto& x : candidates)
    if (!x.norm)
      return error(fid6, "NormProviderUnavailable", ErrorCode::unavailable_capability);
  return n::minimum_mapped_nonempty(
      candidates.size(), [&](std::size_t i) -> Result<double> { return *candidates[i].norm; },
      lazy_error(fid6, "EmptyValidatedArtifactSet"), lazy_numeric_failure(fid6));
}
Result<double> elder_average(std::span<const Scalar> distances) {
  auto guard = elder_count_guard(distances.size());
  if (!guard)
    return error(fid8, "EmptyElderCouncil");
  for (const auto& x : distances)
    if (!x)
      return error(fid8, "ElderDistanceProviderUnavailable", ErrorCode::unavailable_capability);
  const auto bad = lazy_numeric_failure(fid8);
  const auto empty = lazy_error(fid8, "EmptyElderCouncil");
  auto total = n::sum_mapped_nonempty(
      distances.size(), [&](std::size_t i) -> Result<double> { return *distances[i]; }, empty, bad);
  if (!total)
    return *total.error_if();
  return n::divide_by_count(*total.value_if(), distances.size(), empty, bad);
}
Result<bool> continuity_denominator_guard(double norm) {
  return denominator_guard(norm, lazy_error(dri16, "ResetContinuityDenominatorZero"),
                           lazy_numeric_failure(dri16));
}
Result<ContinuityValue> continuity(const ContinuityInputs& x) {
  if (!x.change_norm || !x.reference_norm || !x.minimum || !x.vitality_increase)
    return error(dri15, "ResetContinuityProviderUnavailable", ErrorCode::unavailable_capability);
  const auto bad = lazy_numeric_failure(dri15);
  if (!std::isfinite(*x.minimum))
    return bad();
  auto guard = continuity_denominator_guard(*x.reference_norm);
  if (!guard)
    return *x.reference_norm == 0 ? error(dri15, "ResetContinuityDenominatorZero") : bad();
  auto q = n::divide_nonzero(*x.change_norm, *x.reference_norm,
                             lazy_error(dri15, "ResetContinuityDenominatorZero"), bad);
  if (!q)
    return *q.error_if();
  auto c = n::subtract(1, *q.value_if(), bad);
  if (!c)
    return *c.error_if();
  return ContinuityValue{*c.value_if(), *x.minimum, *x.vitality_increase};
}
Result<bool> finite_core_guard(std::size_t count) {
  return count_guard(count, lazy_error(gp10, "EmptyInvariantCore"));
}
Result<bool> maximum_deviation_guard(double maximum) {
  return denominator_guard(maximum, lazy_error(gp11, "ZeroMaximumDeviation"),
                           lazy_numeric_failure(gp11));
}
Result<double> replication_quality(std::optional<std::span<const ReplicationRow>> rows,
                                   double lambda_t) {
  if (!rows)
    return error(gp9, "CoreCardinalityRepresentationUnavailable",
                 ErrorCode::unavailable_capability);
  auto count = finite_core_guard(rows->size());
  if (!count)
    return error(gp9, "EmptyInvariantCore");
  const auto bad = lazy_numeric_failure(gp9);
  if (rows->size() > 9007199254740992ULL)
    return bad();
  for (const auto& x : *rows) {
    auto guard = maximum_deviation_guard(x.maximum);
    if (!guard)
      return x.maximum == 0 ? error(gp9, "ZeroMaximumDeviation") : bad();
  }
  auto decay = n::exponential(-lambda_t, bad);
  if (!decay)
    return *decay.error_if();
  const auto empty = lazy_error(gp9, "EmptyInvariantCore");
  auto total = n::sum_mapped_nonempty(
      rows->size(),
      [&](std::size_t i) -> Result<double> {
        const auto& x = (*rows)[i];
        auto q =
            n::divide_nonzero(x.deviation, x.maximum, lazy_error(gp9, "ZeroMaximumDeviation"), bad);
        if (!q)
          return *q.error_if();
        auto residual = n::subtract(1, *q.value_if(), bad);
        if (!residual)
          return *residual.error_if();
        auto term = n::multiply(x.weight, *residual.value_if(), bad);
        if (!term)
          return *term.error_if();
        return n::multiply(*term.value_if(), *decay.value_if(), bad);
      },
      empty, bad);
  if (!total)
    return *total.error_if();
  return n::divide_by_count(*total.value_if(), rows->size(), empty, bad);
}
} // namespace tllib::detail::m01

namespace tllib::domains::evaluation {
core::Result<double> system_health(const HealthInputs& input) {
  return detail::m01::health(input);
}
} // namespace tllib::domains::evaluation

namespace tllib::domains::cohort {
core::Result<CohortMetrics> cohort_metrics(std::span<const double> a, std::span<const double> b) {
  return detail::m01::cohort_metrics(a, b);
}
core::Result<CohortMetrics> cohort_metrics(std::span<const double> a,
                                           const core::RepresentationSignature& left,
                                           std::span<const double> b,
                                           const core::RepresentationSignature& right) {
  const auto failure = [](core::Error error) {
    error.feature_id = "TLC-FC-16-COHORT-002";
    error.provenance = std::string(generated::specs_commit);
    return error;
  };
  const auto valid_shape = [](const core::RepresentationSignature& signature) {
    return signature.shape.size() == 1 && signature.shape.front() == trait_order.size();
  };
  if (a.size() != trait_order.size() || b.size() != trait_order.size() || !valid_shape(left) ||
      !valid_shape(right))
    return failure(core::Error{core::ErrorCode::invalid_shape,
                               "Exactly twelve ordered float64 coordinates required",
                               {},
                               {},
                               {},
                               "InvalidTraitCoordinateCount"});
  if (left.scalar_type != "float64" || right.scalar_type != "float64")
    return failure(core::invalid("Explicit float64 representations required"));
  auto match = core::require_same_representation(left, right);
  if (!match)
    return failure(*match.error_if());
  return cohort_metrics(a, b);
}
} // namespace tllib::domains::cohort

namespace tllib::domains::expansion {
core::Result<double> resistance_total(const ResistanceInputs& input) {
  return detail::m01::resistance(input);
}

core::Result<double>
resistance_total_checked(const ResistanceInputs& input,
                         const std::array<core::RepresentationSignature, 4>& signatures) {
  for (const auto& signature : signatures) {
    if (!signature.shape.empty() || signature.scalar_type != "float64" ||
        !core::require_same_representation(signatures.front(), signature))
      return core::Error{core::ErrorCode::invalid_argument,
                         "Missing or incompatible resistance addition semantics",
                         "TLC-FC-30-EXPANSION-014",
                         std::string(generated::specs_commit),
                         {},
                         "ResistanceOperandUnavailable"};
  }
  return resistance_total(input);
}
} // namespace tllib::domains::expansion

namespace tllib::domains::drift_and_correction {
core::Result<ResetContinuityResult> reset_continuity(const ContinuityInputs& input) {
  auto value = detail::m01::continuity({input.projection_change_norm, input.projection_X_norm,
                                        input.C_min, input.vitality_increase});
  if (!value)
    return *value.error_if();
  const auto& v = *value.value_if();
  // Use PC29's shared strict comparison; the reset rule remains local.
  auto above = examination::strictly_greater(v.continuity, v.minimum);
  if (!above)
    return *above.error_if();
  return ResetContinuityResult{v.continuity, *above.value_if() && v.vitality_increase};
}
core::Result<bool> continuity_denominator_guard(double norm) {
  return detail::m01::continuity_denominator_guard(norm);
}
} // namespace tllib::domains::drift_and_correction

namespace tllib::domains::fidelity_to_invariant_core {
core::Result<double> artifact_reference(std::span<const ArtifactDistance> candidates) {
  return detail::m01::artifact_reference(candidates);
}
core::Result<bool> artifact_count_guard(std::size_t count) {
  return detail::m01::artifact_count_guard(count);
}
core::Result<double> elder_average(std::span<const std::optional<double>> distances) {
  return detail::m01::elder_average(distances);
}
core::Result<bool> elder_count_guard(std::size_t count) {
  return detail::m01::elder_count_guard(count);
}
} // namespace tllib::domains::fidelity_to_invariant_core

namespace tllib::domains::values {
core::Result<CoherenceMatrixValidationResult>
validate_systemic_coherence_matrix_structure(std::size_t declared_order,
                                             std::span<const std::span<const double>> rows) {
  const auto checked = detail::m01::matrix_structure(declared_order, rows);
  if (!checked)
    return *checked.error_if();
  constexpr std::string_view id = "TLC-FC-09-VALUES-018";
  const auto fid = core::FeatureId::parse(id);
  if (!fid)
    return *fid.error_if();
  // Exact references from the locked handoff trace; no source checkout is needed at runtime.
  const auto reference = [](std::string path, std::optional<std::string> object = {},
                            std::optional<shared::LineRange> lines = {}) {
    return shared::ScientificReference{
        std::move(path), std::move(object), {}, {}, std::string(generated::specs_commit), lines};
  };
  shared::Traceability trace;
  trace.categories[0] = {
      reference("maths/09-values/values.md", "TLC-SO-VALUES-047", shared::LineRange{23, 23})};
  trace.categories[1] = {reference("registry/math-contracts/TLC-FC-09-VALUES-018/contract.yaml",
                                   "TLC-MC-TLC-FC-09-VALUES-018")};
  trace.categories[2] = {
      reference("registry/ir/TLC-FC-09-VALUES-018/ir.yaml", "TLC-IR-TLC-FC-09-VALUES-018"),
      reference("ir/TLC-FC-09-VALUES-018/active-ir.yaml", "TLC-IR-TLC-FC-09-VALUES-018-ACTIVE"),
      reference("ir/TLC-FC-09-VALUES-018/ir-functional.candidate.json",
                "TLC-IR-TLC-FC-09-VALUES-018-FUNCTIONAL"),
      reference("ir/TLC-FC-09-VALUES-018/ir-semantic.candidate.json",
                "TLC-IR-TLC-FC-09-VALUES-018-SEMANTIC")};
  trace.categories[3] = {reference("registry/optimized-ir/values/TLC-FC-09-VALUES-018/ir.yaml")};
  trace.categories[4] = {
      reference("registry/algorithms/values/TLC-FC-09-VALUES-018/algorithm.yaml")};
  trace.categories[5] = {reference("registry/test-plans/TLC-FC-09-VALUES-018/test-plan.yaml",
                                   "TLC-TP-TLC-FC-09-VALUES-018")};
  trace.categories[6] = {reference("registry/oracles/values/TLC-FC-09-VALUES-018/oracle.yaml")};
  trace.categories[7] = {reference("registry/domain-finalization/values/feature-status.yaml"),
                         reference("registry/domain-finalization/values/module-specification.yaml"),
                         reference("registry/domain-finalization/values/patterns.yaml"),
                         reference("registry/domain-finalization/values/decision-required.yaml")};
  auto collection = [](std::initializer_list<shared::ScientificReference> refs) {
    shared::ReferenceCollection out;
    out.kind = shared::CollectionKind::ordered_set;
    out.minimum = refs.size();
    out.maximum = refs.size();
    out.membership = "exact";
    out.ordering = "required";
    out.duplicates = "forbidden";
    for (const auto& ref : refs)
      out.members.emplace_back(ref);
    return out;
  };
  const auto& ir = trace.categories[2];
  auto relation =
      reference("registry/math-contracts/TLC-FC-09-VALUES-018/contract.yaml", "TLC-SR-VALUES-046");
  shared::DescriptorEnvelope envelope{
      *fid.value_if(),
      "CoherenceMatrixValidationResult",
      {{"source_references", collection({trace.categories[0].front(), relation})},
       {"active_ir", collection({ir[0], ir[1]})},
       {"historical_comparison_only", collection({ir[2], ir[3]})}},
      {},
      {},
      trace,
      core::PackageStatus::finalized,
      core::ScientificStatus::external_provider_required,
      core::ExecutionStatus::conditionally_executable};
  for (const auto unresolved : {"UNRES-M", "UNRES-ENDPOINTS", "UNRES-CATEGORIES", "UNRES-OUTPUT"})
    envelope.unresolved.push_back(
        {unresolved, "undefined_behavior",
         reference("registry/ir/TLC-FC-09-VALUES-018/ir.yaml", unresolved),
         "coherence-category-evaluation", shared::UnresolvedStatus::preserved_unresolved});
  if (auto failure = envelope.validate())
    return *failure;
  return CoherenceMatrixValidationResult{true, std::move(envelope),
                                         "TLC-EA-TLC-FC-09-VALUES-018-001"};
}
} // namespace tllib::domains::values
