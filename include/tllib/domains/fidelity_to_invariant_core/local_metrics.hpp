#pragma once

#include <optional>
#include <span>
#include <tllib/core/result.hpp>

namespace tllib::domains::fidelity_to_invariant_core {
// Already validated candidates and provider-final norms. No artifact selection,
// projection or norm construction takes place here.
struct ArtifactDistance {
  bool projection_available;
  std::optional<double> norm;
};
[[nodiscard]] core::Result<double> artifact_reference(std::span<const ArtifactDistance> candidates);
[[nodiscard]] core::Result<bool> artifact_count_guard(std::size_t count);
// Distances to already selected elders; missing distances stay unavailable.
[[nodiscard]] core::Result<double> elder_average(std::span<const std::optional<double>> distances);
[[nodiscard]] core::Result<bool> elder_count_guard(std::size_t count);
} // namespace tllib::domains::fidelity_to_invariant_core
