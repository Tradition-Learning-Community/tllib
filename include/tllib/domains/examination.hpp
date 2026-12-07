#pragma once

#include <compare>
#include <concepts>
#include <tllib/core/identity.hpp>

namespace tllib::examination {

// This is the requested action, not a scientific conclusion or permission to invoke.
enum class Mode { inspect, evaluate };

// Check only the execution-mode boundary. The consumer must still establish the
// applicable rule, scope, compatibility, prerequisites and actual invocability.
// Inspection never authorizes evaluation, even for an executable feature.
[[nodiscard]] inline core::Result<Mode> check_mode(core::ExecutionStatus status, Mode requested) {
  if (requested != Mode::inspect && requested != Mode::evaluate)
    return core::invalid("Unknown examination mode");
  switch (status) {
  case core::ExecutionStatus::structural_only:
  case core::ExecutionStatus::unsupported:
    if (requested == Mode::evaluate)
      return core::Error{core::ErrorCode::unavailable_capability,
                         "Execution not permitted by feature mode",
                         {},
                         {},
                         {},
                         "EXAMINATION_EXECUTION_FORBIDDEN"};
    return requested;
  case core::ExecutionStatus::executable:
  case core::ExecutionStatus::conditionally_executable:
    return requested;
  }
  return core::invalid("Unknown execution status");
}

// Compare already compatible scalar values in the same native representation.
// No conversion, tolerance, normalization, or scientific threshold is supplied.
// Preserve unordered floating-point values rather than treating them as equal.
template <class T>
  requires(std::integral<T> || std::floating_point<T>)
[[nodiscard]] constexpr std::partial_ordering compare_strict(T lhs, T rhs) noexcept {
  return lhs <=> rhs;
}

// A strict numerical predicate is false on equality, not on incomparability.
// This technical error is not a consumer-specific scientific error code.
template <class T>
  requires(std::integral<T> || std::floating_point<T>)
[[nodiscard]] core::Result<bool> strictly_greater(T lhs, T rhs) {
  const auto order = compare_strict(lhs, rhs);
  if (order == std::partial_ordering::unordered)
    return core::Error{core::ErrorCode::invalid_domain, "Unordered scalar comparison", {}, {}, {},
                       "EXAMINATION_UNORDERED_VALUES"};
  return order == std::partial_ordering::greater;
}

} // namespace tllib::examination
