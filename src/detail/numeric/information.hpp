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
        // Nearby positive operands admit a stable relative difference; use log1p
        // to avoid cancellation of their logarithms. For distant operands retain
        // the log difference so the ratio cannot overflow or underflow.
        const double a = p[i], b = q[i];
        const double log_ratio =
            a >= b * 0.5 && b >= a * 0.5 ? std::log1p((a - b) / b) : std::log(a) - std::log(b);
        return multiply(a, log_ratio, invalid);
      },
      empty, invalid);
}
} // namespace tllib::detail::numeric
