#pragma once
#include <optional>
#include <tllib/core/result.hpp>
namespace tllib::domains::drift_and_correction {
// DRI015: only already supplied compatible provider-final quantities.
// This observation never performs or schedules a reset.
struct ContinuityInputs {
  std::optional<double> projection_change_norm, projection_X_norm, C_min;
  std::optional<bool> vitality_increase;
};
struct ResetContinuityResult {
  double C_cont;
  bool admissible;
};
[[nodiscard]] core::Result<ResetContinuityResult> reset_continuity(const ContinuityInputs& input);
[[nodiscard]] core::Result<bool> continuity_denominator_guard(double norm);
} // namespace tllib::domains::drift_and_correction
