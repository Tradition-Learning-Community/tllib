#pragma once
#include "scalar.hpp"
#include "tllib/core/operation_contract.hpp"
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
                                                   const auto& incompatible) {
  auto allowed = std::invoke(std::forward<Check>(check));
  if (!allowed)
    return *allowed.error_if();
  if (!*allowed.value_if())
    return materialize_error(incompatible);
  return compose_validated<Output>(std::forward<Input>(input), std::forward<First>(first),
                                   std::forward<Second>(second));
}

// Explicitly typed unary pure composition. Parameterized or multi-port operations need
// their own binding; neither the kernel nor the declarations silently bind parameters.
template <class Output, class Intermediate, class Input, class First, class Second>
[[nodiscard]] core::Result<Output>
compose_qualified(Input&& input, const core::OperationContract& expected_first,
                  const core::OperationContract& actual_first,
                  const core::OperationContract& expected_second,
                  const core::OperationContract& actual_second,
                  const runtime::ExecutionContext& context, First&& first, Second&& second) {
  auto first_match = core::require_operation_signature(expected_first, actual_first);
  if (!first_match)
    return *first_match.error_if();
  auto second_match = core::require_operation_signature(expected_second, actual_second);
  if (!second_match)
    return *second_match.error_if();
  for (const auto* contract : {&expected_first, &expected_second}) {
    if (contract->effect != core::OperationEffect::pure || contract->inputs.size() != 1 ||
        contract->outputs.size() != 1 || !contract->parameters.empty())
      return core::invalid("Pure unary composition requires bound single-port operations");
  }
  auto link = core::require_same_representation(expected_first.outputs[0].representation,
                                                expected_second.inputs[0].representation);
  if (!link)
    return *link.error_if();
  if (auto error = context.check())
    return *error;
  auto intermediate =
      core::invoke_local_pure<Intermediate>(expected_first, actual_first, context,
                                            std::forward<First>(first), std::forward<Input>(input));
  if (!intermediate)
    return *intermediate.error_if();
  return core::invoke_local_pure<Output>(expected_second, actual_second, context,
                                         std::forward<Second>(second),
                                         std::move(intermediate).take_value());
}
} // namespace tllib::detail::numeric
