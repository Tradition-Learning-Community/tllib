#pragma once
#include "reduction.hpp"
#include <algorithm>
#include <cmath>
#include <span>
namespace tllib::detail::numeric {
[[nodiscard]] inline core::Result<double> norm(std::span<const double> x, const core::Error& empty,
                                               const core::Error& invalid) {
  if (x.empty())
    return empty;
  double n = 0;
  for (double v : x) {
    if (!std::isfinite(v))
      return invalid;
    n = std::hypot(n, v);
  }
  if (!std::isfinite(n))
    return invalid;
  return n;
}
[[nodiscard]] inline core::Result<double> dot(std::span<const double> a, std::span<const double> b,
                                              const core::Error& mismatch, const core::Error& empty,
                                              const core::Error& invalid) {
  return weighted_sum_nonempty(a, b, mismatch, empty, invalid);
}
[[nodiscard]] inline core::Result<double>
euclidean(std::span<const double> a, std::span<const double> b, const core::Error& mismatch,
          const core::Error& empty, const core::Error& invalid) {
  if (a.size() != b.size())
    return mismatch;
  if (a.empty())
    return empty;
  double d = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    auto diff = subtract(a[i], b[i], invalid);
    if (!diff)
      return *diff.error_if();
    d = std::hypot(d, *diff.value_if());
  }
  if (!std::isfinite(d))
    return invalid;
  return d;
}
// Internal scaling preserves the normalized-inner-product formula and does not alter input
// profiles.
[[nodiscard]] inline core::Result<double>
cosine(std::span<const double> a, std::span<const double> b, const core::Error& mismatch,
       const core::Error& empty, const core::Error& zero, const core::Error& invalid) {
  if (a.size() != b.size())
    return mismatch;
  if (a.empty())
    return empty;
  double sa = 0, sb = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i]))
      return invalid;
    sa = std::max(sa, std::abs(a[i]));
    sb = std::max(sb, std::abs(b[i]));
  }
  if (sa == 0 || sb == 0)
    return zero;
  double na = 0, nb = 0, ab = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double x = a[i] / sa, y = b[i] / sb;
    na = std::hypot(na, x);
    nb = std::hypot(nb, y);
    ab += x * y;
  }
  return divide_nonzero(ab, na * nb, zero, invalid);
}
} // namespace tllib::detail::numeric
