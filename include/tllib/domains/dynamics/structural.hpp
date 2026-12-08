#pragma once
#include <tllib/shared/source_record.hpp>

namespace tllib::domains::dynamics {
using shared::SourceEntry;
using shared::SymbolTable;
inline constexpr std::string_view science_path = "maths/05-dynamics/dynamics.md";
namespace detail {
inline std::string source_id(std::string_view kind, unsigned n) {
  const auto num = std::to_string(n);
  return "TLC-" + std::string(kind) + "-DYNAMICS-" + std::string(3 - num.size(), '0') + num;
}
inline std::string feature_id(unsigned n) {
  return source_id("FC-05", n);
}
inline core::Error error(unsigned n, std::string code, std::string message) {
  const auto category = code == "UNRESOLVED_SCIENTIFIC_SEMANTICS"
                            ? core::ErrorCode::unavailable_capability
                            : core::ErrorCode::invalid_argument;
  return shared::source_record_error(feature_id(n), std::move(code), std::move(message), category);
}
inline shared::SourceRecordMetadata metadata(unsigned n, std::string representation,
                                             std::vector<std::string> unresolved,
                                             shared::Traceability trace) {
  auto id = feature_id(n);
  return {id, std::move(representation), std::move(unresolved), "TLC-PA-" + id + "-001",
          std::move(trace)};
}
inline bool trace_valid(const shared::Traceability& trace, unsigned n) {
  if (trace.validate())
    return false;
  const auto id = feature_id(n);
  const std::array<std::string, 8> paths{
      std::string(science_path),
      "registry/math-contracts/" + id + "/contract.yaml",
      "ir/" + id + "/ir.prototype.json",
      "registry/optimized-ir/dynamics/" + id + "/ir.yaml",
      "registry/algorithms/dynamics/" + id + "/algorithm.yaml",
      "registry/test-plans/" + id + "/test-plan.yaml",
      "registry/oracles/dynamics/" + id + "/oracle.yaml",
      "registry/domain-finalization/dynamics/decision-required.yaml"};
  for (std::size_t i = 0; i < paths.size(); ++i)
    if (std::none_of(trace.categories[i].begin(), trace.categories[i].end(),
                     [&](const auto& r) { return r.source_path == paths[i]; }))
      return false;
  for (auto filename : {"module-specification.yaml", "patterns.yaml"}) {
    const auto path = std::string("registry/domain-finalization/dynamics/") + filename;
    if (std::none_of(trace.categories[7].begin(), trace.categories[7].end(),
                     [&](const auto& r) { return r.source_path == path; }))
      return false;
  }
  if (n == 1) {
    for (auto filename : {"normalized-equations.tex", "symbol-table.yaml", "issues.yaml",
                          "implementation-decisions-required.yaml"}) {
      const auto path = "registry/math-contracts/" + id + "/" + filename;
      if (std::none_of(trace.categories[1].begin(), trace.categories[1].end(),
                       [&](const auto& r) { return r.source_path == path; }))
        return false;
    }
    for (auto filename : {"ir.yaml", "nodes.yaml", "types.yaml", "constraints.yaml", "issues.yaml",
                          "traceability.yaml"}) {
      const auto path = "ir/" + id + "/" + filename;
      if (std::none_of(trace.categories[2].begin(), trace.categories[2].end(),
                       [&](const auto& r) { return r.source_path == path; }))
        return false;
    }
  }
  return true;
}
inline bool source_pair(const SourceEntry& e, unsigned object, unsigned relation) {
  return e.source_object == source_id("SO", object) &&
         e.source_relation == source_id("SR", relation);
}
inline bool valid_symbols(const SymbolTable& symbols) {
  return std::all_of(symbols.begin(), symbols.end(),
                     [](const auto& p) { return !p.first.empty() && !p.second.validate(); });
}
} // namespace detail
// No dynamics solver, trajectory or scientific state is represented here.
// Each named factory below validates only the assigned structural contract.
class StateCandidateRecord final {
public:
  [[nodiscard]] static core::Result<StateCandidateRecord>
  create(std::vector<SourceEntry> components, shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 6;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "No scientific state inference authorized");
    if (!detail::trace_valid(trace, n))
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Missing source provenance");
    std::set<std::string> keys;
    for (const auto& e : components) {
      bool object_known = false, relation_known = false;
      for (unsigned i = 1; i <= 13; ++i)
        if (i != 8 && e.source_object == detail::source_id("SO", i))
          object_known = true;
      for (unsigned i = 1; i <= 12; ++i)
        if (i != 7 && e.source_relation == detail::source_id("SR", i))
          relation_known = true;
      if (!object_known || !relation_known)
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown state-candidate source");
      if (!shared::valid_source_entry(e, science_path) || e.identity != e.source_object ||
          !keys.insert(e.identity).second)
        return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid or repeated component key");
    }
    std::vector<std::string> unresolved;
    for (unsigned i = 1; i <= 12; ++i)
      if (i != 7)
        unresolved.push_back(detail::source_id("UT", i));
    return StateCandidateRecord(
        detail::metadata(n, "StateCandidateRecord", std::move(unresolved), std::move(trace)),
        std::move(components));
  }
  [[nodiscard]] static constexpr std::string_view completeness() noexcept {
    return "unasserted";
  }
  [[nodiscard]] static constexpr std::string_view state_space() noexcept {
    return "undefined";
  }
  [[nodiscard]] std::span<const SourceEntry> components() const& noexcept {
    return components_;
  }
  std::span<const SourceEntry> components() const&& = delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata() const& noexcept {
    return metadata_;
  }
  const shared::SourceRecordMetadata& metadata() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    return shared::detail::canonical_source_record(metadata_, components_);
  }
  [[nodiscard]] static core::Result<StateCandidateRecord> from_wire(std::string_view bytes) {
    auto decoded = shared::detail::read_source_record(bytes, detail::feature_id(6));
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    if (!record.symbols.empty())
      return core::invalid("Unexpected symbol table");
    return shared::detail::verify_roundtrip(
        create(std::move(record.entries), std::move(record.provenance)), bytes);
  }

