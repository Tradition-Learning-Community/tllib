#pragma once

#include <tllib/domains/examination.hpp>

namespace tllib::domains::robustness {

// TLC-FC-20-ROBUSTNESS-034: no alternate threshold or calibration parameter.
[[nodiscard]] inline core::Result<bool> evaluate_robustness_034(double Q_rob_T) {
  return examination::strictly_greater(Q_rob_T, 0.75);
}

} // namespace tllib::domains::robustness
