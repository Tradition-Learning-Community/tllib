#pragma once
#include <optional>
#include <tllib/core/result.hpp>
namespace tllib::domains::evaluation {
// TLC-FC-18-EVALUATION-016: supplied compatible float64 scalars only.
struct HealthInputs {
  std::optional<double> cohesion, diversity, resilience, adaptability, synergy;
  std::optional<double> cohesion_weight, diversity_weight, resilience_weight,
      adaptability_weight, synergy_weight;
};
[[nodiscard]] core::Result<double> system_health(const HealthInputs& input);
} // namespace tllib::domains::evaluation
