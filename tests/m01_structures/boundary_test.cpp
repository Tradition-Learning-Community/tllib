#ifdef TLLIB_EVIDENCE_COMMIT
#include "../acceptance_evidence.hpp"
#endif
#include "pinned_artifacts.hpp"
#include <cassert>
#include <tllib/domains/capacities/dynamics.hpp>
#include <tllib/domains/competencies/dynamics.hpp>
#include <tllib/domains/expansion/structural.hpp>
#include <tllib/domains/generational_propagation/structural.hpp>
#include <tllib/domains/virtues/developmental_rhs.hpp>
using namespace tllib;
namespace v = domains::virtues;
namespace c = domains::capacities;
namespace k = domains::competencies;
namespace g = domains::generational_propagation;
namespace x = domains::expansion;
shared::ScientificReference ref(std::string p) {
  return {std::move(p), {}, {}, {}, {}, {}};
}
shared::Traceability trace(const std::array<std::vector<std::string>, 8>& p) {
  shared::Traceability t;
  for (std::size_t i = 0; i < p.size(); ++i)
    for (const auto& s : p[i])
      t.categories[i].push_back(ref(s));
  return t;
}
shared::OpaqueValue opaque(shared::ScientificReference r,
                           std::string p = std::string("opaque\0value", 12)) {
  return {"OpaqueScientificObject", std::move(p), std::move(r), {}};
}
std::vector<shared::OpaqueObjectEvidence>
objects(const std::vector<shared::ScientificReference>& refs) {
  std::vector<shared::OpaqueObjectEvidence> o;
  for (const auto& r : refs)
    o.push_back({*r.object_id, opaque(r), {opaque(r, "symbol")}});
  return o;
}
template <class R> void code(const core::Result<R>& r, std::string_view expected) {
  assert(!r && r.error_if()->stable_code == expected);
}
void evidence(std::string_view testcase, std::initializer_list<std::string_view> ids) {
#ifdef TLLIB_EVIDENCE_COMMIT
  for (auto id : ids)
    tllib::test::emit_acceptance(id, testcase);
#else
  (void)testcase;
  (void)ids;
#endif
}
void virtues() {
  using R = v::DevelopmentalDynamicsRhs;
  auto a = ref(std::string(v::science_path));
  a.object_id = "TLC-SO-VIRTUES-196";
  a.line_range = shared::LineRange{261, 263};
  auto b = a;
  b.object_id = "TLC-SO-VIRTUES-199";
  b.line_range = shared::LineRange{289, 291};
  // Opaque bundle is caller data, including unknown symbols and an empty parameter slot.
  constexpr char artifact[] = "rhs_a\0rhs_b\0unknown_symbol\0parameters=[]";
  v::DevelopmentalEvidence e{std::string(v::feature_id),
                             opaque(a, std::string(artifact, sizeof(artifact) - 1)),
                             {a, b},
                             {},
                             {opaque(b)},
                             {opaque(a)}};
  auto r = R::package_developmental_dynamics_rhs(e);
  assert(r && r.value_if()->accepted());
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes) &&
         R::package_developmental_dynamics_rhs(e).value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1)));
  assert(r.value_if()->evidence().artifact.canonical() == e.artifact.canonical());
  assert(r.value_if()->evidence().provenance == e.provenance);
  assert(r.value_if()->evidence().reservations[0].canonical() == e.reservations[0].canonical());
  assert(r.value_if()->evidence().assumptions[0].canonical() == e.assumptions[0].canonical());
  auto repeated_refs = e;
  repeated_refs.provenance = {b, a, b};
  auto repeated = R::package_developmental_dynamics_rhs(repeated_refs);
  assert(repeated && repeated.value_if()->evidence().provenance == repeated_refs.provenance);
  assert(repeated.value_if()->evidence().artifact.canonical() == e.artifact.canonical());
  assert(R::from_wire(repeated.value_if()->canonical()));
  auto bad = e;
  bad.feature_id = "wrong";
  code(R::package_developmental_dynamics_rhs(bad), "VIRTUES_INVALID_FEATURE_ID");
  bad = e;
  bad.provenance.pop_back();
  code(R::package_developmental_dynamics_rhs(bad), "VIRTUES_MISSING_PROVENANCE");
  code(R::package_developmental_dynamics_rhs(e, true),
       "VIRTUES_UNSUPPORTED_SCIENTIFIC_COMPLETION_REQUEST");
  evidence("m01_virtues_5", {"VIRTUES-005-A01", "VIRTUES-005-A02", "VIRTUES-005-A03",
                             "VIRTUES-005-A04", "VIRTUES-005-A05", "VIRTUES-005-A06"});
}
void capacities(unsigned n) {
  using R = c::CapacityDynamicsDescriptor;
  c::CapacityDynamicsEvidence e{c::detail::feature(n), objects(c::detail::references(n)),
                                n == 6 ? "scientific decision required" : "",
                                trace(c::detail::paths(n))};
  auto call = [&](c::CapacityDynamicsEvidence z, bool execute = false) {
    return n == 5 ? R::build_unevaluated_capacity_dynamics_ast(std::move(z), execute)
                  : R::construct_context_and_motivation_dynamics_ast(std::move(z), execute);
  };
  auto r = call(e);
  assert(r && r.value_if()->structurally_valid() &&
         r.value_if()->evidence().objects.size() == (n == 5 ? 6u : 2u));
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes, n) && call(e).value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  assert(r.value_if()->artifact_kind() ==
         (n == 5 ? "CapacityPrototypeDescriptor" : "CapacityDynamicsAstBundle"));
  for (std::size_t i = 0; i < e.objects.size(); ++i)
    assert(r.value_if()->evidence().objects[i].canonical() == e.objects[i].canonical());
  assert(r.value_if()->evidence().traceability.canonical() == e.traceability.canonical());
  auto bad = e;
  bad.objects.pop_back();
  code(call(bad), "MissingCoveredObject");
  bad = e;
  bad.objects[0].payload.source_reference.source_path = "missing";
  code(call(bad), "MissingSourceReference");
  code(call(e, true), "ScientificEvaluationRequested");
  bad = e;
  std::reverse(bad.objects.begin(), bad.objects.end());
  if (n == 5) {
    assert(call(bad).value_if()->canonical() == bytes);
    bad = e;
    bad.objects.push_back(bad.objects.front());
    code(call(bad), "DuplicateCoveredObject");
    code(R::build_unevaluated_capacity_dynamics_ast(e, false, true), "BlockedScientificDecision");
    evidence("m01_capacities_5", {"CAP-005-NOMINAL", "CAP-005-COVERAGE", "CAP-005-PROVENANCE",
                                  "CAP-005-OPAQUE", "CAP-005-NO-DYNAMICS", "CAP-005-DETERMINISM"});
  } else {
    code(call(bad), "ObjectOrderMismatch");
    bad = e;
    bad.objects[0].symbols.clear();
    code(call(bad), "MissingSymbolTableEntry");
    bad = e;
    bad.decision_blocker.clear();
    code(call(bad), "MissingDecisionBlocker");
    assert(r.value_if()->unresolved() == std::vector<std::string>{"scientific decision required"});
    assert(r.value_if()->evidence().objects[0].object_id == "TLC-SO-CAPACITIES-089");
    assert(r.value_if()->evidence().objects[1].object_id == "TLC-SO-CAPACITIES-092");
    evidence("m01_capacities_6",
             {"CAP-006-NOMINAL", "CAP-006-ORDER", "CAP-006-SYMBOLS", "CAP-006-BLOCKER",
              "CAP-006-NO-EXECUTION", "CAP-006-DETERMINISM"});
  }
}
void competencies(unsigned n) {
  using R = k::CompetenciesCanonicalDescriptor;
  k::CompetencyDynamicsEvidence e{k::detail::feature(n),
                                  "structural_descriptor_only",
                                  objects(k::detail::references(n)),
                                  trace(k::detail::paths(n)),
                                  {},
                                  {}};
  auto call = [&](k::CompetencyDynamicsEvidence z, bool resolve = false) {
    return n == 4 ? R::build_004(std::move(z), resolve) : R::build_005(std::move(z), resolve);
  };
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_before =
      tllib::test::read_pinned_chain(e.feature_id, "competencies", e.traceability);
#endif
  auto r = call(e);
  assert(r && r.value_if()->boundary_label() == (n == 4 ? "admissible" : "blocked_locally"));
  assert(r.value_if()->category() == "evolution_dynamics");
  assert(n == 5 ||
         r.value_if()->dependency_status() ==
             "capacities:scientific_documentary:external_unreconciled:runtime_required_false");
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes, n) && call(e).value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  const std::vector<std::string> ids =
      n == 4 ? std::vector<std::string>{"066", "096", "097", "098", "114"}
             : std::vector<std::string>{"072", "101", "106"};
  assert(r.value_if()->evidence().objects.size() == ids.size());
  for (std::size_t i = 0; i < ids.size(); ++i) {
    assert(r.value_if()->evidence().objects[i].object_id == "TLC-SO-COMPETENCIES-" + ids[i]);
    assert(r.value_if()->evidence().objects[i].canonical() == e.objects[i].canonical());
  }
  auto bad = e;
  std::reverse(bad.objects.begin(), bad.objects.end());
  assert(call(bad).value_if()->canonical() == bytes);
  bad = e;
  bad.objects.erase(bad.objects.begin() + 1);
  code(call(bad), "MissingCoveredObject");
  bad = e;
  bad.objects[0].object_id = "unknown";
  code(call(bad), "UnexpectedCoveredObject");
  bad = e;
  bad.objects.push_back(bad.objects.back());
  code(call(bad), "DuplicateCoveredObject");
  bad = e;
  bad.objects[n == 4 ? 3 : 0].payload.source_reference.line_range.reset();
  code(call(bad), "MissingSourceReference");
  bad = e;
  bad.feature_id = "wrong";
  code(call(bad), "UnknownFeatureId");
  bad = e;
  const auto forbidden_modes =
      n == 4 ? std::vector<std::string>{"acquisition_step", "stochastic_sample",
                                        "long_term_trajectory", "dynamic_system_integration"}
             : std::vector<std::string>{"temporal_evolution", "motivation_effect", "social_kernel",
                                        "collective_influence"};
  for (const auto& mode : forbidden_modes) {
    bad = e;
    bad.request_mode = mode;
    code(call(bad), "ScientificEvaluationRequested");
  }
  code(call(e, true), "BlockedScientificDecision");
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_after = tllib::test::read_pinned_chain(e.feature_id, "competencies",
                                                           r.value_if()->evidence().traceability);
  assert(pinned_before.bytes == pinned_after.bytes);
  const auto& ir = pinned_after.bytes[2];
  tllib::test::require_tokens(ir, {"ordered_object_ids:", "CompetenciesCanonicalDescriptor",
                                   "source_ir_preserved: true", "source_contract_preserved: true"});
  auto pos = ir.find("ordered_object_ids:");
  assert(pos != std::string::npos);
  for (const auto& object : r.value_if()->evidence().objects) {
    pos = ir.find(object.object_id, pos);
    assert(pos != std::string::npos);
    pos += object.object_id.size();
  }
  evidence("m01_competencies_" + std::to_string(n), {n == 4 ? "C004-TRACE-001" : "C005-TRACE-001"});
