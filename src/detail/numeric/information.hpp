#pragma once
#include "reduction.hpp"
namespace tllib::detail::numeric {
// Restricted natural-log arithmetic; no zero convention or normalization inferred.
[[nodiscard]] inline core::Result<double>
kl_natural_positive(std::span<const double> p, std::span<const double> q,
                    const core::Error& mismatch, const core::Error& empty,
                    const core::Error& undefined_term, const core::Error& invalid) {
  if (p.size() != q.size())
    return mismatch;
  return sum_mapped_nonempty(
      p.size(),
      [&](std::size_t i) -> core::Result<double> {
        if (!std::isfinite(p[i]) || !std::isfinite(q[i]))
          return invalid;
        if (p[i] <= 0 || q[i] <= 0)
          return undefined_term;
        return multiply(p[i], std::log(p[i]) - std::log(q[i]), invalid);
      },
      empty, invalid);
}
} // namespace tllib::detail::numeric
