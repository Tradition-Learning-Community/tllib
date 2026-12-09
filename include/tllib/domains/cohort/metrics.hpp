#pragma once
#include <span>
#include <tllib/core/representation.hpp>
#include <tllib/core/result.hpp>
namespace tllib::domains::cohort {
// COHORT-002, local calculation only. Profiles must already be validated and
// scientifically compatible, with their source coordinate order preserved.
struct CohortMetrics {
  double euclidean_distance;
  double cosine_similarity;
};
[[nodiscard]] core::Result<CohortMetrics> cohort_metrics(std::span<const double> a,
                                                         std::span<const double> b);
// Both signatures are caller-supplied descriptions of the validated numeric operands.
// Matching descriptions do not resolve the source coordinate-domain reservations.
[[nodiscard]] core::Result<CohortMetrics>
cohort_metrics(std::span<const double> a, const core::RepresentationSignature& left,
               std::span<const double> b, const core::RepresentationSignature& right);
} // namespace tllib::domains::cohort