private:
  StateCandidateRecord(shared::SourceRecordMetadata m, std::vector<SourceEntry> c)
      : metadata_(std::move(m)), components_(std::move(c)) {}
  shared::SourceRecordMetadata metadata_;
  std::vector<SourceEntry> components_;
};
class UnevaluatedStochasticEquation final {
public:
  [[nodiscard]] static core::Result<UnevaluatedStochasticEquation>
  create(SourceEntry expression, SymbolTable symbols, shared::Traceability trace,
         bool execute = false) {
    constexpr unsigned n = 3;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "Stochastic semantics remain unresolved");
    if (expression.value.semantic_type_id != "OpaqueStochasticExpression" ||
        expression.value.payload.empty())
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Expected an opaque stochastic expression");
    if (!detail::source_pair(expression, 20, 19) || !shared::symbols_bound(expression, symbols))
      return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown expression source or symbol");
    if (!shared::valid_source_entry(expression, science_path) || !detail::valid_symbols(symbols) ||
        !detail::trace_valid(trace, n) ||
        expression.classification != std::optional<std::string>("blocked_locally"))
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid stochastic expression carrier");
    return UnevaluatedStochasticEquation(
        detail::metadata(n, "UnevaluatedStochasticEquation",
                         {"catalogue_blocked_locally", "stochastic_semantics"}, std::move(trace)),
        std::move(expression), std::move(symbols));
  }
  [[nodiscard]] static constexpr std::string_view local_status() noexcept {
    return "blocked_locally";
  }
  [[nodiscard]] static constexpr std::string_view evaluation() noexcept {
    return "unevaluated";
  }
  [[nodiscard]] const SourceEntry& expression() const& noexcept {
    return expression_;
  }
  const SourceEntry& expression() const&& = delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata() const& noexcept {
    return metadata_;
  }
  const shared::SourceRecordMetadata& metadata() const&& = delete;
  [[nodiscard]] const SymbolTable& symbols() const& noexcept {
    return symbols_;
  }
  const SymbolTable& symbols() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    return shared::detail::canonical_source_record(metadata_, std::span(&expression_, 1), symbols_);
  }
  [[nodiscard]] static core::Result<UnevaluatedStochasticEquation>
  from_wire(std::string_view bytes) {
    auto decoded = shared::detail::read_source_record(bytes, detail::feature_id(3));
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    if (record.entries.size() != 1)
      return core::invalid("Expected one stochastic expression");
    return shared::detail::verify_roundtrip(create(std::move(record.entries.front()),
                                                   std::move(record.symbols),
                                                   std::move(record.provenance)),
                                            bytes);
  }

