#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::domains::virtues {
inline constexpr std::string_view feature_id = "TLC-FC-10-VIRTUES-005",
                                  science_path = "maths/10-virtues/virtues.md";
struct DevelopmentalEvidence {
  std::string feature_id;
  shared::OpaqueValue artifact;
  std::vector<shared::ScientificReference> provenance;
  std::vector<shared::UnresolvedItem> unresolved;
  std::vector<shared::OpaqueValue> reservations, assumptions;
};
class DevelopmentalDynamicsRhs final {
public:
  [[nodiscard]] static core::Result<DevelopmentalDynamicsRhs>
  package_developmental_dynamics_rhs(DevelopmentalEvidence e, bool scientific_completion = false) {
    auto err = [](std::string c, std::string m,
                  core::ErrorCode k = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(feature_id, "VIRTUES_" + std::move(c), std::move(m), k);
    };
    if (e.feature_id != feature_id)
      return err("INVALID_FEATURE_ID", "Wrong feature identity");
    if (scientific_completion)
      return err("UNSUPPORTED_SCIENTIFIC_COMPLETION_REQUEST",
                 "Numerical integration and completion unavailable",
                 core::ErrorCode::unavailable_capability);
    bool has_developmental = false, has_vice_virtue = false;
    for (const auto& r : e.provenance) {
      if (r.validate() || r.source_path != science_path || !r.object_id || !r.line_range)
        return err("MISSING_PROVENANCE", "Incomplete source provenance");
      if (*r.object_id == "TLC-SO-VIRTUES-196")
        has_developmental = true;
      else if (*r.object_id == "TLC-SO-VIRTUES-199")
        has_vice_virtue = true;
      else
        return err("MISSING_PROVENANCE", "Unknown developmental source object");
    }
    // Both source objects must occur. The caller sequence and repeated references
    // are significant provenance, and must not be sorted or deduplicated.
    if (!has_developmental || !has_vice_virtue || e.artifact.validate() ||
        !shared::detail::opaque_valid(e.reservations) ||
        !shared::detail::opaque_valid(e.assumptions))
      return err("MISSING_PROVENANCE", "Expected both source objects and opaque artifact");
    for (const auto& u : e.unresolved)
      if (u.validate())
        return err("MISSING_PROVENANCE", "Invalid unresolved reference");
    return DevelopmentalDynamicsRhs(std::move(e));
  }
  [[nodiscard]] static constexpr bool accepted() noexcept {
    return true;
  }
  [[nodiscard]] static constexpr std::string_view entrypoint() noexcept {
    return "package_developmental_dynamics_rhs";
  }
  [[nodiscard]] const DevelopmentalEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const DevelopmentalEvidence& evidence() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(feature_id);
    w.add(entrypoint());
    w.add(evidence_.artifact.canonical());
    w.sequence(evidence_.provenance);
    w.sequence(evidence_.unresolved);
    w.sequence(evidence_.reservations);
    w.sequence(evidence_.assumptions);
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<DevelopmentalDynamicsRhs> from_wire(std::string_view bytes) {
    auto d = shared::wire::decode(bytes, feature_id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    DevelopmentalEvidence e;
    e.feature_id = feature_id;
    std::string op, value;
    if (!r.string(op) || !r.string(value))
      return core::invalid("Malformed symbolic RHS");
    auto v = shared::wire::read_opaque(value);
    if (!v)
      return *v.error_if();
    e.artifact = std::move(v).take_value();
    if (!r.sequence(e.provenance, shared::wire::read_reference) ||
        !r.sequence(e.unresolved, shared::wire::read_unresolved) ||
        !r.sequence(e.reservations, shared::wire::read_opaque) ||
        !r.sequence(e.assumptions, shared::wire::read_opaque) || !r.done())
      return core::invalid("Malformed symbolic RHS evidence");
    return shared::detail::verify_roundtrip(package_developmental_dynamics_rhs(std::move(e)),
                                            bytes);
  }

private:
  explicit DevelopmentalDynamicsRhs(DevelopmentalEvidence e) : evidence_(std::move(e)) {}
  DevelopmentalEvidence evidence_;
};
} // namespace tllib::domains::virtues
