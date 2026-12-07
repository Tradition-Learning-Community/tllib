#pragma once

#include <cstdint>
#include <optional>
#include <tllib/core/result.hpp>

namespace tllib::domains::generational_propagation {

// GP022: counts are supplied; no discovery or creation of transmitters.
// Unrepresentable float64 counts are a technical refusal, not a scientific threshold.
[[nodiscard]] core::Result<double> reproduction_rate(std::uint64_t new_transmitters,
                                                     std::uint64_t transmitters_at_t);

enum class ReproductionRegime { decline, fragile_stability, expansion };

// GP023: exact comparison of the supplied native rate; no tolerance.
[[nodiscard]] core::Result<ReproductionRegime> reproduction_regime(double R);

// GP024: only final supplied quantities, without statistical estimation or
// implicit providers. The compiled consumer reuses the private PC12 arithmetic.
[[nodiscard]] core::Result<double>
critical_reproduction_threshold(std::optional<double> sigma_R_squared,
                                std::optional<double> expected_R,
                                std::optional<double> f_rho_kappa);

} // namespace tllib::domains::generational_propagation
