#pragma once

#include <tllib/domains/examination.hpp>

namespace tllib::domains::fairness {

// TLC-FC-21-FAIRNESS-017: source-declared operational constant, not calibrated.
[[nodiscard]] inline core::Result<bool> assess_fairness_017(double E_ctx_T) {
  return examination::strictly_greater(E_ctx_T, 0.6);
}

} // namespace tllib::domains::fairness
