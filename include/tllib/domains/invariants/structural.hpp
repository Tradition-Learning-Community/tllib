#pragma once

#include <algorithm>
#include <array>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/shared/contracts.hpp>
#include <vector>

namespace tllib::domains::invariants {

struct Evidence {
  std::string object_id, object_type;
  shared::OpaqueValue statement, truth_conditions;
  std::vector<std::string> unresolved_ids;
};
struct RelationEvidence {
  std::string relation_id, source_id, target_id, relation_type;
  shared::ScientificReference reference;
};
struct RootEvidence {
  shared::OpaqueValue statement, truth_conditions;
  std::string catalogue_status;
};
struct DocumentaryInput {
  std::vector<Evidence> records;
  std::vector<RelationEvidence> relations;
  std::optional<shared::ScientificReference> root;
  std::string catalogue_status, assumption_id;
  bool request_scientific_evaluation{false}, request_promotion{false};
  std::optional<RootEvidence> root_evidence{};
};
struct DocumentaryResult {
  const std::string feature_id, result_type, snapshot;
  const DocumentaryInput preserved;
  const std::vector<std::string> reservations;
  const std::vector<std::string> ir_reservations;
  const std::optional<std::string> scope;
  [[nodiscard]] const Evidence* find_object(std::string_view id) const& noexcept {
    for (const auto& record : preserved.records)
      if (record.object_id == id)
        return &record;
    return nullptr;
  }
  const Evidence* find_object(std::string_view) const&& = delete;
};
namespace detail {
inline constexpr std::string_view source_path = "maths/04-invariants/invariants.md";
inline constexpr std::string_view source_commit = "68a4d4c728bab655631543b3e1788d4f0da31e8e";
struct Object {
  std::string_view type;
  unsigned first, last;
};
// Registry objects 001 through 069, exact source range/type in the adopted snapshot.
inline constexpr std::array<Object, 69> objects{
    {{"Concept", 1, 5},        {"Invariant", 7, 9},      {"Invariant", 11, 22},
     {"Invariant", 24, 36},    {"Invariant", 38, 49},    {"Invariant", 51, 53},
     {"Invariant", 59, 61},    {"Invariant", 63, 74},    {"Invariant", 76, 87},
     {"Axiom", 89, 100},       {"Invariant", 102, 106},  {"Invariant", 110, 112},
     {"Lemma", 114, 126},      {"Invariant", 128, 136},  {"Invariant", 138, 146},
     {"Invariant", 148, 153},  {"Definition", 13, 13},   {"Invariant", 14, 14},
     {"Invariant", 15, 17},    {"Invariant", 19, 21},    {"State", 22, 22},
     {"Definition", 26, 26},   {"Invariant", 27, 27},    {"Invariant", 28, 30},
     {"Invariant", 32, 34},    {"State", 36, 36},        {"Definition", 40, 40},
     {"Invariant", 41, 41},    {"Invariant", 42, 44},    {"Invariant", 46, 48},
     {"Invariant", 49, 49},    {"Axiom", 55, 55},        {"Axiom", 56, 56},
     {"Invariant", 57, 57},    {"Definition", 65, 65},   {"Invariant", 66, 66},
     {"Invariant", 67, 69},    {"Invariant", 71, 73},    {"State", 74, 74},
     {"Definition", 78, 78},   {"Concept", 79, 79},      {"Invariant", 80, 82},
     {"Invariant", 84, 86},    {"Invariant", 87, 87},    {"Definition", 91, 91},
     {"Axiom", 92, 92},        {"Invariant", 93, 95},    {"Invariant", 97, 99},
     {"Invariant", 100, 100},  {"Concept", 104, 104},    {"Concept", 105, 105},
     {"Concept", 106, 106},    {"Definition", 116, 116}, {"Concept", 117, 117},
     {"Invariant", 118, 120},  {"Invariant", 122, 124},  {"Lemma", 126, 126},
     {"Definition", 130, 130}, {"Concept", 131, 131},    {"Invariant", 132, 134},
     {"Concept", 136, 136},    {"Definition", 140, 140}, {"Concept", 141, 141},
     {"Invariant", 142, 144},  {"Concept", 146, 146},    {"Concept", 150, 150},
     {"Concept", 151, 151},    {"Relation", 152, 152},   {"Concept", 153, 153}}};
inline std::string pad(unsigned n) {
  return (n < 10 ? "00" : n < 100 ? "0" : "") + std::to_string(n);
}
inline std::string object_id(unsigned n) {
  return "TLC-SO-INVARIANTS-" + pad(n);
}
inline std::string relation_id(unsigned n) {
  return "TLC-SR-INVARIANTS-" + pad(n);
}
inline std::string unresolved_id(unsigned n) {
  return "TLC-UT-INVARIANTS-" + pad(n);
}
inline unsigned number(std::string_view id, std::string_view prefix, unsigned max) {
  if (!id.starts_with(prefix) || id.size() != prefix.size() + 3)
    return 0;
  unsigned n = 0;
  for (char c : id.substr(prefix.size())) {
    if (c < '0' || c > '9')
      return 0;
    n = n * 10 + static_cast<unsigned>(c - '0');
  }
  return n <= max ? n : 0;
}
inline bool ref(const shared::ScientificReference& ref, unsigned n) {
  if (n < 1 || n > objects.size() || ref.validate())
    return false;
  const auto& row = objects[n - 1];
  return ref.source_path == source_path &&
         (ref.source_commit == source_commit || ref.source_commit == generated::specs_commit) &&
         ref.line_range == shared::LineRange{row.first, row.last} &&
         (!ref.object_id || ref.object_id == object_id(n));
}
// The source scope is the section containing the exact source line range.
inline bool scope_matches(const shared::ScientificReference& ref, unsigned n) {
  const auto first = objects[n - 1].first;
  const std::string_view section = first < 59    ? "Invariants du Maître"
                                   : first < 110 ? "Invariants du Disciple"
                                                 : "Invariants de la Communauté";
  return ref.section && *ref.section == section;
}
inline std::set<unsigned> numbers(std::string_view input) {
  std::istringstream stream{std::string(input)};
  std::set<unsigned> result;
  for (unsigned n; stream >> n;)
    result.insert(n);
  return result;
}
inline std::vector<std::string> mapping(unsigned object) {
  constexpr std::array<unsigned, 12> affected{41, 50, 51, 52, 54, 59, 61, 63, 65, 66, 67, 69};
  for (std::size_t i = 0; i < affected.size(); ++i)
    if (affected[i] == object)
      return {unresolved_id(static_cast<unsigned>(i) + 1)};
  return {};
}
struct Spec {
  unsigned feature;
  std::string_view population, status, result_type, unknown, duplicate, wrong_relation, promotion;
  bool root_required;
};
inline constexpr std::array<Spec, 8> specs{
    {{1, "10 32 33 46", "retained_with_reservations", "ConstraintSet", "UnknownAxiomId",
      "DuplicateAxiomId", "InvalidCoveredIdentifier", "ScientificEvaluationProhibited", false},
     {2, "17 22 27 35 40 45 53 58 62", "rejected_as_feature", "DefinitionEvidenceIndex",
      "InvalidCoveredIdentifier", "DuplicateDefinitionId", "InvalidCoveredIdentifier",
      "FeatureStatusPromotion", false},
     {3,
      "2 3 4 5 6 8 9 11 12 14 15 16 18 19 20 23 24 25 28 29 30 34 36 37 38 42 43 47 48 55 56 60 64",
      "deferred_for_scientific_decision", "InvariantDeclarationCatalog", "UnknownDeclarationId",
      "DuplicateIdentifier", "DanglingEvidenceRelation", "ScientificEvaluationProhibited", true},
     {4, "7", "deferred_for_scientific_decision", "ScopedInvariantDeclaration", "WrongScopeObject",
      "DuplicateIdentifier", "WrongScopeObject", "StatusPromotionProhibited", true},
     {5, "31 44 49", "deferred_for_scientific_decision", "AnnotatedInvariantEvidence",
      "UnknownAnnotationId", "DuplicateIdentifier", "AnnotationTargetMismatch",
      "StatusPromotionProhibited", true},
     {7, "68", "retained_with_reservations", "DisintegrationRelationRecord", "EndpointMismatch",
      "DuplicateIdentifier", "UnknownRelationId", "ScientificEvaluationProhibited", false},
     {8, "1 41 50 51 52 54 59 61 63 66 67 69", "deferred_for_targeted_extraction",
      "InvariantStateVocabulary", "UnknownStateTermId", "DuplicateIdentifier",
      "InvalidCoveredIdentifier", "ScientificEvaluationProhibited", false},
     {10, "21 26 39", "rejected_as_feature", "RejectedStateAnnotationIndex",
      "InvalidCoveredIdentifier", "DuplicateStateFragmentId", "InvalidCoveredIdentifier",
      "OperationalStatePromotion", false}}};
// Preserve the feature-specific optimized IR reservations separately from the contract.
inline std::vector<std::string> ir_reservations(unsigned feature) {
  switch (feature) {
  case 1:
    return {"axiom bodies may remain opaque source statements",
            "no concrete runtime type or truth evaluator is supplied",
            "source catalogue status is preserved without scientific promotion"};
  case 2:
    return {"definition text remains opaque and is never interpreted as a predicate",
            "concrete types and scientific truth conditions remain unspecified",
            "source catalogue status rejected_as_feature is preserved as metadata while "
            "the baseline-active feature is not rejected by finalization"};
  case 3:
    return {"equation bodies and scientific truth conditions remain opaque",
            "no truth evaluator or formula execution is supplied",
            "concrete types, dimensions, units, ordering, cardinality, time, and "
            "precision remain unspecified"};
  case 4:
    return {"exact scope members and validation rule remain unspecified",
            "scientific semantics remain deferred",
            "no concrete runtime type or truth evaluator is supplied"};
  case 5:
    return {"interpretation contents remain opaque and non-normative",
            "no truth evaluator or status-changing rule is supplied",
            "concrete types and scientific conditions remain unspecified"};
  case 7:
    return {"causality, symmetry, transitivity, and temporal meaning are not inferred",
            "scientific truth conditions and concrete runtime types remain unspecified"};
  case 8:
    return {"no transition graph, chronology, state detector, or scientific state "
            "equivalence is inferred",
            "all eleven unresolved scientific term meanings remain unresolved",
            "concrete types, dimensions, units, ordering, cardinality, time, and "
            "precision remain unspecified"};
  case 10:
    return {"fragments do not define states, transitions, ordering, or state equality",
            "source catalogue status rejected_as_feature is preserved as metadata while "
            "the baseline-active feature is not rejected by finalization",
            "concrete runtime types and scientific truth conditions remain unspecified"};
  default:
    return {};
  }
}
inline core::Error failure(const Spec& s, std::string_view code) {
  return {core::ErrorCode::invalid_argument,
          std::string(code),
          "TLC-FC-04-INVARIANTS-" + pad(s.feature),
          std::string(generated::specs_commit),
          {},
          std::string(code)};
}
inline core::Result<DocumentaryResult> construct(const Spec& s, const DocumentaryInput& input) {
  if (input.catalogue_status != s.status || input.request_promotion)
    return failure(s, s.promotion);
  if (input.request_scientific_evaluation)
    return failure(s, s.feature == 4 ? "ScientificEvaluationProhibited" : s.promotion);
  if (input.assumption_id != "TLC-EA-INVARIANTS-" + pad(s.feature) + "-001")
    return failure(s, "MissingSourceReference");
  if (s.root_required && (!input.root || !ref(*input.root, 1)))
    return failure(s, s.feature == 4 ? "MissingRootReference" : "MissingSourceReference");
  if (s.feature == 5 && (!input.root_evidence || input.root_evidence->catalogue_status.empty() ||
                         input.root_evidence->statement.validate() ||
                         input.root_evidence->truth_conditions.validate() ||
                         input.root_evidence->statement.source_reference != *input.root ||
                         input.root_evidence->truth_conditions.source_reference != *input.root))
    return failure(s, "MissingSourceReference");
  const auto expected = numbers(s.population);
  std::set<unsigned> actual;
  for (const auto& record : input.records) {
    auto n = number(record.object_id, "TLC-SO-INVARIANTS-", 69);
    if (!expected.contains(n))
      return failure(s, s.unknown);
    if (!actual.insert(n).second)
      return failure(s, s.duplicate);
    if (record.object_type != objects[n - 1].type || record.statement.validate() ||
        record.truth_conditions.validate() || !ref(record.statement.source_reference, n) ||
        !ref(record.truth_conditions.source_reference, n))
      return failure(s, "MissingSourceReference");
    if (s.feature == 3 && (!scope_matches(record.statement.source_reference, n) ||
                           !scope_matches(record.truth_conditions.source_reference, n)))
      return failure(s, "MissingSourceReference");
    if (record.unresolved_ids != (s.feature == 8 ? mapping(n) : std::vector<std::string>{}))
      return failure(s, "UnresolvedMappingLoss");
  }
  if (s.feature == 3) {
    for (const auto& relation : input.relations) {
      const auto n = number(relation.relation_id, "TLC-SR-INVARIANTS-", 68);
      if (n && expected.contains(n + 1) && !actual.contains(n + 1))
        return failure(s, "DanglingEvidenceRelation");
    }
  }
  if (actual != expected)
    return failure(s, s.unknown);
  if (s.feature == 5 &&
      (input.records[0].object_id != object_id(31) || input.records[1].object_id != object_id(44) ||
       input.records[2].object_id != object_id(49)))
    return failure(s, "PreservationViolation");
  std::set<unsigned> expected_relations;
  if (s.feature == 8) {
    for (unsigned i = 1; i <= 68; ++i)
      expected_relations.insert(i);
  } else
    for (unsigned n : expected)
      if (n > 1)
        expected_relations.insert(n - 1);
  std::set<unsigned> actual_relations;
  for (const auto& relation : input.relations) {
    auto n = number(relation.relation_id, "TLC-SR-INVARIANTS-", 68);
    if (!expected_relations.contains(n) || !actual_relations.insert(n).second)
      return failure(s, s.wrong_relation);
    if (relation.source_id != object_id(n + 1) || relation.target_id != object_id(1) ||
        relation.relation_type != "refers_to")
      return failure(s, s.feature == 7   ? "EndpointMismatch"
                        : s.feature == 3 ? "DanglingEvidenceRelation"
                                         : s.wrong_relation);
    if (!ref(relation.reference, n + 1) ||
        (s.feature == 3 && !scope_matches(relation.reference, n + 1)))
      return failure(s, "MissingSourceReference");
  }
  if (actual_relations != expected_relations)
    return failure(s, s.wrong_relation);
  return DocumentaryResult{"TLC-FC-04-INVARIANTS-" + pad(s.feature),
                           std::string(s.result_type),
                           std::string(generated::specs_commit),
                           input,
                           {"scientific semantics remain exactly at preparation status",
                            "no truth evaluator or formula is supplied",
                            "types, dimensions, units, ordering, cardinality, time, and numeric "
                            "precision remain unspecified"},
                           ir_reservations(s.feature),
                           s.feature == 4 ? std::optional<std::string>{"disciple"} : std::nullopt};
}
} // namespace detail

[[nodiscard]] inline core::Result<DocumentaryResult>
build_admissibility_constraint_set(const DocumentaryInput& input) {
  return detail::construct(detail::specs[0], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
index_definition_fragments(const DocumentaryInput& input) {
  return detail::construct(detail::specs[1], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
build_invariant_declaration_catalog(const DocumentaryInput& input) {
  return detail::construct(detail::specs[2], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
declare_disciple_invariant_scope(const DocumentaryInput& input) {
  return detail::construct(detail::specs[3], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
attach_interpretation_annotations(const DocumentaryInput& input) {
  return detail::construct(detail::specs[4], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
construct_disintegration_relation(const DocumentaryInput& input) {
  return detail::construct(detail::specs[5], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
assemble_invariant_state_vocabulary(const DocumentaryInput& input) {
  return detail::construct(detail::specs[6], input);
}
[[nodiscard]] inline core::Result<DocumentaryResult>
index_state_interpretation_fragments(const DocumentaryInput& input) {
  return detail::construct(detail::specs[7], input);
}
} // namespace tllib::domains::invariants