#endif
  if (n == 4)
    evidence("m01_competencies_4",
             {"C004-NOM-001", "C004-PRE-001", "C004-ERR-001", "C004-ERR-002", "C004-REF-001",
              "C004-ID-001", "C004-SCOPE-001", "C004-PROP-001", "C004-META-001", "C004-DET-001",
              "C004-DEP-001", "C004-REJ-001", "C004-REJ-002", "C004-REJ-003"});
  else
    evidence("m01_competencies_5", {"C005-NOM-001", "C005-PRE-001", "C005-ERR-001", "C005-ERR-002",
                                    "C005-REF-001", "C005-ID-001", "C005-PROP-001", "C005-META-001",
                                    "C005-DET-001", "C005-REJ-001", "C005-REJ-002"});
}
// Independent source fixtures: locked tllib-specs maths/29 and maths/30.
void generational(unsigned n) {
  constexpr std::string_view dynamics_source =
      R"TL(\frac{dx_v}{dt}=\eta\sum_{u\in N(v)}w_{uv}(x_u-x_v)
+\xi(v)(x_{\mathcal M(v)}-x_v)+\sigma dW_v(t)
+\tau\mathcal V\cdot\nabla\mathcal E\cdot x_v.)TL";
  constexpr std::string_view replication_source =
      R"TL(Q_{\text{rép}}(t)=\frac1{|\mathcal N_{\text{inv}}|}
