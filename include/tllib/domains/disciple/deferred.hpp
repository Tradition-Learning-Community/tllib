#pragma once
#include <tllib/shared/preserved_evidence.hpp>

namespace tllib::domains::disciple {
inline constexpr std::string_view science_path = "maths/01-disciple/disciple.md";
inline constexpr std::string_view source_commit = "68a4d4c728bab655631543b3e1788d4f0da31e8e";
struct DeferredEvidence {
  std::string feature_id;
  std::vector<shared::ScientificReference> references;
  std::vector<shared::OpaqueValue> opaque_inputs;
  shared::UnresolvedItem unresolved;
  shared::Traceability traceability;
};
namespace detail {
inline std::string feature(unsigned n) {
  return shared::detail::padded_id("TLC-FC-01-DISCIPLE-", n);
}
inline std::array<std::vector<std::string>, 8> paths(unsigned n) {
  auto id = feature(n);
  return shared::detail::standard_paths("disciple", id, science_path,
                                        "ir/" + id + "/ir.candidate.json",
                                        "registry/test-plans/" + id + "/test-plan.yaml");
}
struct SourceLocation {
  unsigned object, relation, first, last;
  std::string_view section, subsection;
};
// Literal source locations from the selected candidate IR, not inferred equations.
inline std::vector<SourceLocation> locations(unsigned n) {
  constexpr std::string_view structure = "Structure interne du Disciple (8‑uplet)",
                             dynamics = "Équations dynamiques du Disciple",
                             limits = "Limites et capacités du Disciple";
  switch (n) {
  case 3:
    return {{37, 36, 81, 83, structure, R"(Générateur d’identité émergente $\mathcal{G}$)"},
            {53, 52, 162, 164, dynamics, "Dynamique de génération d’identité"},
            {54, 53, 170, 172, dynamics, "Évolution de la réceptivité"},
            {60, 59, 198, 200, limits, "Bornes supérieures de transformation"}};
  case 4:
    return {{52, 51, 152, 158, dynamics, R"(Évolution par trajectoire $\mathcal{T}$)"}};
  case 5:
    return {{31, 30, 17, 19, structure, ""},
            {34, 33, 50, 52, structure, R"(Système de réceptivité adaptative $\mathcal{R}$)"},
            {35, 34, 61, 63, structure, R"(Système de trajectoire dynamique $\mathcal{T}$)"},
            {36, 35, 73, 75, structure, R"(Processeur de feedback intégré $\mathcal{F}$)"},
            {39, 38, 102, 104, structure, R"(Contrôleur de cohérence interne $\mathcal{C}$)"},
            {55, 54, 176, 178, dynamics, "Traitement du feedback"},
            {56, 55, 185, 187, limits, "Horizon d’apprentissage"}};
  case 8:
    return {{10, 9, 91, 92, structure, R"(Opérateur d’actualisation progressive $\mathcal{A}$)"},
            {38, 37, 94, 96, structure, R"(Opérateur d’actualisation progressive $\mathcal{A}$)"}};
  default:
    return {};
  }
}
inline std::vector<shared::ScientificReference> references(unsigned n) {
  std::vector<shared::ScientificReference> r;
  for (const auto& l : locations(n))
    r.push_back({std::string(science_path), shared::detail::padded_id("TLC-SO-DISCIPLE-", l.object),
                 std::string(l.section),
                 l.subsection.empty() ? std::nullopt : std::optional<std::string>(l.subsection),
                 std::string(source_commit), shared::LineRange{l.first, l.last}});
  return r;
}
inline std::string unresolved_id(unsigned n) {
  switch (n) {
  case 3:
  case 5:
    return "source_operation:" + feature(n) + "-OP-UNRESOLVED";
  case 4:
    return "local_scientific_blocker:" + feature(n);
  case 8:
    return "operator_execution_semantics_not_selected";
  default:
    return {};
  }
}
} // namespace detail
class DeferredScientificOperation final {
public:
  [[nodiscard]] static core::Result<DeferredScientificOperation>
  prepare_deferred_dynamics(DeferredEvidence e, bool execute = false) {
    return create(3, std::move(e), execute);
  }
  [[nodiscard]] static core::Result<DeferredScientificOperation>
  describe_blocked_dynamics(DeferredEvidence e, bool execute = false) {
    return create(4, std::move(e), execute);
  }
  [[nodiscard]] static core::Result<DeferredScientificOperation>
  prepare_deferred_equation(DeferredEvidence e, bool execute = false) {
    return create(5, std::move(e), execute);
  }
  [[nodiscard]] static core::Result<DeferredScientificOperation>
  describe_structural_operator(DeferredEvidence e, bool execute = false) {
    return create(8, std::move(e), execute);
  }
  [[nodiscard]] static constexpr bool executable() noexcept {
    return false;
  }
  [[nodiscard]] const DeferredEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const DeferredEvidence& evidence() const&& = delete;
  [[nodiscard]] std::string_view representation() const noexcept {
    switch (n_) {
    case 4:
      return "blocked_structural_descriptor";
    case 8:
      return "structural_operator_descriptor";
    default:
      return "deferred_computational_operation";
    }
  }
  [[nodiscard]] std::string operation_id() const {
    return n_ == 3 || n_ == 5 ? evidence_.feature_id + "-OP-UNRESOLVED" : std::string{};
  }
  [[nodiscard]] std::string_view operation_status() const noexcept {
    return "unresolved";
  }
  [[nodiscard]] std::string_view behavior() const noexcept {
    if (n_ == 3)
      return "Evaluate the evolution laws expressed by the cited differential or stochastic "
             "equations.";
    if (n_ == 5)
      return "Evaluate the transformations expressed by the cited equations once their "
             "mathematical contract is selected.";
    return {};
  }
  [[nodiscard]] std::vector<std::string> source_relations() const {
    std::vector<std::string> r;
    for (const auto& l : detail::locations(n_))
      r.push_back(shared::detail::padded_id("TLC-SR-DISCIPLE-", l.relation));
    return r;
  }
  [[nodiscard]] std::vector<std::string> dependencies() const {
    if (n_ == 4)
      return {"TLC-FC-01-DISCIPLE-009", "TLC-DDEP-DISCIPLE-MASTER-002"};
    return {"TLC-FC-01-DISCIPLE-009"};
  }
  [[nodiscard]] std::string_view master_dependency_scope() const noexcept {
    return n_ == 4 ? "symbol_only;blocks_execution_only" : "";
  }
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(evidence_.feature_id);
    w.add(representation());
    w.add(operation_id());
    w.add(operation_status());
    w.add(behavior());
    w.sequence(evidence_.references);
    w.sequence(evidence_.opaque_inputs);
    w.add(evidence_.unresolved.canonical());
    w.add(evidence_.traceability.canonical());
    shared::detail::write_strings(w, source_relations());
    shared::detail::write_strings(w, dependencies());
    w.add(master_dependency_scope());
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<DeferredScientificOperation> from_wire(std::string_view bytes,
                                                                           unsigned n) {
    auto id = detail::feature(n);
    auto d = shared::wire::decode(bytes, id);
    if (!d)
      return *d.error_if();
    auto& f = *d.value_if();
    if (f.size() < 8)
      return core::invalid("Truncated deferred operation");
    shared::detail::EvidenceReader reader{f, 7};
    DeferredEvidence e;
    e.feature_id = id;
    if (!reader.sequence(e.references, shared::wire::read_reference) ||
        !reader.sequence(e.opaque_inputs, shared::wire::read_opaque) || reader.pos >= f.size())
      return core::invalid("Invalid deferred evidence");
    auto u = shared::wire::read_unresolved(f[reader.pos++]);
    if (!u || !reader.trace(e.traceability))
      return core::invalid("Invalid deferred reservation");
    e.unresolved = std::move(u).take_value();
    return shared::detail::verify_roundtrip(create(n, std::move(e), false), bytes);
  }

private:
  DeferredScientificOperation(unsigned n, DeferredEvidence e) : n_(n), evidence_(std::move(e)) {}
  static core::Result<DeferredScientificOperation> create(unsigned n, DeferredEvidence e,
                                                          bool execute) {
    auto id = detail::feature(n);
    auto err = [&](std::string code, std::string message,
                   core::ErrorCode kind = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(id, "DISCIPLE_" + std::move(code), std::move(message),
                                         kind);
    };
    if (detail::locations(n).empty() || e.feature_id != id)
      return err("INVALID_FEATURE_ID", "Unexpected feature identity");
    if (execute)
      return err(n == 4 ? "UNRESOLVED_SEMANTICS" : "UNRESOLVED_OPERATION",
                 "Scientific execution not authorized", core::ErrorCode::unavailable_capability);
    if (!shared::detail::trace_paths(e.traceability, detail::paths(n)) || e.references.empty())
      return err("MISSING_SOURCE_ARTIFACT", "Incomplete provenance");
    if (e.references != detail::references(n) || e.unresolved.validate() ||
        e.unresolved.unresolved_id != detail::unresolved_id(n) ||
        e.unresolved.status != shared::UnresolvedStatus::preserved_unresolved ||
        !shared::detail::opaque_valid(e.opaque_inputs) ||
        ((n == 4 || n == 8) && e.opaque_inputs.size() > 1))
      return err("SOURCE_REFERENCE_MISMATCH", "Source evidence mismatch");
    return DeferredScientificOperation(n, std::move(e));
  }
  unsigned n_;
  DeferredEvidence evidence_;
};
} // namespace tllib::domains::disciple