private:
  UnevaluatedStochasticEquation(shared::SourceRecordMetadata m, SourceEntry e, SymbolTable s)
      : metadata_(std::move(m)), expression_(std::move(e)), symbols_(std::move(s)) {}
  shared::SourceRecordMetadata metadata_;
  SourceEntry expression_;
  SymbolTable symbols_;
};
class UnclassifiedStateEvolutionNode final {
public:
  [[nodiscard]] static core::Result<UnclassifiedStateEvolutionNode>
  create(SourceEntry expression, std::optional<shared::OpaqueValue> hint,
         shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 7;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "State/evolution classification is not authorized");
    if (expression.value.semantic_type_id != "OpaqueExpression" ||
        expression.value.payload.empty() || (hint && hint->semantic_type_id != "OpaqueTag"))
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid expression or hint carrier");
    if (!detail::source_pair(expression, 8, 7))
      return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown expression source");
    if (!shared::valid_source_entry(expression, science_path) || !detail::trace_valid(trace, n) ||
        (hint && hint->validate()) ||
        (expression.classification && *expression.classification != "unresolved"))
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid expression or hint");
    return UnclassifiedStateEvolutionNode(
        detail::metadata(n, "UnclassifiedStateEvolutionNode",
                         {"TLC-UT-DYNAMICS-007", "state_vs_evolution_boundary"}, std::move(trace)),
        std::move(expression), std::move(hint));
  }
  [[nodiscard]] static constexpr std::string_view hint_role() noexcept {
    return "metadata_only";
  }
  [[nodiscard]] static constexpr std::string_view classification() noexcept {
    return "unresolved";
  }
  [[nodiscard]] const SourceEntry& expression() const& noexcept {
    return expression_;
  }
  const SourceEntry& expression() const&& = delete;
  [[nodiscard]] const std::optional<shared::OpaqueValue>& hint() const& noexcept {
    return hint_;
  }
  const std::optional<shared::OpaqueValue>& hint() const&& = delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata() const& noexcept {
    return metadata_;
  }
  const shared::SourceRecordMetadata& metadata() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(metadata_.feature_id);
    w.add(metadata_.canonical());
    w.add(expression_.canonical());
    w.optional(hint_ ? std::optional<std::string>(hint_->canonical()) : std::nullopt);
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<UnclassifiedStateEvolutionNode>
  from_wire(std::string_view bytes) {
    const auto id = detail::feature_id(7);
    auto decoded = shared::wire::decode(bytes, id);
    if (!decoded)
      return *decoded.error_if();
    const auto& f = *decoded.value_if();
    if (f.size() < 6)
      return core::invalid("Truncated state/evolution descriptor");
    auto trace = shared::detail::read_source_metadata(f[3], id);
    auto entry = shared::detail::read_source_entry(f[4]);
    if (!trace || !entry)
      return core::invalid("Invalid state/evolution descriptor");
    std::size_t pos = 5;
    std::optional<std::string> hint_bytes;
    std::optional<shared::OpaqueValue> hint;
    if (!shared::wire::read_optional(f, pos, hint_bytes) || pos != f.size())
      return core::invalid("Invalid hint transport");
    if (hint_bytes) {
      auto value = shared::wire::read_opaque(*hint_bytes);
      if (!value)
        return *value.error_if();
      hint = std::move(value).take_value();
    }
    return shared::detail::verify_roundtrip(
        create(std::move(entry).take_value(), std::move(hint), std::move(trace).take_value()),
        bytes);
  }

