#pragma once
#include "scalar.hpp"
#include <functional>
#include <span>
#include <utility>
namespace tllib::detail::numeric {
// Ordered map/reduce without an intermediate array. Compatibility is established by callers.
template <class Fetch, class Combine>
[[nodiscard]] core::Result<double>
reduce_mapped_nonempty(std::size_t count, Fetch&& fetch, Combine&& combine,
                       const core::Error& empty, const core::Error& invalid) {
  if (count == 0)
    return empty;
  auto first = std::invoke(fetch, std::size_t{0});
  if (!first)
    return *first.error_if();
  double total = *first.value_if();
  if (!std::isfinite(total))
    return invalid;
  for (std::size_t i = 1; i < count; ++i) {
    auto term = std::invoke(fetch, i);
    if (!term)
      return *term.error_if();
    if (!std::isfinite(*term.value_if()))
      return invalid;
    auto next = std::invoke(combine, total, *term.value_if());
    if (!next)
      return *next.error_if();
    total = *next.value_if();
    if (!std::isfinite(total))
      return invalid;
  }
  return total;
}
template <class Fetch>
[[nodiscard]] core::Result<double> sum_mapped_nonempty(std::size_t count, Fetch&& fetch,
                                                       const core::Error& empty,
                                                       const core::Error& invalid) {
  return reduce_mapped_nonempty(
      count, std::forward<Fetch>(fetch), [&](double a, double b) { return add(a, b, invalid); },
      empty, invalid);
}
template <class Fetch>
[[nodiscard]] core::Result<double> minimum_mapped_nonempty(std::size_t count, Fetch&& fetch,
                                                           const core::Error& empty,
                                                           const core::Error& invalid) {
  return reduce_mapped_nonempty(
      count, std::forward<Fetch>(fetch),
      [](double a, double b) -> core::Result<double> { return b < a ? b : a; }, empty, invalid);
}
[[nodiscard]] inline core::Result<double> divide_by_count(double total, std::size_t count,
                                                          const core::Error& empty,
                                                          const core::Error& invalid) {
  if (count > 9007199254740992ULL)
    return invalid;
  return divide_nonzero(total, static_cast<double>(count), empty, invalid);
}
[[nodiscard]] inline core::Result<double>
sum_nonempty(std::span<const double> values, const core::Error& empty, const core::Error& invalid) {
  return sum_mapped_nonempty(
      values.size(), [&](std::size_t i) -> core::Result<double> { return values[i]; }, empty,
      invalid);
}
[[nodiscard]] inline core::Result<double> weighted_sum_nonempty(std::span<const double> values,
                                                                std::span<const double> weights,
                                                                const core::Error& mismatch,
                                                                const core::Error& empty,
                                                                const core::Error& invalid) {
  if (values.size() != weights.size())
    return mismatch;
  return sum_mapped_nonempty(
      values.size(), [&](std::size_t i) { return multiply(values[i], weights[i], invalid); }, empty,
      invalid);
}
[[nodiscard]] inline core::Result<double> minimum_nonempty(std::span<const double> values,
                                                           const core::Error& empty,
                                                           const core::Error& invalid) {
  return minimum_mapped_nonempty(
      values.size(), [&](std::size_t i) -> core::Result<double> { return values[i]; }, empty,
      invalid);
}
[[nodiscard]] inline core::Result<double> mean_nonempty(std::span<const double> values,
                                                        const core::Error& empty,
                                                        const core::Error& invalid) {
  auto total = sum_nonempty(values, empty, invalid);
  if (!total)
    return *total.error_if();
  return divide_by_count(*total.value_if(), values.size(), empty, invalid);
}
} // namespace tllib::detail::numeric
