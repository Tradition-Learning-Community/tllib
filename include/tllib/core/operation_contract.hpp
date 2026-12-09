#pragma once
#include <concepts>
#include <functional>
#include <set>
#include <string_view>
#include <tllib/core/representation.hpp>
#include <tllib/runtime/execution_context.hpp>
#include <type_traits>

namespace tllib::core {
// Declared effects, not scientific properties inferred from C++ types.
enum class OperationEffect { pure, reads, writes, external };
struct OperationPort {
  std::string role;
  RepresentationSignature representation;
  friend bool operator==(const OperationPort&, const OperationPort&) = default;
};
struct OperationContract {
  std::string identity;
  std::vector<OperationPort> inputs, parameters, outputs;
  OperationEffect effect;
  friend bool operator==(const OperationContract&, const OperationContract&) = default;
};
inline Result<SignatureMatch> require_operation_signature(const OperationContract& expected,
                                                          const OperationContract& actual) {
  if (expected.identity.empty() || expected.identity != actual.identity ||
      expected.effect != actual.effect)
    return Error{ErrorCode::invalid_argument, "Operation identity or effects mismatch", {}, {}};
  switch (expected.effect) {
  case OperationEffect::pure:
  case OperationEffect::reads:
  case OperationEffect::writes:
  case OperationEffect::external:
    break;
  default:
    return invalid("Invalid operation effect");
  }
  auto check = [](const std::vector<OperationPort>& expected_ports,
                  const std::vector<OperationPort>& actual_ports) -> Result<SignatureMatch> {
    if (expected_ports.size() != actual_ports.size())
      return invalid("Operation port count mismatch");
    std::set<std::string_view> roles;
    for (std::size_t i = 0; i < expected_ports.size(); ++i) {
      if (expected_ports[i].role.empty() || expected_ports[i].role != actual_ports[i].role ||
          !roles.insert(expected_ports[i].role).second)
        return invalid("Operation port role mismatch");
      auto match = require_same_representation(expected_ports[i].representation,
                                               actual_ports[i].representation);
      if (!match)
        return *match.error_if();
    }
    return SignatureMatch::exact;
  };
  auto i = check(expected.inputs, actual.inputs);
  if (!i)
    return *i.error_if();
  auto p = check(expected.parameters, actual.parameters);
  if (!p)
    return *p.error_if();
  return check(expected.outputs, actual.outputs);
}
// A descriptive OperationContract has no call operator. A local pure operation
// is explicitly supplied, with C++ signature verified by std::invoke. The
// caller must bind actual argument metadata/guards (e.g. require_array) and
// the implementation must validate its own result. No global dispatcher.
// This path is for operations declared pure; mutating/external effects belong
// to the native runtime and publication boundary, not this helper.
template <class R, class Callable, class... Args>
  requires std::same_as<std::invoke_result_t<Callable, Args...>, Result<R>>
Result<R> invoke_local_pure(const OperationContract& expected, const OperationContract& actual,
                            const runtime::ExecutionContext& context, Callable&& callable,
                            Args&&... args) {
  auto signature = require_operation_signature(expected, actual);
  if (!signature)
    return *signature.error_if();
  if (expected.effect != OperationEffect::pure)
    return Error{ErrorCode::unavailable_capability,
                 "Operation effects require a contextual invocation path",
                 {},
                 {}};
  if (auto e = context.check())
    return *e;
  auto result = std::invoke(std::forward<Callable>(callable), std::forward<Args>(args)...);
  if (!result)
    return *result.error_if();
  if (auto e = context.check())
    return *e;
  return result;
}
} // namespace tllib::core