\sum_{x\in\mathcal N_{\text{inv}}}\omega_x
\left(1-\frac{\delta_x(t)}{\delta_x^{\max}}\right)e^{-\lambda t}.)TL";
  constexpr std::string_view erosion_source = R"TL(\|\mathbf M_n-\mathbf M_0\|
\approx\|\mathbf M_0\|(1-e^{-nd}),)TL";
  using R = g::GenerationalDescriptor;
  auto t = trace(g::detail::paths(n));
  auto src = t.categories[0][0];
  auto call = [&]() -> core::Result<R> {
    switch (n) {
    case 3:
      return R::expose_generational_dynamics_descriptor(
          opaque(src, std::string(g::dynamics_expression)), t);
    case 4:
      return R::expose_stochastic_provider_boundary(opaque(src), opaque(src, "brownian"), t, true);
    case 8:
      return R::guard_dJdx_identity({}, t);
    case 12:
      return R::preserve_replication_time_decay(opaque(src, std::string(g::replication_expression)),
                                                t);
    default:
      return R::expose_message_erosion_approximation({{"d", opaque(src)}}, t);
    }
  };
  auto r = call();
  assert(r && !r.value_if()->executable() &&
         r.value_if()->unresolved() == g::detail::unresolved(n));
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes, n) && call().value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  if (n == 3) {
    assert(r.value_if()->source_form() == dynamics_source);
    auto exact =
        R::expose_generational_dynamics_descriptor(opaque(src, std::string(dynamics_source)), t);
    assert(exact && exact.value_if()->source_form() == dynamics_source);
    assert(exact.value_if()->supplied().at("source_expression").payload == dynamics_source);
    assert(R::from_wire(exact.value_if()->canonical(), n));
    assert(!exact.value_if()->executable());
    code(R::expose_generational_dynamics_descriptor(opaque(src, "rewritten"), t),
         "ScientificBoundaryViolation");
    code(R::expose_generational_dynamics_descriptor(
             opaque(src, std::string(g::dynamics_expression)), t, true),
         "ScientificBoundaryViolation");
    evidence("m01_generational_3", {"GP003-A01"});
  } else if (n == 4) {
    assert(r.value_if()->supplied().at("dW_v_t").canonical() ==
           opaque(src, "brownian").canonical());
    assert(!r.value_if()->executable());
    code(R::expose_stochastic_provider_boundary(opaque(src), {}, t, true),
         "BrownianIncrementUnavailable");
    code(R::expose_stochastic_provider_boundary(opaque(src), {}, t, false, true),
         "ScientificBoundaryViolation");
    evidence("m01_generational_4", {"GP004-A01"});
  } else if (n == 8) {
    assert(r.value_if()->scientific_dependencies().empty());
    code(R::guard_dJdx_identity({}, t, true), "DJdxProviderUnavailable");
    auto other = src;
    other.source_path = "maths/28-finality/finality.md";
    code(R::guard_dJdx_identity(opaque(other), t, true), "DJdxProviderUnavailable");
    assert(R::guard_dJdx_identity(opaque(src), t, true));
    evidence("m01_generational_8", {"GP008-A01"});
  } else if (n == 12) {
    assert(r.value_if()->source_form() == replication_source);
    auto exact =
        R::preserve_replication_time_decay(opaque(src, std::string(replication_source)), t);
    assert(exact &&
           exact.value_if()->supplied().at("replication_expression").payload == replication_source);
    assert(R::from_wire(exact.value_if()->canonical(), n));
    auto without_decay = std::string(replication_source);
    without_decay.erase(without_decay.find(R"(e^{-\lambda t})"),
                        std::string(R"(e^{-\lambda t})").size());
    code(R::preserve_replication_time_decay(opaque(src, without_decay), t),
         "ScientificBoundaryViolation");
    code(R::preserve_replication_time_decay(opaque(src, "Q_rep=1"), t),
         "ScientificBoundaryViolation");
    evidence("m01_generational_12", {"GP012-A01"});
  } else {
    assert(r.value_if()->source_form() == erosion_source);
    code(R::expose_message_erosion_approximation({}, t, true), "ScientificBoundaryViolation");
    evidence("m01_generational_13", {"GP013-A01"});
  }
}
void expansion(unsigned n) {
  constexpr std::string_view base_source = R"TL(\frac{\partial\rho}{\partial t}=D\nabla^2\rho
+\gamma\rho\Phi(\mathbf r,t)-\mu\rho,)TL";
  constexpr std::string_view resistance_source = R"TL(\frac{\partial\rho}{\partial t}=D\nabla^2\rho