private:
  UnclassifiedStateEvolutionNode(shared::SourceRecordMetadata m, SourceEntry e,
                                 std::optional<shared::OpaqueValue> h)
      : metadata_(std::move(m)), expression_(std::move(e)), hint_(std::move(h)) {}
  shared::SourceRecordMetadata metadata_;
  SourceEntry expression_;
  std::optional<shared::OpaqueValue> hint_;
};
class DynamicsBundle final {
public:
  [[nodiscard]] static core::Result<DynamicsBundle> create(std::vector<SourceEntry> equations,
                                                           SymbolTable symbols,
                                                           shared::Traceability trace,
                                                           bool execute = false) {
    constexpr unsigned n = 2;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "Equation integration is not authorized");
    if (!detail::trace_valid(trace, n) || !detail::valid_symbols(symbols))
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid bundle evidence");
    constexpr std::array<unsigned, 8> objects{16, 17, 18, 19, 21, 22, 25, 26};
    for (const auto& e : equations) {
      if (std::none_of(objects.begin(), objects.end(),
                       [&](unsigned i) { return detail::source_pair(e, i, i - 1); }) ||
          !shared::symbols_bound(e, symbols))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown equation source or symbol");
      if (!shared::valid_source_entry(e, science_path) || !e.classification ||
          e.classification->empty())
        return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid equation carrier");
    }
    return DynamicsBundle(detail::metadata(n, "DynamicsBundle[OpaqueEquation]",
                                           {"types_initial_conditions_stochastic_details",
                                            "solver_and_discretization"},
                                           std::move(trace)),
                          std::move(equations), std::move(symbols));
  }
  [[nodiscard]] static constexpr std::string_view status() noexcept {
    return "unevaluated";
  }
  [[nodiscard]] std::span<const SourceEntry> equations() const& noexcept {
    return equations_;
  }
  std::span<const SourceEntry> equations() const&& = delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata() const& noexcept {
    return metadata_;
  }
  const shared::SourceRecordMetadata& metadata() const&& = delete;
  [[nodiscard]] const SymbolTable& symbols() const& noexcept {
    return symbols_;
  }
  const SymbolTable& symbols() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    return shared::detail::canonical_source_record(metadata_, equations_, symbols_);
  }
  [[nodiscard]] static core::Result<DynamicsBundle> from_wire(std::string_view bytes) {
    auto decoded = shared::detail::read_source_record(bytes, detail::feature_id(2));
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    return shared::detail::verify_roundtrip(
        create(std::move(record.entries), std::move(record.symbols), std::move(record.provenance)),
        bytes);
  }

private:
  DynamicsBundle(shared::SourceRecordMetadata m, std::vector<SourceEntry> e, SymbolTable s)
      : metadata_(std::move(m)), equations_(std::move(e)), symbols_(std::move(s)) {}
  shared::SourceRecordMetadata metadata_;
  std::vector<SourceEntry> equations_;
  SymbolTable symbols_;
};
// Source-defined labels and comparison notation, never evaluated.
struct ViabilityPredicateDefinition {
  std::string_view bound_id, comparison, expression;
};
inline constexpr std::array<ViabilityPredicateDefinition, 4> viability_predicates{
    {{"SYM-NMIN", ">=", R"(|\mathcal{A}(t)| \ge N_{\min})"},
     {"SYM-LAMBDAMIN", ">=", R"(\lambda_2(L(\mathcal{R}(t))) \ge \lambda_{\min})"},
     {"SYM-DELTAMAX",
      "<=", R"(\|\mathcal{V}_c(t) - \mathcal{V}_{\mathrm{core}}\| \le \Delta_{\max})"},
     {"SYM-MMAX", "<=",
      R"(\int_0^t \|\mathcal{N}(\tau) - \mathcal{N}_{\mathrm{essentiel}}\| d\tau \le M_{\max})"}}};
