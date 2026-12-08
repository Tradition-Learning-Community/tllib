#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::domains::invariants {
inline constexpr std::string_view feature_id = "TLC-FC-04-INVARIANTS-006",
                                  science_path = "maths/04-invariants/invariants.md";
struct CollectiveEthicsExpressionSymbols {
  shared::OpaqueValue value_space_symbol, metric_symbol, scalar_curvature_operator_symbol,
      dimension_symbol, differential_symbol, time_symbol, gradient_operator_symbol;
  [[nodiscard]] std::array<const shared::OpaqueValue*, 7> values() const noexcept {
    return {&value_space_symbol,      &metric_symbol,       &scalar_curvature_operator_symbol,
            &dimension_symbol,        &differential_symbol, &time_symbol,
            &gradient_operator_symbol};
  }
};
struct CollectiveEthicsEvidence {
  std::string feature_id, catalogue_status;
  std::vector<std::string> evidence_ids, assumption_refs;
  std::vector<shared::UnresolvedItem> unresolved_refs;
  shared::Traceability source_references;
  CollectiveEthicsExpressionSymbols symbols;
  std::vector<shared::OpaqueValue> opaque_values;
};
namespace detail {
inline std::array<std::vector<std::string>, 8> paths() {
  std::string id(feature_id);
  auto p = shared::detail::standard_paths("invariants", id, science_path,
                                          "ir/" + id + "/ir.prototype.json",
                                          "ir/" + id + "/test-plan.yaml");
  p[1].push_back("registry/math-contracts/" + id + "/traceability.yaml");
  for (auto s : {"module-specification.yaml", "implementation-tasks.yaml", "patterns.yaml"})
    p[7].push_back(std::string("registry/domain-finalization/invariants/") + s);
  return p;
}
inline std::vector<std::string> ids() {
  return {"TLC-SO-INVARIANTS-013", "TLC-SO-INVARIANTS-057", "TLC-SR-INVARIANTS-012",
          "TLC-SR-INVARIANTS-056"};
}
} // namespace detail
// Only this contract's three literal ASTs. No general symbolic algebra or evaluation.
struct EthicsNode {
  std::string kind;
  std::optional<shared::OpaqueValue> symbol;
  std::vector<EthicsNode> children;
  // All nodes instantiate the same cited, source-defined template. This is
  // separate from the caller-supplied opaque symbol's own provenance.
  [[nodiscard]] static shared::ScientificReference source_reference() {
    return {std::string(science_path),
            "TLC-SO-INVARIANTS-013",
            "Invariants de la Communauté",
            R"(Invariant éthique collectif $\mathcal{I}_{\mathrm{eth,c}}$)",
            "68a4d4c728bab655631543b3e1788d4f0da31e8e",
            shared::LineRange{114, 126}};
  }
  [[nodiscard]] static constexpr bool evaluated() noexcept {
    return false;
  }
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w("TLLIB-ETHICS-NODE");
    w.add(kind);
    w.optional(symbol ? std::optional<std::string>(symbol->canonical()) : std::nullopt);
    w.sequence(children);
    return std::move(w.data);
  }
};
class SymbolicCollectiveEthicsInvariant final {
public:
  [[nodiscard]] static core::Result<SymbolicCollectiveEthicsInvariant>
  construct_collective_ethics_invariant_expression(CollectiveEthicsEvidence e,
                                                   bool evaluate = false) {
    auto err = [](std::string c, std::string m,
                  core::ErrorCode kind = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(feature_id, std::move(c), std::move(m), kind);
    };
    if (evaluate)
      return err("ScientificEvaluationProhibited", "No scientific evaluation",
                 core::ErrorCode::unavailable_capability);
    for (auto* v : e.symbols.values())
      if (v->validate() || v->semantic_type_id != "OpaqueSymbolId" ||
          v->payload.find_first_not_of(" \t\r\n\f\v") == std::string::npos)
        return err("MissingRequiredSymbol", "Missing opaque symbol");
    if (e.feature_id != feature_id || e.evidence_ids != detail::ids() ||
        !shared::detail::trace_paths(e.source_references, detail::paths()))
      return err("MissingCollectiveEthicsEvidence", "Missing source evidence");
    if (e.catalogue_status != "deferred_for_targeted_extraction" || !e.unresolved_refs.empty() ||
        e.assumption_refs != std::vector<std::string>{"TLC-EA-INVARIANTS-006-001"} ||
        !shared::detail::opaque_valid(e.opaque_values))
      return err("PreservationViolation", "Catalogue or evidence changed");
    const auto& s = e.symbols;
    auto leaf = [](const shared::OpaqueValue& v) { return EthicsNode{"symbol", v, {}}; };
    auto node = [](std::string kind, std::vector<EthicsNode> children) {
      return EthicsNode{std::move(kind), {}, std::move(children)};
    };
    auto integral = node(
        "integral",
        {leaf(s.value_space_symbol),
         node("multiply",
              {node("apply", {leaf(s.scalar_curvature_operator_symbol), leaf(s.metric_symbol)}),
               node("sqrt", {node("det", {leaf(s.metric_symbol)})})}),
         node("differential", {leaf(s.dimension_symbol), leaf(s.differential_symbol)})});
    auto time =
        node("equals",
             {node("derivative", {node("collective_ethics_invariant", {}), leaf(s.time_symbol)}),
              node("zero", {})});
    auto gradient = node("equals", {node("apply", {leaf(s.gradient_operator_symbol),
                                                   node("collective_ethics_invariant", {})}),
                                    node("zero", {})});
    return SymbolicCollectiveEthicsInvariant(
        std::move(e), {std::move(integral), std::move(time), std::move(gradient)});
  }
  [[nodiscard]] const CollectiveEthicsEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const CollectiveEthicsEvidence& evidence() const&& = delete;
  [[nodiscard]] const std::array<EthicsNode, 3>& roots() const& noexcept {
    return roots_;
  }
  const std::array<EthicsNode, 3>& roots() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(feature_id);
    w.add(evidence_.catalogue_status);
    shared::detail::write_strings(w, evidence_.evidence_ids);
    shared::detail::write_strings(w, evidence_.assumption_refs);
    w.add(evidence_.source_references.canonical());
    for (auto* v : evidence_.symbols.values())
      w.add(v->canonical());
    w.sequence(evidence_.opaque_values);
    for (const auto& root : roots_)
      w.add(root.canonical());
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<SymbolicCollectiveEthicsInvariant>
  from_wire(std::string_view bytes) {
    auto d = shared::wire::decode(bytes, feature_id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    CollectiveEthicsEvidence e;
    e.feature_id = feature_id;
    if (!r.string(e.catalogue_status) || !r.strings(e.evidence_ids) ||
        !r.strings(e.assumption_refs) || !r.trace(e.source_references))
      return core::invalid("Invalid invariant evidence");
    auto& s = e.symbols;
    for (auto* p : {&s.value_space_symbol, &s.metric_symbol, &s.scalar_curvature_operator_symbol,
                    &s.dimension_symbol, &s.differential_symbol, &s.time_symbol,
                    &s.gradient_operator_symbol}) {
      std::string b;
      if (!r.string(b))
        return core::invalid("Missing symbol");
      auto v = shared::wire::read_opaque(b);
      if (!v)
        return *v.error_if();
      *p = std::move(v).take_value();
    }
    if (!r.sequence(e.opaque_values, shared::wire::read_opaque))
      return core::invalid("Invalid opaque values");
    return shared::detail::verify_roundtrip(
        construct_collective_ethics_invariant_expression(std::move(e)), bytes);
  }

private:
  SymbolicCollectiveEthicsInvariant(CollectiveEthicsEvidence e, std::array<EthicsNode, 3> roots)
      : evidence_(std::move(e)), roots_(std::move(roots)) {}
  CollectiveEthicsEvidence evidence_;
  std::array<EthicsNode, 3> roots_;
};
} // namespace tllib::domains::invariants
