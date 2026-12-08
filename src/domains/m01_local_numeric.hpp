#pragma once
#include "tllib/core/result.hpp"
#include "tllib/domains/evaluation/health.hpp"
#include <array>
#include <optional>
#include <span>
#include <tllib/domains/cohort/metrics.hpp>
#include <tllib/domains/expansion/resistance.hpp>
#include <tllib/domains/fidelity_to_invariant_core/local_metrics.hpp>
// Private arithmetic consumers: compatible operands and provider results are supplied.
namespace tllib::detail::m01 {
using core::Result;
using Scalar = std::optional<double>;
using Values = std::span<const double>;
using CohortMetrics = tllib::domains::cohort::CohortMetrics;
[[nodiscard]] Result<CohortMetrics> cohort_metrics(Values a, Values b);
using HealthInputs = tllib::domains::evaluation::HealthInputs;
[[nodiscard]] Result<double> health(const HealthInputs& input);
using ResistanceInputs = tllib::domains::expansion::ResistanceInputs;
[[nodiscard]] Result<double> resistance(const ResistanceInputs& input);
[[nodiscard]] Result<bool> matrix_structure(std::size_t order, std::span<const Values> rows);
[[nodiscard]] Result<bool> artifact_count_guard(std::size_t count);
[[nodiscard]] Result<bool> elder_count_guard(std::size_t count);
using ArtifactDistance = tllib::domains::fidelity_to_invariant_core::ArtifactDistance;
[[nodiscard]] Result<double> artifact_reference(std::span<const ArtifactDistance> candidates);
[[nodiscard]] Result<double> elder_average(std::span<const Scalar> distances);
[[nodiscard]] Result<bool> continuity_denominator_guard(double norm);
struct ContinuityInputs {
  Scalar change_norm, reference_norm, minimum;
  std::optional<bool> vitality_increase;
};
struct ContinuityValue {
  double continuity;
  double minimum;
  bool vitality_increase;
};
// Strict examination belongs to #344/#148.
[[nodiscard]] Result<ContinuityValue> continuity(const ContinuityInputs& input);
[[nodiscard]] Result<bool> finite_core_guard(std::size_t count);
[[nodiscard]] Result<bool> maximum_deviation_guard(double maximum);
struct ReplicationRow {
  double weight, deviation, maximum;
};
// nullopt represents an unavailable explicit finite representation, not empty.
[[nodiscard]] Result<double>
replication_quality(std::optional<std::span<const ReplicationRow>> rows, double lambda_t);
} // namespace tllib::detail::m01
