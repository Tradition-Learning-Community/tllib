#pragma once
#include <tllib/shared/ordered_object_evidence.hpp>
namespace tllib::domains::capacities {
inline constexpr std::string_view science_path = "maths/11-capacities/capacities.md";
struct CapacityDynamicsEvidence {
  std::string feature_id;
  std::vector<shared::OpaqueObjectEvidence> objects;
  std::string decision_blocker;
  shared::Traceability traceability;
};
namespace detail {
inline std::string feature(unsigned n) {
  return shared::detail::padded_id("TLC-FC-11-CAPACITIES-", n);
}
inline auto paths(unsigned n) {
  auto id = feature(n);
  auto p = shared::detail::standard_paths("capacities", id, science_path,
                                          "registry/ir/" + id + "/ir.yaml",
                                          "registry/test-plans/" + id + "/test-plan.yaml");
  p[7].push_back("registry/domain-finalization/capacities/module-specification.yaml");
  p[7].push_back("registry/domain-finalization/capacities/patterns.yaml");
  return p;
}
inline std::vector<shared::ScientificReference> references(unsigned n) {
  struct L {
    unsigned id, start, end;
    const char* section;
  };
  std::vector<L> locations =
      n == 5
          ? std::vector<L>{{66, 86, 88, "Potentiel et capacités latentes"},
                           {67, 93, 95, "Potentiel et capacités latentes"},
                           {69, 111, 113, "Transmission et activation des Capacités"},
                           {70, 117, 119, "Transmission et activation des Capacités"},
                           {87, 158, 160, "Dynamique temporelle et développementale"},
                           {97, 224, 226,
                            "Interaction avec la communauté et capacités collectives"}}
          : std::vector<L>{{89, 171, 173, "Dynamique temporelle et développementale"},
                           {92, 191, 193, "Dimensions éthiques, motivationnelles et cognitives"}};
  std::vector<shared::ScientificReference> out;
  for (auto l : locations)
    out.push_back({std::string(science_path),
                   shared::detail::padded_id("TLC-SO-CAPACITIES-", l.id),
                   l.section,
                   {},
                   "68a4d4c728bab655631543b3e1788d4f0da31e8e",
                   shared::LineRange{l.start, l.end}});
  return out;
}
} // namespace detail
class CapacityDynamicsDescriptor final {
public:
  [[nodiscard]] static core::Result<CapacityDynamicsDescriptor>
  build_unevaluated_capacity_dynamics_ast(CapacityDynamicsEvidence e, bool execute = false,
                                          bool resolve = false) {
    return create(5, std::move(e), execute, resolve);
  }
  [[nodiscard]] static core::Result<CapacityDynamicsDescriptor>
  construct_context_and_motivation_dynamics_ast(CapacityDynamicsEvidence e, bool execute = false) {
    return create(6, std::move(e), execute, false);
  }
  [[nodiscard]] std::string_view artifact_kind() const noexcept {
    return n_ == 5 ? "CapacityPrototypeDescriptor" : "CapacityDynamicsAstBundle";
  }
  [[nodiscard]] static constexpr bool structurally_valid() noexcept {
    return true;
  }
  [[nodiscard]] const CapacityDynamicsEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const CapacityDynamicsEvidence& evidence() const&& = delete;
  [[nodiscard]] std::vector<std::string> unresolved() const {
    return n_ == 6 ? std::vector<std::string>{"scientific decision required"}
                   : std::vector<std::string>{};
  }
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(evidence_.feature_id);
    w.add(artifact_kind());
    w.sequence(evidence_.objects);
    w.add(evidence_.decision_blocker);
    w.add(evidence_.traceability.canonical());
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<CapacityDynamicsDescriptor> from_wire(std::string_view bytes,
                                                                          unsigned n) {
    auto id = detail::feature(n);
    auto d = shared::wire::decode(bytes, id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    CapacityDynamicsEvidence e;
    e.feature_id = id;
    std::string kind;
    if (!r.string(kind) || !r.sequence(e.objects, shared::detail::read_object_evidence) ||
        !r.string(e.decision_blocker) || !r.trace(e.traceability) || !r.done())
      return core::invalid("Malformed Capacity dynamics descriptor");
    return shared::detail::verify_roundtrip(create(n, std::move(e), false, false), bytes);
  }

private:
  CapacityDynamicsDescriptor(unsigned n, CapacityDynamicsEvidence e)
      : n_(n), evidence_(std::move(e)) {}
  static core::Result<CapacityDynamicsDescriptor> create(unsigned n, CapacityDynamicsEvidence e,
                                                         bool execute, bool resolve) {
    auto id = detail::feature(n);
    auto err = [&](std::string c, std::string m,
                   core::ErrorCode k = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(id, std::move(c), std::move(m), k);
    };
    if ((n != 5 && n != 6) || e.feature_id != id)
      return err("UnknownFeatureId", "Wrong feature id");
    if (execute)
      return err("ScientificEvaluationRequested", "Dynamics execution unavailable",
                 core::ErrorCode::unavailable_capability);
    if (resolve)
      return err("BlockedScientificDecision", "Science remains unresolved",
                 core::ErrorCode::unavailable_capability);
    auto objects =
        shared::detail::order_objects(id, std::move(e.objects), detail::references(n), n == 6);
    if (!objects)
      return *objects.error_if();
    e.objects = std::move(objects).take_value();
    if (!shared::detail::trace_paths(e.traceability, detail::paths(n)))
      return err("MissingSourceReference", "Incomplete traceability");
    if (n == 6) {
      for (const auto& o : e.objects)
        if (o.symbols.empty())
          return err("MissingSymbolTableEntry", "Missing explicit symbol table entry");
      if (e.decision_blocker != "scientific decision required")
        return err("MissingDecisionBlocker", "Blocker must remain exact");
    } else if (!e.decision_blocker.empty())
      return err("BlockedScientificDecision", "Unexpected decision completion");
    return CapacityDynamicsDescriptor(n, std::move(e));
  }
  unsigned n_;
  CapacityDynamicsEvidence evidence_;
};
} // namespace tllib::domains::capacities