+\gamma\rho\Phi\left(1-\frac\rho{\rho_{\max}}\right)
-\mu\rho-\beta R\rho,)TL";
  using R = x::ExpansionDescriptor;
  auto t = trace(x::detail::paths(n));
  auto call = [&](bool execute = false) {
    switch (n) {
    case 3:
      return R::handle_expansion_003(t, execute);
    case 13:
      return R::handle_expansion_013(t, execute);
    case 15:
      return R::handle_expansion_015(t, execute);
    default:
      return R::handle_expansion_016(t, execute);
    }
  };
  auto r = call();
  assert(r && !r.value_if()->executable() &&
         r.value_if()->unresolved() == x::detail::unresolved(n));
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes, n) && call().value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  code(call(true), x::detail::code(n));
  auto equations = r.value_if()->equations();
  const shared::LineRange base_range{14, 15}, resistance_range{67, 69};
  if (n == 3 || n == 16) {
    assert(equations.size() == (n == 3 ? 1u : 2u));
    assert(equations[0].source_form == base_source);
    assert(equations[0].source.source_path == "maths/30-expansion/expansion.md");
    assert(equations[0].source.line_range == base_range);
  }
  if (n == 13 || n == 16) {
    assert(equations.size() == (n == 13 ? 1u : 2u));
    const auto& eq = equations[n == 13 ? 0 : 1];
    assert(eq.source_form == resistance_source);
    assert(eq.source.source_path == "maths/30-expansion/expansion.md");
    assert(eq.source.line_range == resistance_range);
  }
  if (n == 15) {
    auto ns = r.value_if()->r_namespaces();
    assert(ns.size() == 2 && ns[0].source.source_path != ns[1].source.source_path &&
           ns[0].spelling != ns[1].spelling);
    assert(ns[0].spelling == "R" && ns[1].spelling == "R_resistance");
    assert(ns[0].source.source_path ==
           "maths/29-generational-propagation/generational-propagation.md");
    assert(ns[1].source.source_path == "maths/30-expansion/expansion.md");
    assert(r.value_if()->scientific_dependencies() == std::vector<unsigned>{29});
    assert(r.value_if()->unresolved() == std::vector<std::string>{"TLC-UR-EXP-014"});
  }
  if (n == 16) {
    assert(equations[0].source_form != equations[1].source_form);
    assert(r.value_if()->unresolved() == std::vector<std::string>{"TLC-UR-EXP-013"});
  }
  if (n == 3)
    evidence("m01_expansion_3", {"EXP030003-A01", "EXP030003-A02"});
  else if (n == 13)
    evidence("m01_expansion_13", {"EXP030013-A01", "EXP030013-A02"});
  else if (n == 15)
    evidence("m01_expansion_15", {"EXP030015-A01", "EXP030015-A02"});
  else if (n == 16)
    evidence("m01_expansion_16", {"EXP030016-A01", "EXP030016-A02"});
}
int main(int argc, char** argv) {
  assert(argc == 3);
  std::string_view d = argv[1];
  unsigned n = static_cast<unsigned>(std::stoul(argv[2]));
  if (d == "virtues")
    virtues();
  else if (d == "capacities")
    capacities(n);
  else if (d == "competencies")
    competencies(n);
  else if (d == "generational")
    generational(n);
  else if (d == "expansion")
    expansion(n);
  else
    assert(false);
}
