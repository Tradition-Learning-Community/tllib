#pragma once
#include <span>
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
} // namespace tllib::domains::cohort
