#pragma once
#include <tllib/runtime/execution_context.hpp>
#include <tllib/shared/contracts.hpp>

namespace tllib::shared {
// Explicit read-only documentary adapter. No global discovery, file IO or living
// object lookup is implied by a scientific source reference.
using DocumentaryResolver = std::function<Result<OpaqueValue>(const ScientificReference&)>;

[[nodiscard]] inline Result<OpaqueValue>
resolve_documentary_reference(const ScientificReference& reference,
                              const DocumentaryResolver& resolver,
                              const runtime::ExecutionContext& context = {}) {
  if (auto error = reference.validate())
    return *error;
  if (!resolver)
    return Error{
        core::ErrorCode::unavailable_capability, "Documentary resolver unavailable", {}, {}, {},
        "REFERENCE_RESOLVER_UNAVAILABLE"};
  if (auto error = context.check())
    return *error;
  try {
    auto resolved = resolver(reference);
    if (!resolved)
      return *resolved.error_if();
    if (auto error = context.check())
      return *error;
    const auto& target = *resolved.value_if();
    if (target.validate() || target.source_reference != reference)
      return Error{core::ErrorCode::invalid_domain, "Resolved source reference differs", {}, {}, {},
                   "REFERENCE_RESOLUTION_MISMATCH"};
    return resolved;
  } catch (...) {
    return Error{core::ErrorCode::internal_error, "Documentary resolver failed", {}, {}, {},
                 "REFERENCE_RESOLVER_FAILED"};
  }
}
} // namespace tllib::shared
