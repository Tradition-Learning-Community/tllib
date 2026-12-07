#pragma once

#include <cmath>
#include <cstdint>
#include <optional>
#include <tllib/domains/examination.hpp>

namespace tllib::domains::generational_propagation {

// GP022: counts are supplied; the operation neither discovers nor creates transmitters.
[[nodiscard]] inline core::Result<double> reproduction_rate(std::uint64_t new_transmitters,
                                                           std::uint64_t transmitters_at_t) {
  if (transmitters_at_t == 0)
    return core::Error{core::ErrorCode::invalid_argument, "Zero transmitter population",
                       "TLC-FC-29-GENERATIONAL-PROPAGATION-022", {}, {},
                       "ZeroTransmitterPopulation"};
  return static_cast<double>(new_transmitters) / static_cast<double>(transmitters_at_t);
}

enum class ReproductionRegime { decline, fragile_stability, expansion };

// GP023: the input is a supplied rate in its native representation; no tolerance.
[[nodiscard]] inline core::Result<ReproductionRegime> reproduction_regime(double R) {
  const auto order = examination::compare_strict(R, 1.0);
  if (order == std::partial_ordering::unordered)
    return core::Error{core::ErrorCode::invalid_domain, "Unordered reproduction rate",
                       "TLC-FC-29-GENERATIONAL-PROPAGATION-023", {}, {},
                       "EXAMINATION_UNORDERED_VALUES"};
  if (order == std::partial_ordering::less)
    return ReproductionRegime::decline;
  if (order == std::partial_ordering::equivalent)
    return ReproductionRegime::fragile_stability;
  return ReproductionRegime::expansion;
}

// GP024: only final supplied quantities. No provider is implicitly resolved or invoked.
// Missing operands are reported before the denominator is examined.
[[nodiscard]] inline core::Result<double>
critical_reproduction_threshold(std::optional<double> sigma_R_squared,
                                std::optional<double> expected_R,
                                std::optional<double> f_rho_kappa) {
  constexpr const char* feature = "TLC-FC-29-GENERATIONAL-PROPAGATION-024";
  if (!sigma_R_squared || !expected_R || !f_rho_kappa)
    return core::Error{core::ErrorCode::unavailable_capability,
                       "Required final reproduction quantity unavailable", feature, {}, {},
                       "CriticalThresholdProviderUnavailable"};
  if (*expected_R == 0.0)
    return core::Error{core::ErrorCode::invalid_argument, "Zero expected reproduction", feature,
                       {}, {}, "ZeroExpectedReproduction"};
  // Nonfinite native representations do not yield a valid finite scalar calculation.
  if (!std::isfinite(*sigma_R_squared) || !std::isfinite(*expected_R) ||
      !std::isfinite(*f_rho_kappa))
    return core::Error{core::ErrorCode::invalid_domain, "Nonfinite reproduction operand", feature,
                       {}, {}};
  const double result = 1.0 + (*sigma_R_squared / *expected_R) * *f_rho_kappa;
  if (!std::isfinite(result))
    return core::Error{core::ErrorCode::out_of_range, "Reproduction threshold is not finite",
                       feature, {}, {}};
  return result;
}

} // namespace tllib::domains::generational_propagation
