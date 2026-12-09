#pragma once

#include <algorithm>
#include <array>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/shared/contracts.hpp>
#include <vector>

namespace tllib::domains::theorems {
using core::Result;
using shared::OpaqueValue;
using shared::ScientificReference;

// Source metadata is descriptive only: no constructor asserts theorem truth.
struct DeclarationMetadata {
  std::string feature_id, provisional_assumption;
  std::string proof_status, proof_reference, formalization;
  std::string scientific_status;
  std::string snapshot{generated::specs_commit};
};
namespace detail {
inline std::string feature(std::string_view n) {
  return "TLC-FC-06-THEOREMS-" + std::string(n);
}
inline core::Error error(std::string_view n, std::string code) {
  return {core::ErrorCode::invalid_argument,    code, feature(n),
          std::string(generated::specs_commit), {},   std::move(code)};
}
inline DeclarationMetadata metadata(std::string_view n, std::string status, std::string proof = {},
                                    std::string proof_status = {}) {
  return {feature(n),
          "TLC-EA-THEOREMS-" + std::string(n) + "-001",
          std::move(proof_status),
          std::move(proof),
          "not_formalized",
          std::move(status)};
}
inline bool source(const ScientificReference& r, std::size_t start, std::size_t end) {
  return !r.validate() && r.source_path == "maths/06-theorems/theorems.md" && r.line_range &&
         *r.line_range == shared::LineRange{start, end} &&
         (r.source_commit == generated::specs_commit ||
          r.source_commit == "68a4d4c728bab655631543b3e1788d4f0da31e8e");
}
inline bool source(const OpaqueValue& v, std::size_t start, std::size_t end) {
  return !v.validate() && source(v.source_reference, start, end);
}
inline bool valid(const OpaqueValue& v) {
  return !v.validate();
}
inline std::string object(std::string_view n) {
  return "TLC-SO-THEOREMS-" + std::string(n);
}
inline std::string relation(std::string_view n) {
  return "TLC-SR-THEOREMS-" + std::string(n);
}
inline std::string unresolved(std::string_view n) {
  return "TLC-UT-THEOREMS-" + std::string(n);
}
} // namespace detail

struct ConservationClaim {
  const OpaqueValue axiom;
  const OpaqueValue experience;
  const std::vector<std::string> clauses;
  const DeclarationMetadata metadata;
};
[[nodiscard]] inline Result<ConservationClaim>
assemble_experiential_conservation_claim(std::optional<OpaqueValue> axiom,
                                         const OpaqueValue& experience,
                                         const std::vector<std::string>& clauses) {
  if (!axiom || axiom->validate())
    return detail::error("001", "MISSING_AXIOM_REFERENCE");
  const std::set<std::string> required{"bounded-energy", "controlled-variation", "stationary-law"};
  if (!detail::valid(experience) || clauses.size() != required.size() ||
      std::set<std::string>(clauses.begin(), clauses.end()) != required)
    return detail::error("001", "INCOMPLETE_CONSERVATION_CLAUSES");
  return ConservationClaim{*axiom, experience, clauses,
                           detail::metadata("001", "unevaluated", "PROOF-THEOREMS-006", "partial")};
}

struct EquationRecord {
  std::string object_id, role;
  OpaqueValue expression;
};
struct EquationCatalogue {
  const std::vector<EquationRecord> records;
  const DeclarationMetadata metadata;
  [[nodiscard]] const EquationRecord* find_object(std::string_view id) const& noexcept {
    for (const auto& record : records)
      if (record.object_id == id)
        return &record;
    return nullptr;
  }
  const EquationRecord* find_object(std::string_view) const&& = delete;
  [[nodiscard]] const EquationRecord* find_role(std::string_view role) const& noexcept {
    for (const auto& record : records)
      if (record.role == role)
        return &record;
    return nullptr;
  }
  const EquationRecord* find_role(std::string_view) const&& = delete;
};
namespace detail {
struct EquationSpec {
  std::string_view id, role;
  std::size_t first, last;
};
inline Result<EquationCatalogue> equations(std::string_view n,
                                           const std::vector<EquationRecord>& records,
                                           const std::vector<EquationSpec>& specs, bool dynamics) {
  std::set<std::string> ids, roles;
  for (const auto& record : records)
    if (!ids.insert(record.object_id).second)
      return error(n, dynamics ? "DUPLICATE_SCIENTIFIC_OBJECT" : "DUPLICATE_EQUATION_ROLE");
  for (const auto& record : records) {
    if (record.role.empty())
      return error(n, dynamics ? "UNKNOWN_DYNAMICS_ROLE" : "MISSING_EQUATION_ROLE");
    if (!roles.insert(record.role).second)
      return error(n, dynamics ? "UNKNOWN_DYNAMICS_ROLE" : "DUPLICATE_EQUATION_ROLE");
  }
  for (const auto& record : records) {
    auto spec = std::find_if(specs.begin(), specs.end(),
                             [&](const auto& s) { return record.object_id == object(s.id); });
    if (spec == specs.end())
      return error(n, dynamics ? "MISSING_DYNAMICS_EQUATION" : "UNKNOWN_EQUATION_OBJECT");
    if (record.role != spec->role)
      return error(n, dynamics ? "UNKNOWN_DYNAMICS_ROLE" : "MISSING_EQUATION_ROLE");
    if (!source(record.expression, spec->first, spec->last))
      return error(n, dynamics ? "MISSING_DYNAMICS_EQUATION" : "MISSING_SOURCE_REFERENCE");
  }
  if (records.size() != specs.size())
    return error(n, dynamics ? "MISSING_DYNAMICS_EQUATION" : "MISSING_EQUATION_ROLE");
  return EquationCatalogue{records, metadata(n, "unevaluated")};
}
} // namespace detail
[[nodiscard]] inline Result<EquationCatalogue>
register_theorem_dynamics_equations(const std::vector<EquationRecord>& records) {
  return detail::equations("002", records,
                           {{"027", "trajectory", 109, 111},
                            {"028", "identity-wave", 118, 120},
                            {"030", "receptivity", 133, 135}},
                           true);
}
[[nodiscard]] inline Result<EquationCatalogue>
catalogue_explicit_theorem_equations(const std::vector<EquationRecord>& records) {
  return detail::equations("003", records,
                           {{"016", "stability-bound", 24, 26},
                            {"017", "emergence-probability", 35, 37},
                            {"026", "trajectory-convergence", 102, 104},
                            {"029", "wave-speed", 122, 124}},
                           false);
}

struct ErgodicityHypothesis {
  const OpaqueValue operator_symbol, condition;
  const DeclarationMetadata metadata;
};
[[nodiscard]] inline Result<ErgodicityHypothesis>
construct_transmission_ergodicity_hypothesis(const std::optional<OpaqueValue>& op,
                                             const std::optional<OpaqueValue>& condition) {
  if (!op)
    return detail::error("004", "MISSING_OPERATOR_SYMBOL");
  if (!condition)
    return detail::error("004", "MISSING_ERGODICITY_CONDITION");
  if (!detail::source(*op, 20, 20) || !detail::source(*condition, 20, 20) ||
      op->source_reference.source_commit != condition->source_reference.source_commit)
    return detail::error("004", "SOURCE_REFERENCE_MISMATCH");
  return ErgodicityHypothesis{*op, *condition, detail::metadata("004", "hypothesis_not_verified")};
}

struct SourcedClaim {
  std::string identity;
  OpaqueValue value;
};
struct CNSClaims {
  const SourcedClaim transformation;
  const std::map<std::string, SourcedClaim> removals;
  const DeclarationMetadata metadata;
};
[[nodiscard]] inline Result<CNSClaims>
register_cns_operator_claims(const std::optional<SourcedClaim>& transformation,
                             const std::map<std::string, SourcedClaim>& removals) {
  if (transformation && detail::source(transformation->value, 66, 67))
    return detail::error("005", "CLAIM_FAMILY_COLLISION");
  if (!transformation || transformation->identity.empty() ||
      !detail::source(transformation->value, 54, 55))
    return detail::error("005", "MISSING_TRANSFORMATION_CLAIM");
  if (removals.empty())
    return detail::error("005", "MISSING_REMOVAL_CLAIM_SOURCE");
  for (const auto& [dimension, claim] : removals) {
    if (claim.identity == transformation->identity || detail::source(claim.value, 54, 55))
      return detail::error("005", "CLAIM_FAMILY_COLLISION");
    if (dimension.empty() || claim.identity.empty() || !detail::source(claim.value, 66, 67))
      return detail::error("005", "MISSING_REMOVAL_CLAIM_SOURCE");
  }
  return CNSClaims{*transformation, removals,
                   detail::metadata("005", "blocked_local", "PROOF-THEOREMS-003", "partial")};
}

struct TheoremDeclaration {
  std::string object_id, result_id;
  OpaqueValue statement;
  std::optional<std::string> proof_status;
  std::optional<std::string> proof_reference;
  std::optional<std::size_t> explicit_quantifier_count;
};
struct TheoremIndex {
  const std::vector<TheoremDeclaration> declarations;
  const DeclarationMetadata metadata;
  [[nodiscard]] Result<TheoremDeclaration> lookup(std::string_view object_id) const {
    for (const auto& declaration : declarations)
      if (declaration.object_id == object_id)
        return declaration;
    return detail::error("006", "UNKNOWN_THEOREM_ID");
  }
};
[[nodiscard]] inline Result<TheoremIndex>
index_theorem_declarations(const std::vector<TheoremDeclaration>& declarations) {
  struct Entry {
    std::string_view id, result, proof;
    std::size_t first, last;
    bool quantified;
  };
  constexpr std::array<Entry, 6> specs{{{"002", "001", "001", 13, 16, false},
                                        {"003", "002", "002", 31, 38, true},
                                        {"004", "003", "003", 49, 52, true},
                                        {"008", "004", "004", 92, 95, false},
                                        {"009", "005", "", 114, 124, false},
                                        {"010", "006", "005", 129, 136, false}}};
  std::set<std::string> ids;
  for (const auto& declaration : declarations) {
    if (!ids.insert(declaration.object_id).second)
      return detail::error("006", "DUPLICATE_THEOREM_ID");
    const auto entry = std::find_if(specs.begin(), specs.end(), [&](const auto& e) {
      return declaration.object_id == detail::object(e.id);
    });
    if (entry == specs.end() || !detail::source(declaration.statement, entry->first, entry->last) ||
        declaration.result_id != "RESULT-THEOREMS-" + std::string(entry->result))
      return detail::error("006", "UNKNOWN_THEOREM_ID");
    const auto proof =
        entry->proof.empty()
            ? std::nullopt
            : std::optional<std::string>{"PROOF-THEOREMS-" + std::string(entry->proof)};
    if (!declaration.proof_status || *declaration.proof_status != (proof ? "partial" : "absent") ||
        declaration.proof_reference != proof ||
        declaration.explicit_quantifier_count !=
            (entry->quantified ? std::optional<std::size_t>{1} : std::nullopt))
      return detail::error("006", "MISSING_PROOF_STATUS");
  }
  if (ids.size() != specs.size())
    return detail::error("006", "UNKNOWN_THEOREM_ID");
  return TheoremIndex{declarations, detail::metadata("006", "unevaluated")};
}

struct ContextRelation {
  std::string id, target;
  OpaqueValue evidence;
};
struct StabilityContext {
  const OpaqueValue sequence, limit;
  const std::map<std::string, OpaqueValue> objects;
  const std::vector<ContextRelation> relations;
  const std::vector<std::string> unresolved;
  const DeclarationMetadata metadata;
  const std::string scientific_assertion{"none"};
  const std::string unresolved_status{"preserved_unresolved"};
};
[[nodiscard]] inline Result<StabilityContext> construct_community_stability_state(
    const std::optional<OpaqueValue>& sequence, const std::optional<OpaqueValue>& limit,
    const std::map<std::string, OpaqueValue>& objects,
    const std::vector<ContextRelation>& relations, const std::vector<std::string>& unresolved) {
  if (!sequence || !detail::valid(*sequence))
    return detail::error("007", "MISSING_COMMUNITY_SEQUENCE");
  if (!limit || !detail::valid(*limit))
    return detail::error("007", "MISSING_LIMIT_STATE");
  const std::set<std::string> covered{detail::object("001"), detail::object("012"),
                                      detail::object("013"), detail::object("015")};
  const std::set<std::string> edges{detail::relation("011"), detail::relation("012"),
                                    detail::relation("014")};
  const std::set<std::string> missing{detail::unresolved("002"), detail::unresolved("003"),
                                      detail::unresolved("004")};
  if (objects.size() != covered.size() || unresolved.size() != missing.size() ||
      std::set<std::string>(unresolved.begin(), unresolved.end()) != missing)
    return detail::error("007", "DANGLING_STABILITY_RELATION");
  for (const auto& [id, value] : objects)
    if (!covered.contains(id) || !detail::valid(value))
      return detail::error("007", "DANGLING_STABILITY_RELATION");
  std::set<std::string> seen;
  for (const auto& relation : relations)
    if (!edges.contains(relation.id) || !seen.insert(relation.id).second ||
        !objects.contains(relation.target) || !detail::valid(relation.evidence))
      return detail::error("007", "DANGLING_STABILITY_RELATION");
  if (seen != edges)
    return detail::error("007", "DANGLING_STABILITY_RELATION");
  return StabilityContext{
      *sequence,  *limit,
      objects,    relations,
      unresolved, detail::metadata("007", "unevaluated", "PROOF-THEOREMS-001", "partial")};
}

struct DimensionRole {
  std::size_t ordinal;
  std::string label;
  OpaqueValue role;
  std::string unresolved_mapping;
};
struct SufficiencyRoles {
  const std::vector<DimensionRole> roles;
  const DeclarationMetadata metadata;
};
[[nodiscard]] inline Result<SufficiencyRoles>
assemble_eight_dimension_sufficiency_roles(std::vector<DimensionRole> roles) {
  constexpr std::array<std::string_view, 8> labels{"Message",  "Principles",      "Values",
                                                   "Virtues",  "Capacities",      "Competencies",
                                                   "Practice", "Lived Experience"};
  const std::set<std::string> required{detail::unresolved("001"), detail::unresolved("005"),
                                       detail::unresolved("007"), detail::unresolved("008"),
                                       detail::unresolved("009"), detail::unresolved("010"),
                                       detail::unresolved("011"), detail::unresolved("012")};
  std::set<std::size_t> ordinals;
  std::set<std::string> mappings;
  for (const auto& role : roles)
    if (!ordinals.insert(role.ordinal).second)
      return detail::error("008", "DUPLICATE_SOURCE_ORDINAL");
  for (const auto& role : roles) {
    if (role.ordinal < 1 || role.ordinal > labels.size() ||
        role.label != labels[role.ordinal - 1] || !detail::valid(role.role))
      return detail::error("008", "MISSING_DIMENSION_ROLE");
    if (!required.contains(role.unresolved_mapping) ||
        !mappings.insert(role.unresolved_mapping).second)
      return detail::error("008", "DROPPED_CROSS_DOMAIN_UNRESOLVED");
  }
  if (roles.size() != labels.size())
    return detail::error("008", "MISSING_DIMENSION_ROLE");
  std::sort(roles.begin(), roles.end(),
            [](const auto& a, const auto& b) { return a.ordinal < b.ordinal; });
  return SufficiencyRoles{std::move(roles),
                          detail::metadata("008", "unevaluated", "PROOF-THEOREMS-003", "partial")};
}
struct PrinciplesRole {
  const DimensionRole role;
  const OpaqueValue rational_coherence_label;
  const DeclarationMetadata metadata;
};
[[nodiscard]] inline Result<PrinciplesRole>
construct_principles_role_descriptor(DimensionRole role, OpaqueValue rational_coherence_label) {
  if (role.label != "Principles")
    return detail::error("009", "WRONG_DIMENSION_LABEL");
  if (role.ordinal != 2)
    return detail::error("009", "WRONG_SOURCE_ORDINAL");
  if (role.unresolved_mapping != detail::unresolved("006"))
    return detail::error("009", "MISSING_PRINCIPLES_UNRESOLVED");
  if (!detail::source(role.role, 82, 82) || !detail::source(rational_coherence_label, 82, 82))
    return detail::error("009", "WRONG_SOURCE_ORDINAL");
  return PrinciplesRole{std::move(role), std::move(rational_coherence_label),
                        detail::metadata("009", "unevaluated", "PROOF-THEOREMS-003", "partial")};
}
} // namespace tllib::domains::theorems
