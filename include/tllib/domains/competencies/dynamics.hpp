#pragma once
#include <tllib/shared/ordered_object_evidence.hpp>
namespace tllib::domains::competencies {
inline constexpr std::string_view science_path = "maths/12-competencies/competencies.md";
struct CompetencyDynamicsEvidence {
  std::string feature_id, request_mode;
  std::vector<shared::OpaqueObjectEvidence> objects;
  shared::Traceability traceability;
  std::vector<shared::UnresolvedItem> unresolved;
  std::vector<shared::OpaqueValue> reservations;
};
namespace detail {
inline std::string feature(unsigned n) {
  return shared::detail::padded_id("TLC-FC-12-COMPETENCIES-", n);
}
inline auto paths(unsigned n) {
  auto id = feature(n);
  return shared::detail::standard_paths("competencies", id, science_path,
                                        "registry/ir/" + id + "/ir.yaml",
                                        "registry/test-plans/" + id + "/test-plan.yaml");
}
inline std::vector<shared::ScientificReference> references(unsigned n) {
  struct L {
    unsigned id, start, end;
    const char* section;
    const char* subsection;
  };
  std::vector<L> ls =
      n == 4 ? std::vector<L>{{66, 82, 84, "Transformation de la capacité à la compétence",
                               "Pratique et application"},
                              {96, 166, 168, "Dynamique temporelle et évolution",
                               "Acquisition à court terme"},
                              {97, 172, 174, "Dynamique temporelle et évolution",
                               "Développement à long terme"},
                              {98, 179, 181, "Dynamique temporelle et évolution",
                               "Adaptation à des situations nouvelles"},
                              {114, 298, 304, "Formalisation mathématique avancée",
                               "Systèmes dynamiques"}}
             : std::vector<L>{{72, 109, 111, "Transmission et modalités d’apprentissage",
                               "Instruction directe et mentorat"},
                              {101, 200, 202, "Dimensions éthiques, motivationnelles et cognitives",
                               "Moteurs motivationnels et engagement"},
                              {106, 235, 237,
                               "Interaction avec la communauté et compétences collectives",
                               "Boucles de rétroaction dans l’apprentissage collectif"}};
  std::vector<shared::ScientificReference> out;
  for (auto l : ls)
    out.push_back({std::string(science_path),
                   shared::detail::padded_id("TLC-SO-COMPETENCIES-", l.id), l.section, l.subsection,
                   "aef09e74f85b5f0c930d5940f1753536af61686f", shared::LineRange{l.start, l.end}});
  return out;
}
} // namespace detail
class CompetenciesCanonicalDescriptor final {
public:
  [[nodiscard]] static core::Result<CompetenciesCanonicalDescriptor>
  build_004(CompetencyDynamicsEvidence e, bool resolve_dependency = false) {
    return create(4, std::move(e), resolve_dependency);
  }
  [[nodiscard]] static core::Result<CompetenciesCanonicalDescriptor>
  build_005(CompetencyDynamicsEvidence e, bool resolve_blocker = false) {
    return create(5, std::move(e), resolve_blocker);
  }
  [[nodiscard]] static constexpr std::string_view category() noexcept {
    return "evolution_dynamics";
  }
  [[nodiscard]] std::string_view boundary_label() const noexcept {
    return n_ == 4 ? "admissible" : "blocked_locally";
  }
  [[nodiscard]] std::string_view dependency_status() const noexcept {
    return n_ == 4
               ? "capacities:scientific_documentary:external_unreconciled:runtime_required_false"
               : "";
  }
  [[nodiscard]] static constexpr std::string_view structural_status() noexcept {
    return "structurally_valid";
  }
  [[nodiscard]] const CompetencyDynamicsEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const CompetencyDynamicsEvidence& evidence() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(evidence_.feature_id);
    w.add(category());
    w.add(boundary_label());
    w.add(dependency_status());
    w.sequence(evidence_.objects);
    w.add(evidence_.traceability.canonical());
    w.sequence(evidence_.unresolved);
    w.sequence(evidence_.reservations);
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<CompetenciesCanonicalDescriptor>
  from_wire(std::string_view bytes, unsigned n) {
    auto id = detail::feature(n);
    auto d = shared::wire::decode(bytes, id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    CompetencyDynamicsEvidence e;
    e.feature_id = id;
    e.request_mode = "structural_descriptor_only";
    std::string cat, bound, dep;
    if (!r.string(cat) || !r.string(bound) || !r.string(dep) ||
        !r.sequence(e.objects, shared::detail::read_object_evidence) || !r.trace(e.traceability) ||
        !r.sequence(e.unresolved, shared::wire::read_unresolved) ||
        !r.sequence(e.reservations, shared::wire::read_opaque) || !r.done())
      return core::invalid("Malformed competency descriptor");
    return shared::detail::verify_roundtrip(create(n, std::move(e), false), bytes);
  }

private:
  CompetenciesCanonicalDescriptor(unsigned n, CompetencyDynamicsEvidence e)
      : n_(n), evidence_(std::move(e)) {}
  static core::Result<CompetenciesCanonicalDescriptor>
  create(unsigned n, CompetencyDynamicsEvidence e, bool resolve) {
    auto id = detail::feature(n);
    auto err = [&](std::string c, std::string m,
                   core::ErrorCode k = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(id, std::move(c), std::move(m), k);
    };
    if ((n != 4 && n != 5) || e.feature_id != id)
      return err("UnknownFeatureId", "Wrong feature identity");
    if (resolve)
      return err("BlockedScientificDecision", "No scientific completion",
                 core::ErrorCode::unavailable_capability);
    if (e.request_mode != "structural_descriptor_only")
      return err("ScientificEvaluationRequested", "Scientific evaluation unavailable",
                 core::ErrorCode::unavailable_capability);
    auto refs = detail::references(n);
    for (const auto& e0 : e.objects)
      if (std::none_of(refs.begin(), refs.end(),
                       [&](const auto& r) { return r.object_id == e0.object_id; }))
        return err("UnexpectedCoveredObject", "Unexpected object");
    auto ordered = shared::detail::order_objects(id, std::move(e.objects), refs, false);
    if (!ordered)
      return *ordered.error_if();
    e.objects = std::move(ordered).take_value();
    if (!shared::detail::trace_paths(e.traceability, detail::paths(n)) ||
        !shared::detail::opaque_valid(e.reservations))
      return err("MissingSourceReference", "Incomplete source reference");
    for (const auto& u : e.unresolved)
      if (u.validate() || u.status != shared::UnresolvedStatus::preserved_unresolved)
        return err("BlockedScientificDecision", "Unresolved semantics must be retained");
    return CompetenciesCanonicalDescriptor(n, std::move(e));
  }
  unsigned n_;
  CompetencyDynamicsEvidence evidence_;
};
} // namespace tllib::domains::competencies
