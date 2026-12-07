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
void virtues() {
  using R = v::DevelopmentalDynamicsRhs;
  auto a = ref(std::string(v::science_path));
  a.object_id = "TLC-SO-VIRTUES-196";
  a.line_range = shared::LineRange{261, 263};
  auto b = a;
  b.object_id = "TLC-SO-VIRTUES-199";
  b.line_range = shared::LineRange{289, 291};
  v::DevelopmentalEvidence e{
      std::string(v::feature_id), opaque(a), {a, b}, {}, {opaque(b)}, {opaque(a)}};
  auto r = R::package_developmental_dynamics_rhs(e);
  assert(r && r.value_if()->accepted());
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes) &&
         R::package_developmental_dynamics_rhs(e).value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1)));
  assert(r.value_if()->evidence().artifact.canonical() == e.artifact.canonical());
  auto bad = e;
  bad.feature_id = "wrong";
  code(R::package_developmental_dynamics_rhs(bad), "VIRTUES_INVALID_FEATURE_ID");
  bad = e;
  bad.provenance.pop_back();
  code(R::package_developmental_dynamics_rhs(bad), "VIRTUES_MISSING_PROVENANCE");
  code(R::package_developmental_dynamics_rhs(e, true),
       "VIRTUES_UNSUPPORTED_SCIENTIFIC_COMPLETION_REQUEST");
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
  assert(r.value_if()->evidence().objects[0].payload.canonical() ==
         e.objects[0].payload.canonical());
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
  } else {
    code(call(bad), "ObjectOrderMismatch");
    bad = e;
    bad.objects[0].symbols.clear();
    code(call(bad), "MissingSymbolTableEntry");
    bad = e;
    bad.decision_blocker.clear();
    code(call(bad), "MissingDecisionBlocker");
    assert(r.value_if()->unresolved() == std::vector<std::string>{"scientific decision required"});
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
  auto r = call(e);
  assert(r && r.value_if()->boundary_label() == (n == 4 ? "admissible" : "blocked_locally"));
  assert(r.value_if()->category() == "evolution_dynamics");
  assert(n == 5 ||
         r.value_if()->dependency_status() ==
             "capacities:scientific_documentary:external_unreconciled:runtime_required_false");
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes, n) && call(e).value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  auto bad = e;
  std::reverse(bad.objects.begin(), bad.objects.end());
  assert(call(bad).value_if()->canonical() == bytes);
  bad = e;
  bad.objects.pop_back();
  code(call(bad), "MissingCoveredObject");
  bad = e;
  bad.objects[0].object_id = "unknown";
  code(call(bad), "UnexpectedCoveredObject");
  bad = e;
  bad.objects.push_back(bad.objects.front());
  code(call(bad), "DuplicateCoveredObject");
  bad = e;
  bad.objects[0].payload.source_reference.line_range.reset();
  code(call(bad), "MissingSourceReference");
  bad = e;
  bad.feature_id = "wrong";
  code(call(bad), "UnknownFeatureId");
  bad = e;
  bad.request_mode = "evaluate";
  code(call(bad), "ScientificEvaluationRequested");
  code(call(e, true), "BlockedScientificDecision");
}
void generational(unsigned n) {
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
    assert(r.value_if()->expression() == g::dynamics_expression);
    code(R::expose_generational_dynamics_descriptor(opaque(src, "rewritten"), t),
         "ScientificBoundaryViolation");
    code(R::expose_generational_dynamics_descriptor(
             opaque(src, std::string(g::dynamics_expression)), t, true),
         "ScientificBoundaryViolation");
  } else if (n == 4) {
    assert(r.value_if()->supplied().at("dW_v_t").payload == "brownian");
    code(R::expose_stochastic_provider_boundary(opaque(src), {}, t, true),
         "BrownianIncrementUnavailable");
    code(R::expose_stochastic_provider_boundary(opaque(src), {}, t, false, true),
         "ScientificBoundaryViolation");
  } else if (n == 8) {
    assert(r.value_if()->scientific_dependencies().empty());
    code(R::guard_dJdx_identity({}, t, true), "DJdxProviderUnavailable");
    auto other = src;
    other.source_path = "maths/28-finality/finality.md";
    code(R::guard_dJdx_identity(opaque(other), t, true), "DJdxProviderUnavailable");
    assert(R::guard_dJdx_identity(opaque(src), t, true));
  } else if (n == 12) {
    assert(r.value_if()->expression().find(R"(e^{-\lambda t})") != std::string_view::npos);
    code(R::preserve_replication_time_decay(opaque(src, "Q_rep=1"), t),
         "ScientificBoundaryViolation");
  } else {
    assert(r.value_if()->expression() == g::erosion_expression);
    code(R::expose_message_erosion_approximation({}, t, true), "ScientificBoundaryViolation");
  }
}
void expansion(unsigned n) {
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
  if (n == 3)
    assert(equations.size() == 1 && equations[0].expression == x::base_contagion);
  if (n == 13)
    assert(equations.size() == 1 && equations[0].expression == x::resistance_contagion);
  if (n == 15) {
    auto ns = r.value_if()->r_namespaces();
    assert(ns.size() == 2 && ns[0].source.source_path != ns[1].source.source_path &&
           ns[0].spelling != ns[1].spelling);
    assert(r.value_if()->scientific_dependencies() == std::vector<unsigned>{29});
  }
  if (n == 16)
    assert(equations.size() == 2 && equations[0].expression == x::base_contagion &&
           equations[1].expression == x::resistance_contagion);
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
