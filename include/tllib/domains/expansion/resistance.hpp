#pragma once
#include <optional>
#include <tllib/core/result.hpp>
namespace tllib::domains::expansion {
// EXPANSION-014 v1.0.1: already source-backed, compatible operands.
// This scalar operation does not infer a resistance component or reproduction threshold.
struct ResistanceInputs {
  std::optional<double> cultural, social, political, economic;
};
[[nodiscard]] core::Result<double> resistance_total(const ResistanceInputs& input);
} // namespace tllib::domains::expansion
