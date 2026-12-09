#include "../detail/numeric/scalar.hpp"
#include <bit>
#include <cmath>
#include <limits>
#include <tllib/domains/examination.hpp>
#include <tllib/domains/generational_propagation/reproduction.hpp>
#include <tllib/generated/feature_metadata.hpp>

namespace tllib::domains::generational_propagation {
namespace {
constexpr auto gp22 = "TLC-FC-29-GENERATIONAL-PROPAGATION-022";
constexpr auto gp23 = "TLC-FC-29-GENERATIONAL-PROPAGATION-023";
constexpr auto gp24 = "TLC-FC-29-GENERATIONAL-PROPAGATION-024";
core::Error error(const char* feature, core::ErrorCode category, const char* message,
                  std::optional<std::string> stable = {}) {
  return {category, message, feature, std::string(generated::specs_commit), {}, std::move(stable)};
}
bool exactly_representable(std::uint64_t value) {
  if (!value)
    return true;
  // Number of significant binary digits after removing trailing zeros.
  return std::bit_width(value) - static_cast<unsigned>(std::countr_zero(value)) <=
         static_cast<unsigned>(std::numeric_limits<double>::digits);
}
} // namespace

core::Result<double> reproduction_rate(std::uint64_t new_transmitters,
                                       std::uint64_t transmitters_at_t) {
  const auto zero = [] {
    return error(gp22, core::ErrorCode::invalid_argument, "Zero transmitter population",
                 "ZeroTransmitterPopulation");
  };
  if (!transmitters_at_t)
    return zero();
  const auto bad = [] {
    return error(gp22, core::ErrorCode::out_of_range,
                 "Unrepresentable float64 transmitter count or ratio");
  };
  if (!exactly_representable(new_transmitters) || !exactly_representable(transmitters_at_t))
    return bad();
  return detail::numeric::divide_nonzero(static_cast<double>(new_transmitters),
                                         static_cast<double>(transmitters_at_t), zero, bad);
}

core::Result<ReproductionRegime> reproduction_regime(double R) {
  const auto order = examination::compare_strict(R, 1.0);
  if (order == std::partial_ordering::unordered)
    return error(gp23, core::ErrorCode::invalid_domain, "Unordered reproduction rate",
                 "EXAMINATION_UNORDERED_VALUES");
  if (order == std::partial_ordering::less)
    return ReproductionRegime::decline;
  if (order == std::partial_ordering::equivalent)
    return ReproductionRegime::fragile_stability;
  return ReproductionRegime::expansion;
}

core::Result<double> critical_reproduction_threshold(std::optional<double> sigma_R_squared,
                                                     std::optional<double> expected_R,
                                                     std::optional<double> f_rho_kappa) {
  if (!sigma_R_squared || !expected_R || !f_rho_kappa)
    return error(gp24, core::ErrorCode::unavailable_capability,
                 "Required final reproduction quantity unavailable",
                 "CriticalThresholdProviderUnavailable");
  const auto zero = [] {
    return error(gp24, core::ErrorCode::invalid_argument, "Zero expected reproduction",
                 "ZeroExpectedReproduction");
  };
  if (*expected_R == 0.0)
    return zero();
  if (!std::isfinite(*sigma_R_squared) || !std::isfinite(*expected_R) ||
      !std::isfinite(*f_rho_kappa))
    return error(gp24, core::ErrorCode::invalid_domain, "Nonfinite reproduction operand");
  const auto bad = [] {
    return error(gp24, core::ErrorCode::out_of_range,
                 "Unrepresentable float64 reproduction threshold");
  };
  auto ratio = detail::numeric::divide_nonzero(*sigma_R_squared, *expected_R, zero, bad);
  if (!ratio)
    return *ratio.error_if();
  auto product = detail::numeric::multiply(*ratio.value_if(), *f_rho_kappa, bad);
  if (!product)
    return *product.error_if();
  return detail::numeric::add(1.0, *product.value_if(), bad);
}
} // namespace tllib::domains::generational_propagation