namespace detail {
inline bool bound_entry(const SourceEntry& entry, unsigned object, unsigned relation,
                        std::string_view carrier) {
  return source_pair(entry, object, relation) && shared::valid_source_entry(entry, science_path) &&
         entry.value.semantic_type_id == carrier;
}
// All storage and round-trip machinery is shared with the other Dynamics records.
class OpaqueDynamicsRecord {
public:
  [[nodiscard]] const shared::SourceRecordMetadata& metadata() const& noexcept {
    return metadata_;
  }
  const shared::SourceRecordMetadata& metadata() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    return shared::detail::canonical_source_record(metadata_, entries_, symbols_);
  }

protected:
  OpaqueDynamicsRecord(shared::SourceRecordMetadata m, std::vector<SourceEntry> e,
                       SymbolTable s = {})
      : metadata_(std::move(m)), entries_(std::move(e)), symbols_(std::move(s)) {}
  shared::SourceRecordMetadata metadata_;
  std::vector<SourceEntry> entries_;
  SymbolTable symbols_;
};
} // namespace detail
class UnevaluatedPredicateSet final : public detail::OpaqueDynamicsRecord {
public:
  [[nodiscard]] static core::Result<UnevaluatedPredicateSet> create(SourceEntry community_state,
                                                                    std::vector<SourceEntry> bounds,
                                                                    shared::Traceability trace,
                                                                    bool execute = false) {
    constexpr unsigned n = 1;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "Viability truth remains unresolved");
    if (!detail::source_pair(community_state, 12, 11))
      return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown Community state reference");
    if (!detail::bound_entry(community_state, 12, 11, "OpaqueCommunityState") ||
        !detail::trace_valid(trace, n) || bounds.size() != viability_predicates.size())
      return detail::error(n, "TYPE_SHAPE_MISMATCH",
                           "Expected Community state and exactly four bounds");
    std::vector<SourceEntry> ordered;
    ordered.reserve(5);
    ordered.push_back(std::move(community_state));
    for (const auto& def : viability_predicates) {
      auto i = std::find_if(bounds.begin(), bounds.end(),
                            [&](const auto& b) { return b.identity == def.bound_id; });
      if (i == bounds.end() || !detail::source_pair(*i, 15, 14))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown or absent viability bound");
      if (!detail::bound_entry(*i, 15, 14, "OpaqueScalar"))
        return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid bound carrier");
      ordered.push_back(std::move(*i));
    }
    return UnevaluatedPredicateSet(detail::metadata(n, "UnevaluatedPredicateSet",
                                                    {"UNRES-TIME", "UNRES-L", "UNRES-NORM",
                                                     "UNRES-MEMORY-NOTATION", "UNRES-OUTPUT"},
                                                    std::move(trace)),
                                   std::move(ordered));
  }
  [[nodiscard]] const SourceEntry& community_state() const& noexcept {
    return entries_[0];
  }
  const SourceEntry& community_state() const&& = delete;
  [[nodiscard]] std::span<const SourceEntry> bounds() const& noexcept {
    return std::span(entries_).subspan(1);
  }
  std::span<const SourceEntry> bounds() const&& = delete;
  [[nodiscard]] static core::Result<UnevaluatedPredicateSet> from_wire(std::string_view bytes) {
    auto decoded = shared::detail::read_source_record(bytes, detail::feature_id(1));
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    if (record.entries.size() != 5 || !record.symbols.empty())
      return core::invalid("Malformed viability record");
    auto state = std::move(record.entries.front());
    record.entries.erase(record.entries.begin());
    return shared::detail::verify_roundtrip(
        create(std::move(state), std::move(record.entries), std::move(record.provenance)), bytes);
  }

private:
  using OpaqueDynamicsRecord::OpaqueDynamicsRecord;
};
class UnevaluatedIntegralExpression final : public detail::OpaqueDynamicsRecord {
public:
  [[nodiscard]] static core::Result<UnevaluatedIntegralExpression>
  create(SourceEntry external_input, SourceEntry kernel, std::vector<SourceEntry> parameters,
         shared::Traceability trace, bool execute = false) {
    constexpr unsigned n = 4;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "Feedback integral evaluation is not authorized");
    if (!detail::source_pair(external_input, 23, 22) || !detail::source_pair(kernel, 24, 23))
      return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown signal or kernel source");
    if (!detail::bound_entry(external_input, 23, 22, "OpaqueSignal") ||
        !detail::bound_entry(kernel, 24, 23, "OpaqueKernel") || !detail::trace_valid(trace, n))
      return detail::error(n, "TYPE_SHAPE_MISMATCH",
                           "Invalid signal, kernel or provenance carrier");
    const std::array<std::string_view, 7> parameter_names{
        R"(\mathcal{R})", R"(\mathcal{P})", "M", "A_m", R"(\lambda_m)", R"(\omega_m)", R"(\phi_m)"};
    std::set<std::string> identities;
    for (const auto& p : parameters) {
      const auto pos = std::find(parameter_names.begin(), parameter_names.end(), p.identity);
      if (pos == parameter_names.end() ||
          (pos - parameter_names.begin() < 2 ? !detail::source_pair(p, 23, 22)
                                             : !detail::source_pair(p, 24, 23)))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER",
                             "Unknown feedback parameter reference");
      if (!shared::valid_source_entry(p, science_path) || !identities.insert(p.identity).second)
        return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid or duplicate parameter mapping");
    }
    std::vector<SourceEntry> entries;
    entries.reserve(2 + parameters.size());
    entries.push_back(std::move(external_input));
    entries.push_back(std::move(kernel));
    for (auto& p : parameters)
      entries.push_back(std::move(p));
    return UnevaluatedIntegralExpression(
        detail::metadata(n, "UnevaluatedIntegralExpression",
                         {"domains_and_convergence", "kernel_parameter_types"}, std::move(trace)),
        std::move(entries));
  }
  [[nodiscard]] static constexpr std::string_view integration_history() noexcept {
    return R"(\int_{-\infty}^t)";
  }
  [[nodiscard]] const SourceEntry& external_input() const& noexcept {
    return entries_[0];
  }
  const SourceEntry& external_input() const&& = delete;
  [[nodiscard]] const SourceEntry& kernel() const& noexcept {
    return entries_[1];
  }
  const SourceEntry& kernel() const&& = delete;
  [[nodiscard]] std::span<const SourceEntry> parameters() const& noexcept {
    return std::span(entries_).subspan(2);
  }
  std::span<const SourceEntry> parameters() const&& = delete;
  [[nodiscard]] static core::Result<UnevaluatedIntegralExpression>
  from_wire(std::string_view bytes) {
    auto decoded = shared::detail::read_source_record(bytes, detail::feature_id(4));
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    if (record.entries.size() < 2 || !record.symbols.empty())
      return core::invalid("Malformed feedback record");
    auto signal = std::move(record.entries[0]);
    auto kernel = std::move(record.entries[1]);
    record.entries.erase(record.entries.begin(), record.entries.begin() + 2);
    return shared::detail::verify_roundtrip(create(std::move(signal), std::move(kernel),
                                                   std::move(record.entries),
                                                   std::move(record.provenance)),
                                            bytes);
  }

