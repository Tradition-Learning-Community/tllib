#pragma once
#include <span>
#include <tllib/shared/decoding.hpp>

namespace tllib::domains::cohort {
// COHORT-001 is a supplied profile, not a Cohort or a qualified Disciple.
inline constexpr std::string_view trait_profile_id = "TLC-FC-16-COHORT-001";
inline constexpr std::array<std::string_view, 12> trait_order{
    "analytical",  "intuitive", "creative",      "receptive", "resilient", "empathic",
    "disciplined", "explorer",  "collaborative", "intrinsic", "extrinsic", "transcendent"};
inline constexpr std::array<std::string_view, 2> trait_reservations{"TLC-UR-COHORT-001",
                                                                    "TLC-UR-COHORT-006"};
inline constexpr std::array<std::string_view, 8> trait_trace_paths{
    "maths/16-cohort/cohort.md",
    "registry/math-contracts/TLC-FC-16-COHORT-001/contract.yaml",
    "registry/ir/TLC-FC-16-COHORT-001/ir.yaml",
    "registry/optimized-ir/cohort/TLC-FC-16-COHORT-001/ir.yaml",
    "registry/algorithms/cohort/TLC-FC-16-COHORT-001/algorithm.yaml",
    "registry/test-plans/TLC-FC-16-COHORT-001/test-plan.yaml",
    "registry/oracles/cohort/TLC-FC-16-COHORT-001/oracle.yaml",
    "registry/domain-finalization/cohort/feature-status.yaml"};
inline core::Error profile_error(std::string code, std::string message) {
  return {core::ErrorCode::invalid_argument,
          std::move(message),
          std::string(trait_profile_id),
          {},
          {{"public_result", "no_partial_result"},
           {"failure_atomicity", "no_observable_partial_result"}},
          std::move(code)};
}
// Shared cardinality/identity guard: the numeric consumer may use supplied
// typed coordinates without constructing a scientific entity or decoding opaque values.
inline core::Result<std::size_t> validate_profile_coordinates(std::string_view feature_id,
                                                              std::size_t count) {
  if (feature_id != trait_profile_id)
    return profile_error("FeatureIdentityMismatch", "Unexpected trait profile feature identity");
  if (count != trait_order.size())
    return profile_error("InvalidTraitCoordinateCount",
                         "Exactly twelve ordered coordinates required");
  return count;
}
struct TraitProfileEvidence {
  std::string feature_id;
  std::vector<shared::OpaqueValue> coordinates;
  shared::OpaqueValue coordinate_domain_descriptor;
  shared::Traceability provenance;
  std::vector<shared::UnresolvedItem> reservations;
  bool canonicalization_requested{false};
};
class TraitProfile final {
public:
  [[nodiscard]] static core::Result<TraitProfile> create(TraitProfileEvidence evidence) {
    auto count = validate_profile_coordinates(evidence.feature_id, evidence.coordinates.size());
    if (!count)
      return *count.error_if();
    if (evidence.canonicalization_requested)
      return profile_error("CoordinateDomainCanonicalizationProhibited",
                           "Source ambiguity must be preserved");
    if (evidence.coordinate_domain_descriptor.validate() || evidence.provenance.validate() ||
        evidence.coordinate_domain_descriptor.payload.empty())
      return core::invalid("Incomplete trait profile evidence");
    for (const auto& c : evidence.coordinates)
      if (c.validate())
        return core::invalid("Invalid opaque trait coordinate");
    for (std::size_t i = 0; i < trait_trace_paths.size(); ++i) {
      const auto& refs = evidence.provenance.categories[i];
      if (std::none_of(refs.begin(), refs.end(),
                       [i](const auto& r) { return r.source_path == trait_trace_paths[i]; }))
        return core::invalid("Missing trait profile traceability reference");
    }
    if (evidence.reservations.size() != trait_reservations.size())
      return core::invalid("Incomplete trait profile reservations");
    std::set<std::string_view> seen;
    for (const auto& u : evidence.reservations) {
      if (u.validate() || u.status != shared::UnresolvedStatus::preserved_unresolved ||
          std::find(trait_reservations.begin(), trait_reservations.end(), u.unresolved_id) ==
              trait_reservations.end() ||
          !seen.insert(u.unresolved_id).second)
        return core::invalid("Invalid trait profile reservation");
    }
    return TraitProfile(std::move(evidence));
  }
  [[nodiscard]] std::span<const shared::OpaqueValue> coordinates() const& noexcept {
    return evidence_.coordinates;
  }
  std::span<const shared::OpaqueValue> coordinates() const&& = delete;
  [[nodiscard]] const TraitProfileEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const TraitProfileEvidence& evidence() const&& = delete;
  // Source declaration, not a derived geometry or a normalized coordinate domain.
  [[nodiscard]] static constexpr std::string_view source_basis_declaration() noexcept {
    return "<tau_i,tau_j>=delta_ij";
  }
  [[nodiscard]] static constexpr std::string_view source_space_declaration() noexcept {
    return "T_cog tensor T_aff tensor T_beh tensor T_mot ~ R^12";
  }
  [[nodiscard]] core::Result<shared::DescriptorEnvelope> descriptor() const {
    auto id = core::FeatureId::parse(trait_profile_id);
    shared::ReferenceCollection sources;
    sources.kind = shared::CollectionKind::sequence;
    sources.minimum = 3;
    sources.maximum = 3;
    sources.membership = "exact";
    sources.ordering = "preserved";
    sources.duplicates = "forbidden";
    sources.members = {std::string("TLC-SO-COHORT-002"), std::string("TLC-SO-COHORT-007"),
                       std::string("TLC-SO-COHORT-008")};
    return shared::validate(shared::DescriptorEnvelope{std::move(id).take_value(),
                                                       "immutable_trait_profile_descriptor",
                                                       {{"source_objects", std::move(sources)}},
                                                       evidence_.reservations,
                                                       {},
                                                       evidence_.provenance,
                                                       core::PackageStatus::finalized,
                                                       core::ScientificStatus::partially_defined,
                                                       core::ExecutionStatus::structural_only});
  }
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(trait_profile_id);
    w.add(evidence_.feature_id);
    w.sequence(evidence_.coordinates);
    w.add(evidence_.coordinate_domain_descriptor.canonical());
    w.add(evidence_.provenance.canonical());
    w.sequence(evidence_.reservations);
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<TraitProfile> from_wire(std::string_view bytes) {
    auto fields = shared::wire::decode(bytes, trait_profile_id);
    if (!fields)
      return *fields.error_if();
    const auto& f = *fields.value_if();
    std::size_t n = 0, pos = 5;
    if (f.size() < 5 || !shared::wire::parse_count(f[4], n))
      return core::invalid("Invalid trait profile transport");
    auto valid = validate_profile_coordinates(f[3], n);
    if (!valid)
      return *valid.error_if();
    if (f.size() < pos + n + 3)
      return core::invalid("Truncated trait profile transport");
    TraitProfileEvidence evidence{f[3], {}, {}, {}, {}, false};
    for (std::size_t i = 0; i < n; ++i) {
      auto c = shared::wire::read_opaque(f[pos++]);
      if (!c)
        return *c.error_if();
      evidence.coordinates.push_back(std::move(c).take_value());
    }
    auto domain = shared::wire::read_opaque(f[pos++]);
    auto trace = shared::wire::read_traceability(f[pos++]);
    if (!domain || !trace)
      return core::invalid("Invalid trait domain or provenance");
    evidence.coordinate_domain_descriptor = std::move(domain).take_value();
    evidence.provenance = std::move(trace).take_value();
    if (!shared::wire::parse_count(f[pos++], n) || n != f.size() - pos)
      return core::invalid("Invalid trait reservations");
    for (std::size_t i = 0; i < n; ++i) {
      auto u = shared::wire::read_unresolved(f[pos++]);
      if (!u)
        return *u.error_if();
      evidence.reservations.push_back(std::move(u).take_value());
    }
    auto result = create(std::move(evidence));
    if (!result)
      return *result.error_if();
    if (result.value_if()->canonical() != bytes)
      return core::invalid("Noncanonical trait profile transport");
    return result;
  }

private:
  explicit TraitProfile(TraitProfileEvidence evidence) : evidence_(std::move(evidence)) {}
  TraitProfileEvidence evidence_;
};
} // namespace tllib::domains::cohort
