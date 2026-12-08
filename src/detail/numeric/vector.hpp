#pragma once
#include "reduction.hpp"
#include <algorithm>
#include <cmath>
#include <span>
namespace tllib::detail::numeric {
[[nodiscard]] inline core::Result<double> norm(std::span<const double> x, const auto& empty,
                                               const auto& invalid) {
  if (x.empty())
    return materialize_error(empty);
  double n = 0;
  for (double v : x) {
    if (!std::isfinite(v))
      return materialize_error(invalid);
    n = std::hypot(n, v);
  }
  if (!std::isfinite(n))
    return materialize_error(invalid);
  return n;
}
[[nodiscard]] inline core::Result<double> dot(std::span<const double> a, std::span<const double> b,
                                              const auto& mismatch, const auto& empty,
                                              const auto& invalid) {
  return weighted_sum_nonempty(a, b, mismatch, empty, invalid);
}
[[nodiscard]] inline core::Result<double> euclidean(std::span<const double> a,
                                                    std::span<const double> b, const auto& mismatch,
                                                    const auto& empty, const auto& invalid) {
  if (a.size() != b.size())
    return materialize_error(mismatch);
  if (a.empty())
    return materialize_error(empty);
  double d = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    auto diff = subtract(a[i], b[i], invalid);
    if (!diff)
      return *diff.error_if();
    d = std::hypot(d, *diff.value_if());
  }
  if (!std::isfinite(d))
    return materialize_error(invalid);
  return d;
}
// Internal scaling preserves the normalized-inner-product formula and does not alter input
// profiles.
[[nodiscard]] inline core::Result<double> cosine(std::span<const double> a,
                                                 std::span<const double> b, const auto& mismatch,
                                                 const auto& empty, const auto& zero,
                                                 const auto& invalid) {
  if (a.size() != b.size())
    return materialize_error(mismatch);
  if (a.empty())
    return materialize_error(empty);
  double sa = 0, sb = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!std::isfinite(a[i]) || !std::isfinite(b[i]))
      return materialize_error(invalid);
    sa = std::max(sa, std::abs(a[i]));
    sb = std::max(sb, std::abs(b[i]));
  }
  if (sa == 0 || sb == 0)
    return materialize_error(zero);
  double na = 0, nb = 0, ab = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double x = a[i] / sa, y = b[i] / sb;
    // Scaling above gives |x|, |y| <= 1 and at least one unit term per
    // nonzero profile. The squared sums cannot overflow for a size_t span;
    // underflow of a negligible squared term cannot erase either norm.
    na += x * x;
    nb += y * y;
    ab += x * y;
  }
  return divide_nonzero(ab, std::sqrt(na) * std::sqrt(nb), zero, invalid);
}
} // namespace tllib::detail::numeric
