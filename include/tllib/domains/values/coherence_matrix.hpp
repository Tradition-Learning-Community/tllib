#pragma once

#include <span>
#include <tllib/shared/contracts.hpp>

namespace tllib::domains::values {
// Validates the explicit float64 carrier only; never resolves endpoint identities
// or evaluates a coherence category.
struct CoherenceMatrixValidationResult {
  const bool accepted;
  const shared::DescriptorEnvelope descriptor;
  const std::string assumption_id;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w("TLC-FC-09-VALUES-018");
    w.add(accepted ? "1" : "0");
    w.add(descriptor.canonical());
    w.add(assumption_id);
    return std::move(w.data);
  }
};

[[nodiscard]] core::Result<CoherenceMatrixValidationResult>
validate_systemic_coherence_matrix_structure(std::size_t declared_order,
                                             std::span<const std::span<const double>> rows);
} // namespace tllib::domains::values
