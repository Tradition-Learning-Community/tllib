#pragma once

#include <tllib/domains/examination.hpp>
#include <tllib/generated/feature_metadata.hpp>

namespace tllib::domains::fairness {

// TLC-FC-21-FAIRNESS-017: source-declared operational constant, not calibrated.
[[nodiscard]] inline core::Result<bool> assess_fairness_017(double E_ctx_T) {
  auto result = examination::strictly_greater(E_ctx_T, 0.6);
  if (!result) {
    auto failure = *result.error_if();
    failure.feature_id = "TLC-FC-21-FAIRNESS-017";
    failure.provenance = std::string(generated::specs_commit);
    return failure;
  }
  return result;
}

} // namespace tllib::domains::fairness
