#pragma once
#include "tllib/core/result.hpp"
#include <cmath>
#include <concepts>
#include <functional>
namespace tllib::detail::numeric {
// Accept existing Error values and allocation-free typed factories. Only the selected
// refusal materializes its full error; success never calls a factory.
[[nodiscard]] inline core::Error materialize_error(const core::Error& error) {
  return error;
}
template <class Factory>
  requires std::invocable<const Factory&> &&
           std::same_as<std::invoke_result_t<const Factory&>, core::Error>
[[nodiscard]] core::Error materialize_error(const Factory& factory) {
  return std::invoke(factory);
}
// Private float64 arithmetic: compatibility and scientific errors are supplied by callers.
[[nodiscard]] inline core::Result<double> add(double a, double b, const auto& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return materialize_error(invalid);
  const double v = a + b;
  if (!std::isfinite(v))
    return materialize_error(invalid);
  return v;
}
[[nodiscard]] inline core::Result<double> subtract(double a, double b, const auto& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return materialize_error(invalid);
  const double v = a - b;
  if (!std::isfinite(v))
    return materialize_error(invalid);
  return v;
}
[[nodiscard]] inline core::Result<double> multiply(double a, double b, const auto& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return materialize_error(invalid);
  const double v = a * b;
  if (!std::isfinite(v))
    return materialize_error(invalid);
  return v;
}
[[nodiscard]] inline core::Result<double> divide_nonzero(double a, double b, const auto& zero,
                                                         const auto& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return materialize_error(invalid);
  if (b == 0.0)
    return materialize_error(zero);
  const double v = a / b;
  if (!std::isfinite(v))
    return materialize_error(invalid);
  return v;
}
[[nodiscard]] inline core::Result<double> exponential(double x, const auto& invalid) {
  if (!std::isfinite(x))
    return materialize_error(invalid);
  const double v = std::exp(x);
  if (!std::isfinite(v))
    return materialize_error(invalid);
  return v;
}
} // namespace tllib::detail::numeric
