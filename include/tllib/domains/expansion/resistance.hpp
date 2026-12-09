#pragma once
#include <array>
#include <optional>
#include <tllib/core/representation.hpp>
#include <tllib/core/result.hpp>
namespace tllib::domains::expansion {
// EXPANSION-014 v1.0.1: already source-backed, compatible operands.
// This scalar operation does not infer a resistance component or reproduction threshold.
struct ResistanceInputs {
  std::optional<double> cultural, social, political, economic;
};
[[nodiscard]] core::Result<double> resistance_total(const ResistanceInputs& input);
// The four signatures must be supplied in the same source order as the operands.
// This overload validates compatibility; it cannot resolve scientific semantics.
[[nodiscard]] core::Result<double>
resistance_total_checked(const ResistanceInputs& input,
                         const std::array<core::RepresentationSignature, 4>& signatures);
} // namespace tllib::domains::expansion
