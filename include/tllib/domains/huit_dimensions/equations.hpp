#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::domains::huit_dimensions {
inline constexpr std::string_view feature_id = "TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006",
                                  science_path =
                                      "maths/03-huit-dimensions-de-tl/huit-dimensions-de-tl.md";
namespace detail {
inline std::array<std::vector<std::string>, 8> paths() {
  std::string id(feature_id);
  auto p = shared::detail::standard_paths("huit-dimensions", id, science_path,
                                          "ir/" + id + "/ir.prototype.json",
                                          "ir/" + id + "/test-plan.yaml");
  p[7].push_back("registry/domain-finalization/huit-dimensions/module-specification.yaml");
  p[7].push_back("registry/domain-finalization/huit-dimensions/implementation-tasks.yaml");
  return p;
}
inline std::vector<std::string> unresolved_ids() {
  std::vector<std::string> v;
  for (auto s :
       {"TYPE", "SIGNATURE", "UNITS", "ORDER", "AGGREGATION", "NUMERICS", "ORACLE", "BOUNDARY"})
    v.emplace_back(std::string("TLC-UNRES-HUIT-006-") + s);
  return v;
}
inline shared::ScientificReference reference(bool principle) {
  return {std::string(science_path),
          principle ? "TLC-SO-HUIT-DIMENSIONS-DE-TL-068" : "TLC-SO-HUIT-DIMENSIONS-DE-TL-084",
          principle ? "Les Principes (Principles)" : "Les Vertus (Virtues)",
          principle ? "Dynamique Principe‑Message" : "Doctrine du juste milieu",
          "68a4d4c728bab655631543b3e1788d4f0da31e8e",
          principle ? shared::LineRange{79, 81} : shared::LineRange{133, 135}};
}
} // namespace detail
struct EquationEvidence {
  std::map<std::string, shared::OpaqueValue> equations;
  shared::Traceability traceability;
  std::vector<shared::UnresolvedItem> unresolved_refs;
  std::vector<std::string> assumption_refs;
};
class SymbolicEquationSet final {
public:
  [[nodiscard]] static core::Result<SymbolicEquationSet>
  bind_symbolic_equation_definitions(EquationEvidence e, bool evaluate = false,
                                     bool invent_semantics = false) {
    auto err = [](std::string c, std::string m,
                  core::ErrorCode kind = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(feature_id, "FAIL_HUIT_006_" + std::move(c), std::move(m),
                                         kind);
    };
    if (invent_semantics)
      return err("SCIENTIFIC_INVENTION", "Unspecified semantics",
                 core::ErrorCode::unavailable_capability);
    if (evaluate)
      return err("OPERATION", "Scientific evaluation not authorized",
                 core::ErrorCode::unavailable_capability);
    auto a = e.equations.find("principle_message_equation"),
         b = e.equations.find("just_mean_equation");
    if (e.equations.size() != 2 || a == e.equations.end() || b == e.equations.end() ||
        !shared::detail::trace_paths(e.traceability, detail::paths()) ||
        !shared::detail::unresolved_ids(e.unresolved_refs, detail::unresolved_ids()) ||
        e.assumption_refs != std::vector<std::string>{"TLC-EA-HUIT-006-001"})
      return err("MISSING_TRACE", "Incomplete equation evidence");
    if (a->second.source_reference.object_id == b->second.source_reference.object_id)
      return err("OPERATION", "Aliased scientific identities");
    if (a->second.semantic_type_id != "OpaqueLimitEquation" ||
        b->second.semantic_type_id != "OpaqueArgminEquation")
      return err("SCIENTIFIC_INVENTION", "Unexpected equation semantic type");
    if (a->second.validate() || b->second.validate() ||
        a->second.source_reference != detail::reference(true) ||
        b->second.source_reference != detail::reference(false))
      return err("MISSING_TRACE", "Missing exact equation source");
    return SymbolicEquationSet(std::move(e));
  }
  [[nodiscard]] const EquationEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const EquationEvidence& evidence() const&& = delete;
  [[nodiscard]] static constexpr std::string_view scientific_evaluation() noexcept {
    return "not_performed";
  }
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(feature_id);
    w.add("SymbolicEquationSet");
    w.add(evidence_.equations.size());
    for (const auto& [role, v] : evidence_.equations) {
      w.add(role);
      w.add(v.canonical());
    }
    w.add(evidence_.traceability.canonical());
    w.sequence(evidence_.unresolved_refs);
    shared::detail::write_strings(w, evidence_.assumption_refs);
    w.add(scientific_evaluation());
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<SymbolicEquationSet> from_wire(std::string_view bytes) {
    auto d = shared::wire::decode(bytes, feature_id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    EquationEvidence e;
    std::string type, status;
    std::size_t n = 0;
    if (!r.string(type) || !r.count(n) || n != 2)
      return core::invalid("Invalid equation set");
    for (std::size_t i = 0; i < n; ++i) {
      std::string role, value;
      if (!r.string(role) || !r.string(value))
        return core::invalid("Invalid equation");
      auto v = shared::wire::read_opaque(value);
      if (!v || !e.equations.emplace(std::move(role), std::move(v).take_value()).second)
        return core::invalid("Invalid or repeated role");
    }
    if (!r.trace(e.traceability) || !r.sequence(e.unresolved_refs, shared::wire::read_unresolved) ||
        !r.strings(e.assumption_refs) || !r.string(status) || !r.done())
      return core::invalid("Invalid equation evidence");
    return shared::detail::verify_roundtrip(bind_symbolic_equation_definitions(std::move(e)),
                                            bytes);
  }

private:
  explicit SymbolicEquationSet(EquationEvidence e) : evidence_(std::move(e)) {}
  EquationEvidence evidence_;
};
} // namespace tllib::domains::huit_dimensions
