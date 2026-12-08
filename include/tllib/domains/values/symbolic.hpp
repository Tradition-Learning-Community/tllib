#pragma once
#include <iterator>
#include <tllib/shared/source_record.hpp>

namespace tllib::domains::values {
using shared::SourceEntry;
using shared::SymbolTable;
inline constexpr std::string_view science_path = "maths/09-values/values.md";
namespace detail {
inline std::string feature_id(unsigned n) {
  return "TLC-FC-09-VALUES-" + std::string(n < 10 ? "00" : "0") + std::to_string(n);
}
inline std::string source_id(std::string_view kind, unsigned n) {
  return "TLC-" + std::string(kind) + "-VALUES-" +
         (n < 10    ? "00"
          : n < 100 ? "0"
                    : "") +
         std::to_string(n);
}
inline core::Error error(unsigned n, std::string code, std::string message) {
  return shared::source_record_error(feature_id(n), "VALUES_" + std::move(code),
                                     std::move(message));
}
inline core::Error unsupported(unsigned n) {
  return shared::source_record_error(
      feature_id(n), "UNRESOLVED_SCIENTIFIC_SEMANTICS",
      "Scientific evaluation not authorized by this structural contract",
      core::ErrorCode::unavailable_capability);
}
inline bool trace_valid(const shared::Traceability& trace, unsigned n) {
  if (trace.validate())
    return false;
  const auto id = feature_id(n);
  const std::array<std::string, 8> paths{std::string(science_path),
                                         "registry/math-contracts/" + id + "/contract.yaml",
                                         "registry/ir/" + id + "/ir.yaml",
                                         "registry/optimized-ir/values/" + id + "/ir.yaml",
                                         "registry/algorithms/values/" + id + "/algorithm.yaml",
                                         "registry/test-plans/" + id + "/test-plan.yaml",
                                         "registry/oracles/values/" + id + "/oracle.yaml",
                                         "registry/domain-finalization/values/feature-status.yaml"};
  for (std::size_t i = 0; i < paths.size(); ++i)
    if (std::none_of(trace.categories[i].begin(), trace.categories[i].end(),
                     [&](const auto& r) { return r.source_path == paths[i]; }))
      return false;
  for (auto filename : {"module-specification.yaml", "patterns.yaml", "decision-required.yaml"}) {
    const auto path = std::string("registry/domain-finalization/values/") + filename;
    if (std::none_of(trace.categories[7].begin(), trace.categories[7].end(),
                     [&](const auto& r) { return r.source_path == path; }))
      return false;
  }
  return true;
}
inline bool source_pair(const SourceEntry& e, unsigned object, unsigned relation) {
  return e.source_object == source_id("SO", object) &&
         e.source_relation == source_id("SR", relation) &&
         shared::valid_source_entry(e, science_path);
}
// Minimal textual framing check for the source-specific expression carriers.
// No grammar, name resolution, simplification or scientific parsing is performed.
inline bool expression_shape(std::string_view expression) {
  std::vector<char> closing;
  bool equal = false, left = false, right = false;
  for (char c : expression) {
    if (c == '\0' || (static_cast<unsigned char>(c) < 32 && c != '\n' && c != '\r' && c != '\t'))
      return false;
    if (c == '(')
      closing.push_back(')');
    else if (c == '[')
      closing.push_back(']');
    else if (c == '{')
      closing.push_back('}');
    else if (c == ')' || c == ']' || c == '}') {
      if (closing.empty() || closing.back() != c)
        return false;
      closing.pop_back();
    } else if (c == '=' && closing.empty()) {
      // One source-bound equation; nested predicate payloads remain opaque.
      if (equal || !left)
        return false;
      equal = true;
    } else if (c != '=' && c != ' ' && c != '\n' && c != '\r' && c != '\t') {
      if (equal)
        right = true;
      else
        left = true;
    }
  }
  return equal && left && right && closing.empty();
}
struct RoleBinding {
  std::string_view role;
  unsigned object, relation;
};
inline std::optional<core::Error> check_roles(unsigned n, std::span<const SourceEntry> entries,
                                              std::span<const RoleBinding> roles,
                                              std::string_view missing, std::string_view duplicate,
                                              std::string_view mismatch) {
  std::set<std::string_view> seen;
  for (const auto& e : entries) {
    auto role =
        std::find_if(roles.begin(), roles.end(), [&](const auto& r) { return r.role == e.role; });
    if (role == roles.end() || !source_pair(e, role->object, role->relation))
      return error(n, std::string(mismatch), "Role/source mismatch");
    if (!seen.insert(e.role).second)
      return error(n, std::string(duplicate), "Repeated role");
  }
  if (seen.size() != roles.size())
    return error(n, std::string(missing), "Missing required role");
  return {};
}
inline bool valid_symbols(std::span<const SourceEntry> entries, const SymbolTable& symbols) {
  if (std::any_of(symbols.begin(), symbols.end(),
                  [](const auto& p) { return p.first.empty() || p.second.validate(); }))
    return false;
  return std::all_of(entries.begin(), entries.end(),
                     [&](const auto& e) { return shared::symbols_bound(e, symbols); });
}
} // namespace detail
// Internal source-bound AST carrier. Specific factories below enforce the
// scientific contract's membership and role guards. No Value, evaluation,
// numerical metric, aggregation or operator invocation is defined by this type.
class ValueSymbolicRecord final {
public:
  [[nodiscard]] const shared::SourceRecordMetadata& metadata() const& noexcept {
    return metadata_;
  }
  const shared::SourceRecordMetadata& metadata() const&& = delete;
  [[nodiscard]] std::span<const SourceEntry> entries() const& noexcept {
    return entries_;
  }
  std::span<const SourceEntry> entries() const&& = delete;
  [[nodiscard]] const SymbolTable& symbols() const& noexcept {
    return symbols_;
  }
  const SymbolTable& symbols() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    return shared::detail::canonical_source_record(metadata_, entries_, symbols_);
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  compile_axiomatic_foundation_constraint_ast(std::vector<SourceEntry> statements,
                                              shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 1;
    if (execute)
      return detail::unsupported(n);
    if (statements.empty())
      return detail::error(n, "EMPTY_STATEMENT_SET", "Required nonempty statements");
    std::set<std::string> ids;
    for (const auto& e : statements) {
      if (!detail::source_pair(e, 38, 37))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown axiomatic source");
      if (!ids.insert(e.identity).second)
        return detail::error(n, "DUPLICATE_STATEMENT_IDENTIFIER", "Repeated statement identity");
    }
    return make(n, "AxiomaticConstraintAst",
                {"axiom_scientific_status", "constraint_truth_semantics"}, std::move(statements),
                {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  assemble_admissible_value_dynamics_ast(std::vector<SourceEntry> equations, SymbolTable symbols,
                                         shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 3;
    if (execute)
      return detail::unsupported(n);
    constexpr std::array<detail::RoleBinding, 4> roles{{{"short_term", 93, 92},
                                                        {"context_orientation", 95, 94},
                                                        {"context_hierarchy", 96, 95},
                                                        {"group_impact", 99, 98}}};
    if (auto e = detail::check_roles(n, equations, roles, "MISSING_EQUATION_SOURCE",
                                     "DUPLICATE_EQUATION_ROLE", "MISSING_EQUATION_SOURCE"))
      return *e;
    if (symbols.empty() || !detail::valid_symbols(equations, symbols))
      return detail::error(n, "UNBOUND_SYMBOL", "Missing or invalid symbol binding");
    return make(n, "AdmissibleValueDynamicsAst",
                {"state_domains", "initial_conditions", "solver_and_discretization"},
                std::move(equations), std::move(symbols), std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  assemble_deferred_value_dynamics_ast(std::vector<SourceEntry> equations,
                                       shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 4;
    if (execute)
      return detail::unsupported(n);
    constexpr std::array<detail::RoleBinding, 3> roles{
        {{"consolidation", 94, 93}, {"motivation", 98, 97}, {"collective_feedback", 101, 100}}};
    for (const auto& e : equations)
      if (std::none_of(roles.begin(), roles.end(),
                       [&](const auto& r) { return detail::source_pair(e, r.object, r.relation); }))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown deferred equation source");
    if (auto e = detail::check_roles(n, equations, roles, "MISSING_REQUIRED_ROLE",
                                     "SOURCE_ROLE_MISMATCH", "SOURCE_ROLE_MISMATCH"))
      return *e;
    for (const auto& e : equations)
      if (!e.classification || e.classification->empty())
        return detail::error(n, "SOURCE_ROLE_MISMATCH", "Missing local blocker");
    return make(
        n, "DeferredValueDynamicsAst",
        {"consolidation_semantics", "motivation_semantics", "collective_feedback_semantics"},
        std::move(equations), {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  assemble_value_transformation_ast(std::vector<SourceEntry> equations, SymbolTable symbols,
                                    shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 6;
    if (execute)
      return detail::unsupported(n);
    constexpr std::array<detail::RoleBinding, 2> roles{
        {{"decision", 97, 96}, {"collective", 100, 99}}};
    if (auto e = detail::check_roles(n, equations, roles, "MISSING_TRANSFORMATION_BRANCH",
                                     "BRANCH_SOURCE_MISMATCH", "BRANCH_SOURCE_MISMATCH"))
      return *e;
    if (!detail::valid_symbols(equations, symbols))
      return detail::error(n, "UNBOUND_SYMBOL", "Missing or invalid symbol binding");
    return make(n, "ValueTransformationAst", {"input_output_domains", "evaluation_algorithm"},
                std::move(equations), std::move(symbols), std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord> compile_fundamental_principle_invariant(
      std::optional<shared::OpaqueValue> before, std::optional<shared::OpaqueValue> after,
      SourceEntry claim, shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 8;
    if (execute)
      return detail::unsupported(n);
    if (!before || !after || before->validate() || after->validate())
      return detail::error(n, "MISSING_PRINCIPLE_REFERENCE", "Missing before/after reference");
    if (!detail::source_pair(claim, 41, 40))
      return detail::error(n, "SOURCE_CLAIM_MISMATCH", "Invalid invariant source");
    SymbolTable args;
    args.emplace("before", std::move(*before));
    args.emplace("after", std::move(*after));
    return make(n, "FundamentalPrincipleInvariant",
                {"principle_equality_semantics", "permitted_transformation_scope"},
                {std::move(claim)}, std::move(args), std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord> compile_partial_invariance_predicate(
      shared::OpaqueValue perturbation, std::optional<shared::OpaqueValue> radius,
      std::optional<SourceEntry> claim, shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 9;
    if (execute)
      return detail::unsupported(n);
    if (!radius || radius->validate() || radius->payload.empty())
      return detail::error(n, "MISSING_RADIUS_SYMBOL", "Missing radius symbol");
    if (!claim)
      return detail::error(n, "MISSING_ORDER_CLAIM", "Missing relative order claim");
    if (perturbation.validate() || !detail::source_pair(*claim, 51, 50))
      return detail::error(n, "SOURCE_CLAIM_MISMATCH", "Invalid partial-invariance source");
    SymbolTable args;
    args.emplace("perturbation", std::move(perturbation));
    args.emplace("radius", std::move(*radius));
    return make(n, "PartialInvariancePredicate",
                {"norm_semantics", "relative_order_semantics", "radius_domain"},
                {std::move(*claim)}, std::move(args), std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  assemble_essential_property_predicates(std::vector<SourceEntry> claims,
                                         shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 10;
    if (execute)
      return detail::unsupported(n);
    constexpr std::array<detail::RoleBinding, 5> roles{{{"invariance", 3, 2},
                                                        {"hierarchy", 3, 2},
                                                        {"motivation", 3, 2},
                                                        {"context", 3, 2},
                                                        {"integration", 3, 2}}};
    if (auto e = detail::check_roles(n, claims, roles, "MISSING_PROPERTY_KIND",
                                     "DUPLICATE_PROPERTY_KIND", "UNKNOWN_PROPERTY_KIND"))
      return *e;
    std::set<std::string> ids;
    for (const auto& c : claims)
      if (!ids.insert(c.identity).second)
        return detail::error(n, "DUPLICATE_PROPERTY_KIND", "Repeated claim identity");
    // This contract prescribes source order, irrespective of map iteration order.
    std::vector<SourceEntry> ordered;
    ordered.reserve(roles.size());
    for (const auto& r : roles) {
      auto i = std::find_if(claims.begin(), claims.end(),
                            [&](const auto& c) { return c.role == r.role; });
      ordered.push_back(std::move(*i));
    }
    return make(n, "EssentialPropertyPredicateSet",
                {"property_evaluation_semantics", "cross_property_consistency"}, std::move(ordered),
                {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  declare_quantitative_measure_catalog(std::vector<SourceEntry> declarations,
                                       shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 11;
    if (execute)
      return detail::unsupported(n);
    // The handoff requires at least one declaration. No feature-specific
    // stable error is specified for the empty collection.
    if (declarations.empty())
      return core::invalid("A measure catalog requires at least one declaration");
    std::set<std::string> ids;
    for (const auto& e : declarations) {
      if (e.value.source_reference.source_path.empty())
        return detail::error(n, "MISSING_MEASURE_PROVENANCE", "Missing measure provenance");
      if (!detail::source_pair(e, 17, 16))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown measure source");
      if (!ids.insert(e.identity).second)
        return detail::error(n, "DUPLICATE_MEASURE_IDENTIFIER", "Repeated measure identity");
    }
    return make(n, "QuantitativeMeasureCatalog",
                {"metric_formulas", "scales_and_units", "comparison_semantics"},
                std::move(declarations), {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  bind_value_function_operator_descriptors(std::vector<SourceEntry> descriptors,
                                           shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 13;
    if (execute)
      return detail::unsupported(n);
    constexpr std::array<detail::RoleBinding, 4> roles{{{"professional", 9, 8},
                                                        {"decision_weight", 43, 42},
                                                        {"transmission_system", 46, 45},
                                                        {"numeric", 73, 72}}};
    if (auto e = detail::check_roles(n, descriptors, roles, "MISSING_OPERATOR_ROLE",
                                     "DUPLICATE_OPERATOR_ROLE", "DESCRIPTOR_SOURCE_MISMATCH"))
      return *e;
    return make(n, "ValueOperatorRegistry",
                {"operator_signatures", "numeric_representation", "return_semantics"},
                std::move(descriptors), {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  compile_axiomatic_dynamics_expression(SourceEntry expression, shared::Traceability trace,
                                        bool execute = false) {
    constexpr unsigned n = 5;
    if (execute)
      return detail::unsupported(n);
    if (expression.value.payload.empty())
      return detail::error(n, "EMPTY_EXPRESSION", "Empty symbolic expression");
    if (expression.source_object != detail::source_id("SO", 102))
      return detail::error(n, "UNEXPECTED_SOURCE_OBJECT", "Unexpected axiomatic dynamics source");
    if (!detail::source_pair(expression, 102, 101) ||
        !detail::expression_shape(expression.value.payload))
      return detail::error(n, "EXPRESSION_PARSE_ERROR", "Invalid structural equation carrier");
    return make(n, "AxiomaticDynamicsExpressionNode",
                {"axiomatic_dynamics_classification", "evaluation_semantics"},
                {std::move(expression)}, {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord> compile_validity_domain_membership_ast(
      SourceEntry expression, std::vector<std::string> tuple_symbols,
      std::vector<SourceEntry> predicates, shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 7;
    if (execute)
      return detail::unsupported(n);
    const std::vector<std::string> expected{"s", "d", "c", "t", "e"};
    for (const auto& id : expected)
      if (std::find(tuple_symbols.begin(), tuple_symbols.end(), id) == tuple_symbols.end())
        return detail::error(n, "MISSING_TUPLE_COMPONENT", "Missing tuple symbol");
    if (tuple_symbols != expected || !detail::source_pair(expression, 61, 60) ||
        !detail::expression_shape(expression.value.payload) ||
        expression.role != "domain_expression")
      return detail::error(n, "EXPRESSION_PARSE_ERROR",
                           "Invalid validity-domain expression or tuple shape");
    std::set<std::string> roles;
    for (const auto& p : predicates) {
      if (std::find(expected.begin(), expected.end(), p.role) == expected.end() ||
          !detail::source_pair(p, 61, 60) || !roles.insert(p.role).second)
        return detail::error(n, "UNKNOWN_MEMBERSHIP_PREDICATE",
                             "Invalid source predicate identity");
      if (p.value.payload.empty())
        return detail::error(n, "EXPRESSION_PARSE_ERROR", "Empty predicate expression");
    }
    if (roles.size() != expected.size())
      return detail::error(n, "UNKNOWN_MEMBERSHIP_PREDICATE", "Missing source predicate");
    if (!expression.symbol_references.empty() && expression.symbol_references != tuple_symbols)
      return detail::error(n, "EXPRESSION_PARSE_ERROR",
                           "Tuple references differ from the supplied tuple");
    expression.symbol_references = std::move(tuple_symbols);
    std::vector<SourceEntry> entries;
    entries.reserve(1 + predicates.size());
    entries.push_back(std::move(expression));
    for (auto& p : predicates)
      entries.push_back(std::move(p));
    return make(n, "ValidityDomainMembershipAst",
                {"carrier_set_definitions", "membership_evaluation_policy"}, std::move(entries), {},
                std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord>
  declare_value_space_structure(std::vector<SourceEntry> spaces, std::vector<SourceEntry> edges,
                                shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 12;
    if (execute)
      return detail::unsupported(n);
    if (spaces.empty())
      return detail::error(n, "EDGE_ENDPOINT_MISSING", "At least one source space is required");
    std::set<std::string> space_ids, edge_ids;
    for (const auto& space : spaces) {
      if (space.role != "space" || !detail::source_pair(space, 37, 36))
        return detail::error(n, "UNKNOWN_STRUCTURE_EDGE", "Invalid source space declaration");
      if (!space_ids.insert(space.identity).second)
        return detail::error(n, "DUPLICATE_SPACE_IDENTIFIER", "Repeated space identity");
    }
    for (const auto& edge : edges) {
      if ((edge.role != "containment" && edge.role != "association") ||
          !detail::source_pair(edge, 37, 36) || !edge_ids.insert(edge.identity).second)
        return detail::error(n, "UNKNOWN_STRUCTURE_EDGE", "Unknown or repeated declared edge");
      if (edge.symbol_references.size() != 2 || !space_ids.contains(edge.symbol_references[0]) ||
          !space_ids.contains(edge.symbol_references[1]))
        return detail::error(n, "EDGE_ENDPOINT_MISSING", "Missing edge endpoint");
    }
    for (auto& edge : edges)
      spaces.push_back(std::move(edge));
    return make(n, "ValueSpaceStructure",
                {"space_dimensions", "topology_and_metric", "edge_semantics"}, std::move(spaces),
                {}, std::move(trace));
  }
  [[nodiscard]] static core::Result<ValueSymbolicRecord> from_wire(std::string_view bytes,
                                                                   std::string_view feature) {
    auto decoded = shared::detail::read_source_record(bytes, feature);
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    auto& entries = record.entries;
    auto& symbols = record.symbols;
    auto& trace = record.provenance;
    auto reconstruct = [&]() -> core::Result<ValueSymbolicRecord> {
      if (feature == detail::feature_id(1))
        return compile_axiomatic_foundation_constraint_ast(std::move(entries), std::move(trace));
      if (feature == detail::feature_id(3))
        return assemble_admissible_value_dynamics_ast(std::move(entries), std::move(symbols),
                                                      std::move(trace));
      if (feature == detail::feature_id(4))
        return assemble_deferred_value_dynamics_ast(std::move(entries), std::move(trace));
      if (feature == detail::feature_id(6))
        return assemble_value_transformation_ast(std::move(entries), std::move(symbols),
                                                 std::move(trace));
      if (feature == detail::feature_id(8) && entries.size() == 1 && symbols.contains("before") &&
          symbols.contains("after"))
        return compile_fundamental_principle_invariant(
            std::move(symbols.at("before")), std::move(symbols.at("after")),
            std::move(entries.front()), std::move(trace));
      if (feature == detail::feature_id(9) && entries.size() == 1 &&
          symbols.contains("perturbation") && symbols.contains("radius"))
        return compile_partial_invariance_predicate(std::move(symbols.at("perturbation")),
                                                    std::move(symbols.at("radius")),
                                                    std::move(entries.front()), std::move(trace));
      if (feature == detail::feature_id(10))
        return assemble_essential_property_predicates(std::move(entries), std::move(trace));
      if (feature == detail::feature_id(11))
        return declare_quantitative_measure_catalog(std::move(entries), std::move(trace));
      if (feature == detail::feature_id(13))
        return bind_value_function_operator_descriptors(std::move(entries), std::move(trace));
      if (feature == detail::feature_id(5) && entries.size() == 1)
        return compile_axiomatic_dynamics_expression(std::move(entries.front()), std::move(trace));
      if (feature == detail::feature_id(7) && !entries.empty()) {
        auto expression = std::move(entries.front());
        auto tuple = expression.symbol_references;
        entries.erase(entries.begin());
        return compile_validity_domain_membership_ast(std::move(expression), std::move(tuple),
                                                      std::move(entries), std::move(trace));
      }
      if (feature == detail::feature_id(12)) {
        auto first_edge = std::find_if(entries.begin(), entries.end(),
                                       [](const auto& e) { return e.role != "space"; });
        std::vector<SourceEntry> edges(std::make_move_iterator(first_edge),
                                       std::make_move_iterator(entries.end()));
        entries.erase(first_edge, entries.end());
        return declare_value_space_structure(std::move(entries), std::move(edges),
                                             std::move(trace));
      }
      return core::invalid("Unsupported or malformed value source record");
    };
    return shared::detail::verify_roundtrip(reconstruct(), bytes);
  }

private:
  ValueSymbolicRecord(shared::SourceRecordMetadata m, std::vector<SourceEntry> e, SymbolTable s)
      : metadata_(std::move(m)), entries_(std::move(e)), symbols_(std::move(s)) {}
  static core::Result<ValueSymbolicRecord> make(unsigned n, std::string repr,
                                                std::vector<std::string> unresolved,
                                                std::vector<SourceEntry> entries,
                                                SymbolTable symbols, shared::Traceability trace) {
    if (!detail::trace_valid(trace, n))
      return core::invalid("Incomplete value source provenance");
    auto id = detail::feature_id(n);
    shared::SourceRecordMetadata metadata{id, std::move(repr), std::move(unresolved),
                                          "TLC-EA-" + id + "-001", std::move(trace)};
    return ValueSymbolicRecord(std::move(metadata), std::move(entries), std::move(symbols));
  }
  shared::SourceRecordMetadata metadata_;
  std::vector<SourceEntry> entries_;
  SymbolTable symbols_;
};
} // namespace tllib::domains::values
