#pragma once

#include <tllib/domains/examination.hpp>
#include <tllib/generated/feature_metadata.hpp>

namespace tllib::domains::robustness {

// TLC-FC-20-ROBUSTNESS-034: no alternate threshold or calibration parameter.
[[nodiscard]] inline core::Result<bool> evaluate_robustness_034(double Q_rob_T) {
  auto result = examination::strictly_greater(Q_rob_T, 0.75);
  if (!result) {
    auto failure = *result.error_if();
    failure.feature_id = "TLC-FC-20-ROBUSTNESS-034";
    failure.provenance = std::string(generated::specs_commit);
    return failure;
  }
  return result;
}

} // namespace tllib::domains::robustness
