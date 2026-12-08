#pragma once

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/shared/contracts.hpp>
#include <vector>

namespace tllib::domains::huit_dimensions {
struct Trace {
  shared::Traceability provenance;
  std::vector<std::string> unresolved, assumptions;
};
namespace detail {
inline std::string feature(std::string_view n) {
  return "TLC-FC-03-HUIT-DIMENSIONS-DE-TL-" + std::string(n);
}
inline core::Error failure(std::string_view n, std::string_view code) {
  std::string stable = "FAIL_HUIT_" + std::string(n) + "_" + std::string(code);
  return {core::ErrorCode::invalid_argument,    stable, feature(n),
          std::string(generated::specs_commit), {},     stable};
}
inline std::string object(std::string_view n) {
  return "TLC-SO-HUIT-DIMENSIONS-DE-TL-" + std::string(n);
}
inline bool source(const shared::OpaqueValue& value, std::string_view id, std::size_t first,
                   std::size_t last) {
  return !value.validate() &&
         value.source_reference.source_path ==
             "maths/03-huit-dimensions-de-tl/huit-dimensions-de-tl.md" &&
         (value.source_reference.source_commit == "68a4d4c728bab655631543b3e1788d4f0da31e8e" ||
          value.source_reference.source_commit == generated::specs_commit) &&
         value.source_reference.object_id == object(id) &&
         value.source_reference.line_range == shared::LineRange{first, last};
}
inline std::set<std::string> reservations(std::string_view n) {
  std::set<std::string> result;
  for (auto suffix :
       {"TYPE", "SIGNATURE", "UNITS", "ORDER", "AGGREGATION", "NUMERICS", "ORACLE", "BOUNDARY"})
    result.insert("TLC-UNRES-HUIT-" + std::string(n) + "-" + suffix);
  if (n == "002")
    result.insert("TLC-UNRES-HUIT-002-IDENTITY");
  return result;
}
inline bool trace(const Trace& trace, std::string_view n) {
  const auto expected = reservations(n);
  return !trace.provenance.validate() && !trace.provenance.categories[0].empty() &&
         trace.unresolved.size() == expected.size() &&
         std::set<std::string>(trace.unresolved.begin(), trace.unresolved.end()) == expected &&
         trace.assumptions == std::vector<std::string>{"TLC-EA-HUIT-" + std::string(n) + "-001"};
}
inline bool traced(const Trace& trace, const shared::ScientificReference& ref) {
  const auto& sources = trace.provenance.categories[0];
  return std::find(sources.begin(), sources.end(), ref) != sources.end();
}
} // namespace detail
struct MessageConvergenceConstraint {
  const shared::OpaqueValue declaration, gamma, limit;
  const std::vector<std::string> phase_labels;
  const Trace trace;
  const std::string feature_id{"TLC-FC-03-HUIT-DIMENSIONS-DE-TL-002"};
  const std::string convergence_evaluation{"unresolved"}, feature_boundary_identity{"unresolved"};
  const std::string contract_id{"TLC-LEC-TLC-FC-03-HUIT-DIMENSIONS-DE-TL-002-001"};
  const std::string result_type{"MessageConvergenceConstraint"};
  const std::string feature_boundary_status{"unresolved"}, identity_status{"unresolved"};
};
[[nodiscard]] inline core::Result<MessageConvergenceConstraint>
build_message_convergence_constraint(const shared::OpaqueValue& declaration,
                                     const std::vector<std::string>& phases,
                                     const shared::OpaqueValue& gamma,
                                     const shared::OpaqueValue& limit, const Trace& trace,
                                     bool execute = false) {
  if (execute)
    return detail::failure("002", "SCIENTIFIC_INVENTION");
  if (!detail::trace(trace, "002") || declaration.validate() || gamma.validate() ||
      limit.validate() || !detail::traced(trace, declaration.source_reference) ||
      !detail::traced(trace, gamma.source_reference) || !detail::traced(trace, limit.source_reference))
    return detail::failure("002", "MISSING_TRACE");
  const std::set<std::string> expected{"germination", "crystallisation", "stabilisation"};
  if (!detail::source(declaration, "011", 77, 84) || phases.size() != expected.size() ||
      std::set<std::string>(phases.begin(), phases.end()) != expected)
    return detail::failure("002", "OPERATION");
  // Canonical presentation only: this order does not prescribe a phase transition.
  return MessageConvergenceConstraint{declaration, gamma, limit,
                                      {"germination", "crystallisation", "stabilisation"}, trace};
}
struct Law {
  std::string role, kind;
  shared::OpaqueValue expression;
};
struct DimensionDynamicsCatalogue {
  const std::map<std::string, Law> entries;
  const Trace trace;
  const std::string feature_id{"TLC-FC-03-HUIT-DIMENSIONS-DE-TL-005"};
  const std::string scientific_evaluation{"not_performed"};
  const std::string contract_id{"TLC-LEC-TLC-FC-03-HUIT-DIMENSIONS-DE-TL-005-001"};
  const std::string result_type{"DimensionDynamicsCatalogue"};
};
[[nodiscard]] inline core::Result<DimensionDynamicsCatalogue>
index_dimension_dynamics_laws(const std::vector<Law>& laws, const Trace& trace,
                              bool execute = false, bool invented_semantics = false) {
  if (invented_semantics)
    return detail::failure("005", "SCIENTIFIC_INVENTION");
  if (execute || laws.size() > 4)
    return detail::failure("005", "OPERATION");
  if (!detail::trace(trace, "005"))
    return detail::failure("005", "MISSING_TRACE");
  struct Entry {
    std::string_view role, id, kind;
    std::size_t first, last;
  };
  constexpr std::array<Entry, 4> specs{
      {{"virtue_development_law", "085", "OpaqueDifferentialLaw", 138, 140},
       {"capacity_evolution_law", "094", "OpaqueStochasticLaw", 179, 181},
       {"practice_acquisition_law", "108", "OpaqueDifferentialLaw", 234, 236},
       {"lived_experience_evolution_law", "115", "OpaqueDifferentialLaw", 258, 260}}};
  std::set<std::string> roles;
  for (const auto& law : laws)
    if (!roles.insert(law.role).second)
      return detail::failure("005", "OPERATION");
  std::map<std::string, Law> result;
  for (const auto& law : laws) {
    auto found =
        std::find_if(specs.begin(), specs.end(), [&](const auto& e) { return e.role == law.role; });
    if (found == specs.end())
      return detail::failure("005", "OPERATION");
    if (law.kind != found->kind ||
        !detail::source(law.expression, found->id, found->first, found->last) ||
        !detail::traced(trace, law.expression.source_reference))
      return detail::failure("005", "MISSING_TRACE");
    result.emplace(law.role, law);
  }
  // Missing required roles have the missing-trace error specified by HD-005-MISSING.
  // Validate duplicates and unknown roles first rather than hiding them by a size check.
  if (result.size() != specs.size())
    return detail::failure("005", "MISSING_TRACE");
  return DimensionDynamicsCatalogue{std::move(result), trace};
}
} // namespace tllib::domains::huit_dimensions
