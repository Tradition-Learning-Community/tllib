#pragma once
#include "tllib/core/result.hpp"
#include <cmath>
namespace tllib::detail::numeric {
// Private float64 arithmetic: compatibility and scientific errors are supplied by callers.
[[nodiscard]] inline core::Result<double> add(double a, double b, const core::Error& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return invalid;
  const double v = a + b;
  if (!std::isfinite(v))
    return invalid;
  return v;
}
[[nodiscard]] inline core::Result<double> subtract(double a, double b, const core::Error& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return invalid;
  const double v = a - b;
  if (!std::isfinite(v))
    return invalid;
  return v;
}
[[nodiscard]] inline core::Result<double> multiply(double a, double b, const core::Error& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return invalid;
  const double v = a * b;
  if (!std::isfinite(v))
    return invalid;
  return v;
}
[[nodiscard]] inline core::Result<double>
divide_nonzero(double a, double b, const core::Error& zero, const core::Error& invalid) {
  if (!std::isfinite(a) || !std::isfinite(b))
    return invalid;
  if (b == 0.0)
    return zero;
  const double v = a / b;
  if (!std::isfinite(v))
    return invalid;
  return v;
}
[[nodiscard]] inline core::Result<double> exponential(double x, const core::Error& invalid) {
  if (!std::isfinite(x))
    return invalid;
  const double v = std::exp(x);
  if (!std::isfinite(v))
    return invalid;
  return v;
}
} // namespace tllib::detail::numeric