private:
  using OpaqueDynamicsRecord::OpaqueDynamicsRecord;
};
class UnevaluatedOperatorApplication final : public detail::OpaqueDynamicsRecord {
public:
  [[nodiscard]] static core::Result<UnevaluatedOperatorApplication>
  create(SourceEntry operation, std::vector<SourceEntry> arguments, shared::Traceability trace,
         bool execute = false) {
    constexpr unsigned n = 5;
    if (execute)
      return detail::error(n, "UNRESOLVED_SCIENTIFIC_SEMANTICS",
                           "No interaction signature or execution authorized");
    const std::array<std::string_view, 6> names{
        R"(I_{\mathcal{M}\to\mathcal{C}})", R"(I_{\mathcal{D}\to\mathcal{C}})",
        R"(J_{\mathcal{M}\to\mathcal{C}})", R"(J_{\mathcal{D}\to\mathcal{C}})",
        R"(K_{\mathcal{M}\to\mathcal{C}})", R"(K_{\mathcal{D}\to\mathcal{C}})"};
    if (!detail::source_pair(operation, 14, 13) ||
        std::find(names.begin(), names.end(), operation.identity) == names.end())
      return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown interaction operator");
    if (!shared::valid_source_entry(operation, science_path) || !detail::trace_valid(trace, n))
      return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid interaction descriptor");
    for (const auto& a : arguments) {
      if (!detail::source_pair(a, 2, 1) && !detail::source_pair(a, 7, 6) &&
          !detail::source_pair(a, 12, 11))
        return detail::error(n, "UNKNOWN_SOURCE_IDENTIFIER", "Unknown opaque entity reference");
      if (!shared::valid_source_entry(a, science_path) ||
          a.value.semantic_type_id != "OpaqueEntityRef")
        return detail::error(n, "TYPE_SHAPE_MISMATCH", "Invalid entity reference carrier");
    }
    std::vector<SourceEntry> entries;
    entries.reserve(1 + arguments.size());
    entries.push_back(std::move(operation));
    for (auto& a : arguments)
      entries.push_back(std::move(a));
    return UnevaluatedOperatorApplication(
        detail::metadata(n, "UnevaluatedOperatorApplication",
                         {"operator_signatures_absent", "community_symbol_reconciliation"},
                         std::move(trace)),
        std::move(entries));
  }
  [[nodiscard]] const SourceEntry& operation() const& noexcept {
    return entries_[0];
  }
  const SourceEntry& operation() const&& = delete;
  [[nodiscard]] std::span<const SourceEntry> arguments() const& noexcept {
    return std::span(entries_).subspan(1);
  }
  std::span<const SourceEntry> arguments() const&& = delete;
  [[nodiscard]] static core::Result<UnevaluatedOperatorApplication>
  from_wire(std::string_view bytes) {
    auto decoded = shared::detail::read_source_record(bytes, detail::feature_id(5));
    if (!decoded)
      return *decoded.error_if();
    auto record = std::move(decoded).take_value();
    if (record.entries.empty() || !record.symbols.empty())
      return core::invalid("Malformed operator application");
    auto operation = std::move(record.entries.front());
    record.entries.erase(record.entries.begin());
    return shared::detail::verify_roundtrip(
        create(std::move(operation), std::move(record.entries), std::move(record.provenance)),
        bytes);
  }

private:
  using OpaqueDynamicsRecord::OpaqueDynamicsRecord;
};
} // namespace tllib::domains::dynamics
