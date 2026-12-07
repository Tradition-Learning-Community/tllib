#pragma once
#include <functional>
#include <utility>
#include "tllib/core/result.hpp"
namespace tllib::detail::numeric {
// PC12 execution only: compatible domains, signatures and pure effects must be established before this call.
template<class Output,class Input,class First,class Second>
[[nodiscard]] core::Result<Output> compose_validated(Input&& input,First&& first,Second&& second) {
  auto intermediate=std::invoke(std::forward<First>(first),std::forward<Input>(input));
  if(!intermediate)return *intermediate.error_if();
  return std::invoke(std::forward<Second>(second),std::move(intermediate).take_value());
}
} // namespace tllib::detail::numeric
