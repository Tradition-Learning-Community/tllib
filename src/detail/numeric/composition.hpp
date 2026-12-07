#pragma once
#include "tllib/core/result.hpp"
#include <functional>
#include <utility>
namespace tllib::detail::numeric {
// PC12 execution only: compatible domains, signatures and pure effects must be established before
// this call.
template <class Output, class Input, class First, class Second>
[[nodiscard]] core::Result<Output> compose_validated(Input&& input, First&& first,
                                                     Second&& second) {
  auto intermediate = std::invoke(std::forward<First>(first), std::forward<Input>(input));
  if (!intermediate)
    return *intermediate.error_if();
  return std::invoke(std::forward<Second>(second), std::move(intermediate).take_value());
}
// The compatibility check is supplied by the caller's actual representation
// contract (PC09/11). Refuse before either callable runs; no inferred purity.
template <class Output, class Input, class Check, class First, class Second>
[[nodiscard]] core::Result<Output> compose_checked(Input&& input, Check&& check, First&& first,
                                                   Second&& second,
                                                   const core::Error& incompatible) {
  auto allowed = std::invoke(std::forward<Check>(check));
  if (!allowed)
    return *allowed.error_if();
  if (!*allowed.value_if())
    return incompatible;
  return compose_validated<Output>(std::forward<Input>(input), std::forward<First>(first),
                                   std::forward<Second>(second));
}
} // namespace tllib::detail::numeric
