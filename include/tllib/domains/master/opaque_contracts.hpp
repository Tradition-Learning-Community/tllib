#pragma once
#include <array>
#include <span>
#include <string_view>

namespace tllib::domains::master {
// Frozen reference sets transcribed from the adopted handoff packages and
// named oracles. No equations, endpoints or scientific values are supplied.
inline constexpr std::string_view specs_snapshot = "8d45656a9384c437bc972e0414735e2b689617c2";
struct OpaqueContract {
  std::string_view feature_id, operation_id;
  std::span<const std::string_view> objects, relations, unresolved;
  std::string_view dependency;
};
namespace detail {
inline constexpr std::array<std::string_view, 3> m003_objects = {
    "TLC-SO-MASTER-007", "TLC-SO-MASTER-032", "TLC-SO-MASTER-033"};
inline constexpr std::array<std::string_view, 2> m003_relations = {"TLC-SR-MASTER-006",
                                                                   "TLC-SR-MASTER-030"};
inline constexpr std::array<std::string_view, 0> m003_unresolved = {};
inline constexpr std::array<std::string_view, 8> m004_objects = {
    "TLC-SO-MASTER-004", "TLC-SO-MASTER-006", "TLC-SO-MASTER-017", "TLC-SO-MASTER-018",
    "TLC-SO-MASTER-019", "TLC-SO-MASTER-020", "TLC-SO-MASTER-021", "TLC-SO-MASTER-034"};
inline constexpr std::array<std::string_view, 10> m004_relations = {
    "TLC-SR-MASTER-003", "TLC-SR-MASTER-005", "TLC-SR-MASTER-016", "TLC-SR-MASTER-017",
    "TLC-SR-MASTER-018", "TLC-SR-MASTER-019", "TLC-SR-MASTER-020", "TLC-SR-MASTER-031",
    "TLC-SR-MASTER-036", "TLC-SR-MASTER-037"};
inline constexpr std::array<std::string_view, 15> m004_unresolved = {
    "TLC-GU-00319",      "TLC-GU-00321",      "TLC-GU-00328",      "TLC-GU-00329",
    "TLC-GU-00330",      "TLC-GU-00332",      "TLC-GU-00339",      "TLC-RELISS-MASTER-003",
    "TLC-UT-MASTER-002", "TLC-UT-MASTER-004", "TLC-UT-MASTER-011", "TLC-UT-MASTER-012",
    "TLC-UT-MASTER-013", "TLC-UT-MASTER-015", "TLC-UT-MASTER-022"};
inline constexpr std::array<std::string_view, 2> m007_objects = {"TLC-SO-MASTER-026",
                                                                 "TLC-SO-MASTER-036"};
inline constexpr std::array<std::string_view, 2> m007_relations = {"TLC-SR-MASTER-026",
                                                                   "TLC-SR-MASTER-033"};
inline constexpr std::array<std::string_view, 0> m007_unresolved = {};
inline constexpr std::array<std::string_view, 3> m008_objects = {
    "TLC-SO-MASTER-025", "TLC-SO-MASTER-027", "TLC-SO-MASTER-028"};
inline constexpr std::array<std::string_view, 3> m008_relations = {
    "TLC-SR-MASTER-025", "TLC-SR-MASTER-027", "TLC-SR-MASTER-028"};
inline constexpr std::array<std::string_view, 6> m008_unresolved = {
    "TLC-GU-00333",      "TLC-GU-00334",      "TLC-GU-00335",
    "TLC-UT-MASTER-016", "TLC-UT-MASTER-017", "TLC-UT-MASTER-018"};
inline constexpr std::array<std::string_view, 1> m009_objects = {"TLC-SO-MASTER-031"};
inline constexpr std::array<std::string_view, 0> m009_relations = {};
inline constexpr std::array<std::string_view, 2> m009_unresolved = {"TLC-GU-00338",
                                                                    "TLC-UT-MASTER-021"};
inline constexpr std::array<std::string_view, 3> m010_objects = {
    "TLC-SO-MASTER-022", "TLC-SO-MASTER-023", "TLC-SO-MASTER-024"};
inline constexpr std::array<std::string_view, 5> m010_relations = {
    "TLC-SR-MASTER-021", "TLC-SR-MASTER-022", "TLC-SR-MASTER-023", "TLC-SR-MASTER-024",
    "TLC-SR-MASTER-031"};
inline constexpr std::array<std::string_view, 6> m010_unresolved = {
    "TLC-GU-00331",          "TLC-GU-00332",      "TLC-RELISS-MASTER-001",
    "TLC-RELISS-MASTER-003", "TLC-UT-MASTER-014", "TLC-UT-MASTER-015"};
inline constexpr std::array<std::string_view, 3> m011_objects = {
    "TLC-SO-MASTER-005", "TLC-SO-MASTER-011", "TLC-SO-MASTER-030"};
inline constexpr std::array<std::string_view, 4> m011_relations = {
    "TLC-SR-MASTER-004", "TLC-SR-MASTER-010", "TLC-SR-MASTER-026", "TLC-SR-MASTER-029"};
inline constexpr std::array<std::string_view, 7> m011_unresolved = {
    "TLC-GU-00320",      "TLC-GU-00324",      "TLC-GU-00337",     "TLC-RELISS-MASTER-002",
    "TLC-UT-MASTER-003", "TLC-UT-MASTER-007", "TLC-UT-MASTER-020"};
inline constexpr std::array<std::string_view, 3> m012_objects = {
    "TLC-SO-MASTER-013", "TLC-SO-MASTER-014", "TLC-SO-MASTER-029"};
inline constexpr std::array<std::string_view, 3> m012_relations = {
    "TLC-SR-MASTER-012", "TLC-SR-MASTER-013", "TLC-SR-MASTER-028"};
inline constexpr std::array<std::string_view, 10> m012_unresolved = {
    "TLC-GU-00321",      "TLC-GU-00325",      "TLC-GU-00326",      "TLC-GU-00328",
    "TLC-GU-00336",      "TLC-UT-MASTER-004", "TLC-UT-MASTER-008", "TLC-UT-MASTER-009",
    "TLC-UT-MASTER-011", "TLC-UT-MASTER-019"};
inline constexpr std::array<std::string_view, 1> m014_objects = {"TLC-SO-MASTER-003"};
inline constexpr std::array<std::string_view, 2> m014_relations = {"TLC-SR-MASTER-002",
                                                                   "TLC-SR-MASTER-029"};
inline constexpr std::array<std::string_view, 3> m014_unresolved = {
    "TLC-GU-00343", "TLC-RELISS-MASTER-002", "TLC-UT-MASTER-026"};
} // namespace detail
inline constexpr std::array<OpaqueContract, 9> opaque_contracts = {{
    {"TLC-FC-00-MASTER-003", "EVALUATE-ADMISSIBLE-MASTER-CONSTRAINTS", detail::m003_objects,
     detail::m003_relations, detail::m003_unresolved, "community"},
    {"TLC-FC-00-MASTER-004", "EVALUATE-RESERVED-MASTER-CONSTRAINTS", detail::m004_objects,
     detail::m004_relations, detail::m004_unresolved, "disciple"},
    {"TLC-FC-00-MASTER-007", "EVALUATE-ADMISSIBLE-MASTER-DYNAMICS", detail::m007_objects,
     detail::m007_relations, detail::m007_unresolved, ""},
    {"TLC-FC-00-MASTER-008", "EVALUATE-RESERVED-MASTER-DYNAMICS", detail::m008_objects,
     detail::m008_relations, detail::m008_unresolved, ""},
    {"TLC-FC-00-MASTER-009", "EVALUATE-MASTER-RUPTURE-EQUATION", detail::m009_objects,
     detail::m009_relations, detail::m009_unresolved, ""},
    {"TLC-FC-00-MASTER-010", "EVALUATE-MASTER-INVARIANTS", detail::m010_objects,
     detail::m010_relations, detail::m010_unresolved, ""},
    {"TLC-FC-00-MASTER-011", "EVALUATE-MASTER-METRICS", detail::m011_objects,
     detail::m011_relations, detail::m011_unresolved, ""},
    {"TLC-FC-00-MASTER-012", "EVALUATE-MASTER-OPERATORS", detail::m012_objects,
     detail::m012_relations, detail::m012_unresolved, "community"},
    {"TLC-FC-00-MASTER-014", "EVALUATE-MASTER-DISCIPLE-RELATION", detail::m014_objects,
     detail::m014_relations, detail::m014_unresolved, "disciple"},
}};
[[nodiscard]] inline const OpaqueContract* find_opaque_contract(std::string_view id) noexcept {
  for (const auto& contract : opaque_contracts)
    if (contract.feature_id == id)
      return &contract;
  return nullptr;
}
} // namespace tllib::domains::master
