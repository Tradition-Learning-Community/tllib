#ifdef TLLIB_EVIDENCE_COMMIT
#include "../acceptance_evidence.hpp"
#endif
#include <cassert>
#include <tllib/domains/dynamics/structural.hpp>
#include <tllib/domains/values/symbolic.hpp>
using namespace tllib;
namespace dyn = domains::dynamics;
namespace val = domains::values;
using shared::OpaqueValue;
using shared::SourceEntry;
shared::ScientificReference ref(std::string path, std::optional<std::string> id = {}) {
  return {std::move(path), std::move(id), {}, {}, "8d45656a9384c437bc972e0414735e2b689617c2", {}};
}
shared::Traceability trace(std::string_view domain, std::string id) {
  const bool d = domain == "dynamics";
  std::string base = "registry/domain-finalization/" + std::string(domain) + "/";
  shared::Traceability t;
  std::array<std::string, 8> paths{
      d ? std::string(dyn::science_path) : std::string(val::science_path),
      "registry/math-contracts/" + id + "/contract.yaml",
      d ? "ir/" + id + "/ir.prototype.json" : "registry/ir/" + id + "/ir.yaml",
      "registry/optimized-ir/" + std::string(domain) + "/" + id + "/ir.yaml",
      "registry/algorithms/" + std::string(domain) + "/" + id + "/algorithm.yaml",
      "registry/test-plans/" + id + "/test-plan.yaml",
      "registry/oracles/" + std::string(domain) + "/" + id + "/oracle.yaml",
      base + "decision-required.yaml"};
  for (std::size_t i = 0; i < paths.size(); ++i)
    t.categories[i].push_back(ref(paths[i]));
  for (auto file : {"module-specification.yaml", "patterns.yaml"})
    t.categories[7].push_back(ref(base + file));
  if (!d)
    t.categories[7].push_back(ref(base + "feature-status.yaml"));
  if (d && id == dyn::detail::feature_id(1)) {
    for (auto file : {"normalized-equations.tex", "symbol-table.yaml", "issues.yaml",
                      "implementation-decisions-required.yaml"})
      t.categories[1].push_back(ref("registry/math-contracts/" + id + "/" + file));
    for (auto file : {"ir.yaml", "nodes.yaml", "types.yaml", "constraints.yaml", "issues.yaml",
                      "traceability.yaml"})
      t.categories[2].push_back(ref("ir/" + id + "/" + file));
  }
  return t;
}
SourceEntry entry(bool d, unsigned obj, unsigned rel, std::string role, std::string identity) {
  auto o = d ? dyn::detail::source_id("SO", obj) : val::detail::source_id("SO", obj);
  auto r = d ? dyn::detail::source_id("SR", rel) : val::detail::source_id("SR", rel);
  return {std::move(identity),
          std::move(role),
          o,
          r,
          {"opaque", std::string("x\0-y", 4),
           ref(d ? std::string(dyn::science_path) : std::string(val::science_path), o), "binary"},
          {},
          {}};
}
template <class T> void code(const core::Result<T>& r, std::string_view expected) {
  assert(!r && r.error_if()->stable_code == expected);
}
template <class T> void roundtrip(const core::Result<T>& r) {
  assert(r);
  auto b = r.value_if()->canonical();
  auto c = T::from_wire(b);
  assert(c && c.value_if()->canonical() == b);
  assert(!T::from_wire(b.substr(0, b.size() - 1)));
}
void vround(const core::Result<val::ValueSymbolicRecord>& r) {
  assert(r);
  auto b = r.value_if()->canonical();
  auto id = r.value_if()->metadata().feature_id;
  auto c = val::ValueSymbolicRecord::from_wire(b, id);
  assert(c && c.value_if()->canonical() == b);
  assert(!val::ValueSymbolicRecord::from_wire(b.substr(0, b.size() - 1), id));
}
void dynamics(unsigned n) {
  auto t = trace("dynamics", dyn::detail::feature_id(n));
  if (n == 2) {
    std::vector<SourceEntry> e;
    for (unsigned i : {26u, 16u, 21u, 17u, 18u, 19u, 22u, 25u}) {
      auto a = entry(true, i, i - 1, "equation", std::to_string(i));
      a.classification = "source-classification";
      e.push_back(std::move(a));
    }
    auto r = dyn::DynamicsBundle::create(e, {}, t);
    roundtrip(r);
    assert(r.value_if()->equations()[0].source_object == e[0].source_object);
    roundtrip(dyn::DynamicsBundle::create({}, {}, t));
    e[0].symbol_references = {"unbound"};
    code(dyn::DynamicsBundle::create(e, {}, t), "UNKNOWN_SOURCE_IDENTIFIER");
    code(dyn::DynamicsBundle::create(e, {}, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 3) {
    auto e = entry(true, 20, 19, "expression", "20");
    e.classification = "blocked_locally";
    auto r = dyn::UnevaluatedStochasticEquation::create(e, {}, t);
    roundtrip(r);
    assert(r.value_if()->expression().value.payload == e.value.payload);
    assert(r.value_if()->metadata().unresolved.size() == 2);
    code(dyn::UnevaluatedStochasticEquation::create(e, {}, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    e.source_object = "unknown";
    code(dyn::UnevaluatedStochasticEquation::create(e, {}, t), "UNKNOWN_SOURCE_IDENTIFIER");
  } else if (n == 6) {
    auto e = entry(true, 2, 1, "component", dyn::detail::source_id("SO", 2));
    auto r = dyn::StateCandidateRecord::create({e}, t);
    roundtrip(r);
    assert(r.value_if()->components().size() == 1 &&
           r.value_if()->metadata().unresolved.size() == 11);
    roundtrip(dyn::StateCandidateRecord::create({}, t));
    code(dyn::StateCandidateRecord::create({e, e}, t), "TYPE_SHAPE_MISMATCH");
    code(dyn::StateCandidateRecord::create({e}, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 7) {
    auto e = entry(true, 8, 7, "expression", "8");
    auto r = dyn::UnclassifiedStateEvolutionNode::create(e, e.value, t);
    roundtrip(r);
    assert(r.value_if()->classification() == "unresolved" &&
           r.value_if()->hint()->payload == e.value.payload);
    roundtrip(dyn::UnclassifiedStateEvolutionNode::create(e, {}, t));
    code(dyn::UnclassifiedStateEvolutionNode::create(e, {}, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 1) {
    auto state = entry(true, 12, 11, "state", "c");
    state.value.semantic_type_id = "OpaqueCommunityState";
    std::vector<SourceEntry> bounds;
    for (const auto& def : dyn::viability_predicates) {
      auto b = entry(true, 15, 14, "bound", std::string(def.bound_id));
      b.value.semantic_type_id = "OpaqueScalar";
      bounds.push_back(std::move(b));
    }
    auto r = dyn::UnevaluatedPredicateSet::create(state, bounds, t);
    roundtrip(r);
    assert(r.value_if()->bounds().size() == 4 && r.value_if()->metadata().unresolved.size() == 5);
    assert(r.value_if()->bounds()[2].identity == "SYM-DELTAMAX");
    assert(dyn::viability_predicates[0].comparison == ">=" &&
           dyn::viability_predicates[3].comparison == "<=");
    auto bad = bounds;
    bad[0].identity = "unknown";
    code(dyn::UnevaluatedPredicateSet::create(state, bad, t), "UNKNOWN_SOURCE_IDENTIFIER");
    bad = bounds;
    bad[0].value.semantic_type_id = "other";
    code(dyn::UnevaluatedPredicateSet::create(state, bad, t), "TYPE_SHAPE_MISMATCH");
    code(dyn::UnevaluatedPredicateSet::create(state, bounds, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 4) {
    auto signal = entry(true, 23, 22, "signal", "signal"),
         kernel = entry(true, 24, 23, "kernel", "kernel"),
         p = entry(true, 24, 23, "parameter", "M");
    signal.value.semantic_type_id = "OpaqueSignal";
    kernel.value.semantic_type_id = "OpaqueKernel";
    auto r = dyn::UnevaluatedIntegralExpression::create(signal, kernel, {p}, t);
    roundtrip(r);
    assert(r.value_if()->kernel().value.payload == kernel.value.payload &&
           r.value_if()->parameters()[0].identity == "M");
    assert(r.value_if()->metadata().unresolved.size() == 2);
    code(dyn::UnevaluatedIntegralExpression::create(signal, kernel, {p}, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    p.identity = "other";
    code(dyn::UnevaluatedIntegralExpression::create(signal, kernel, {p}, t),
         "UNKNOWN_SOURCE_IDENTIFIER");
    kernel.value.semantic_type_id = "other";
    code(dyn::UnevaluatedIntegralExpression::create(signal, kernel, {}, t), "TYPE_SHAPE_MISMATCH");
  } else if (n == 5) {
    auto op = entry(true, 14, 13, "operator", R"(I_{\mathcal{M}\to\mathcal{C}})"),
         a = entry(true, 2, 1, "argument", "master"),
         b = entry(true, 12, 11, "argument", "community");
    a.value.semantic_type_id = b.value.semantic_type_id = "OpaqueEntityRef";
    auto r = dyn::UnevaluatedOperatorApplication::create(op, {b, a, b}, t);
    roundtrip(r);
    assert(r.value_if()->arguments()[0].identity == "community" &&
           r.value_if()->arguments()[1].identity == "master" &&
           r.value_if()->arguments()[2].identity == "community");
    roundtrip(dyn::UnevaluatedOperatorApplication::create(op, {}, t));
    code(dyn::UnevaluatedOperatorApplication::create(op, {a}, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    a.value.semantic_type_id = "other";
    code(dyn::UnevaluatedOperatorApplication::create(op, {a}, t), "TYPE_SHAPE_MISMATCH");
    op.identity = "other";
    code(dyn::UnevaluatedOperatorApplication::create(op, {}, t), "UNKNOWN_SOURCE_IDENTIFIER");
  } else
    assert(false);
}
void values(unsigned n) {
  using V = val::ValueSymbolicRecord;
  auto t = trace("values", val::detail::feature_id(n));
  if (n == 1) {
    auto a = entry(false, 38, 37, "axiom", "a"), b = entry(false, 38, 37, "axiom", "b");
    auto r = V::compile_axiomatic_foundation_constraint_ast({b, a}, t);
    vround(r);
    assert(r.value_if()->entries()[0].identity == "b");
    code(V::compile_axiomatic_foundation_constraint_ast({}, t), "VALUES_EMPTY_STATEMENT_SET");
    code(V::compile_axiomatic_foundation_constraint_ast({a, a}, t),
         "VALUES_DUPLICATE_STATEMENT_IDENTIFIER");
    a.source_object = "other";
    code(V::compile_axiomatic_foundation_constraint_ast({a}, t),
         "VALUES_UNKNOWN_SOURCE_IDENTIFIER");
  } else if (n == 3) {
    std::vector<SourceEntry> e{
        entry(false, 93, 92, "short_term", "1"), entry(false, 95, 94, "context_orientation", "2"),
        entry(false, 96, 95, "context_hierarchy", "3"), entry(false, 99, 98, "group_impact", "4")};
    code(V::assemble_admissible_value_dynamics_ast(e, {}, t), "VALUES_UNBOUND_SYMBOL");
    e[0].symbol_references = {"lambda"};
    code(V::assemble_admissible_value_dynamics_ast(e, {}, t), "VALUES_UNBOUND_SYMBOL");
    shared::SymbolTable s{{"lambda", e[0].value}};
    auto nominal = V::assemble_admissible_value_dynamics_ast(e, s, t);
    vround(nominal);
    const auto& record = *nominal.value_if();
    assert(record.metadata().representation == "AdmissibleValueDynamicsAst");
    assert(record.entries().size() == 4);
    const std::array<std::string_view, 4> expected_roles{
        "short_term", "context_orientation", "context_hierarchy", "group_impact"};
    const std::array<std::string_view, 4> expected_objects{
        "TLC-SO-VALUES-093", "TLC-SO-VALUES-095", "TLC-SO-VALUES-096", "TLC-SO-VALUES-099"};
    const std::array<std::string_view, 4> expected_relations{
        "TLC-SR-VALUES-092", "TLC-SR-VALUES-094", "TLC-SR-VALUES-095", "TLC-SR-VALUES-098"};
    for (std::size_t i = 0; i < e.size(); ++i) {
      assert(record.entries()[i].canonical() == e[i].canonical());
      assert(record.entries()[i].role == expected_roles[i]);
      assert(record.entries()[i].source_object == expected_objects[i]);
      assert(record.entries()[i].source_relation == expected_relations[i]);
    }
    assert(record.symbols().at("lambda").canonical() == s.at("lambda").canonical());
    assert(record.metadata().provenance.canonical() == t.canonical());
    const std::vector<std::string> unresolved{
        "state_domains", "initial_conditions", "solver_and_discretization"};
    assert(record.metadata().unresolved == unresolved);
    assert(record.metadata().assumption_id == "TLC-EA-TLC-FC-09-VALUES-003-001");
    auto repeated = V::assemble_admissible_value_dynamics_ast(e, s, t);
    assert(repeated && repeated.value_if()->canonical() == record.canonical());
    auto missing = e;
    missing.pop_back();
    code(V::assemble_admissible_value_dynamics_ast(missing, s, t),
         "VALUES_MISSING_EQUATION_SOURCE");
    missing = e;
    missing[0].source_object = "other";
    code(V::assemble_admissible_value_dynamics_ast(missing, s, t),
         "VALUES_MISSING_EQUATION_SOURCE");
    code(V::assemble_admissible_value_dynamics_ast(e, s, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    auto unbound = e;
    unbound[0].symbol_references = {"missing"};
    code(V::assemble_admissible_value_dynamics_ast(unbound, s, t), "VALUES_UNBOUND_SYMBOL");
    e.push_back(e[0]);
    code(V::assemble_admissible_value_dynamics_ast(e, s, t), "VALUES_DUPLICATE_EQUATION_ROLE");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id : {"VALUES-003-NOMINAL", "VALUES-003-MISSING-SOURCE",
                          "VALUES-003-UNBOUND", "VALUES-003-DUPLICATE-ROLE",
                          "VALUES-003-ORDER", "VALUES-003-UNRESOLVED",
                          "VALUES-003-DETERMINISM", "VALUES-003-NO-SOLVER"})
      tllib::test::emit_acceptance(id, "m01_values_3");
#endif
  } else if (n == 4) {
    std::vector<SourceEntry> e{entry(false, 94, 93, "consolidation", "1"),
                               entry(false, 98, 97, "motivation", "2"),
                               entry(false, 101, 100, "collective_feedback", "3")};
    for (auto& a : e)
      a.classification = "source-local-blocker";
    vround(V::assemble_deferred_value_dynamics_ast(e, t));
    e[0].role = "motivation";
    code(V::assemble_deferred_value_dynamics_ast(e, t), "VALUES_SOURCE_ROLE_MISMATCH");
    e.erase(e.begin());
    code(V::assemble_deferred_value_dynamics_ast(e, t), "VALUES_MISSING_REQUIRED_ROLE");
  } else if (n == 6) {
    auto a = entry(false, 97, 96, "decision", "1"), b = entry(false, 100, 99, "collective", "2");
    vround(V::assemble_value_transformation_ast({a, b}, {}, t));
    code(V::assemble_value_transformation_ast({a}, {}, t), "VALUES_MISSING_TRANSFORMATION_BRANCH");
    a.role = "collective";
    code(V::assemble_value_transformation_ast({a, b}, {}, t), "VALUES_BRANCH_SOURCE_MISMATCH");
  } else if (n == 8) {
    auto c = entry(false, 41, 40, "claim", "1");
    vround(V::compile_fundamental_principle_invariant(c.value, c.value, c, t));
    code(V::compile_fundamental_principle_invariant(c.value, {}, c, t),
         "VALUES_MISSING_PRINCIPLE_REFERENCE");
    code(V::compile_fundamental_principle_invariant(c.value, c.value, c, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 9) {
    auto c = entry(false, 51, 50, "claim", "1");
    vround(V::compile_partial_invariance_predicate(c.value, c.value, c, t));
    code(V::compile_partial_invariance_predicate(c.value, {}, c, t),
         "VALUES_MISSING_RADIUS_SYMBOL");
    code(V::compile_partial_invariance_predicate(c.value, c.value, {}, t),
         "VALUES_MISSING_ORDER_CLAIM");
  } else if (n == 10) {
    std::vector<SourceEntry> e;
    for (auto role : {"integration", "context", "motivation", "hierarchy", "invariance"})
      e.push_back(entry(false, 3, 2, role, role));
    auto r = V::assemble_essential_property_predicates(e, t);
    vround(r);
    assert(r.value_if()->entries()[0].role == "invariance");
    e.push_back(e.front());
    code(V::assemble_essential_property_predicates(e, t), "VALUES_DUPLICATE_PROPERTY_KIND");
    e.resize(4);
    code(V::assemble_essential_property_predicates(e, t), "VALUES_MISSING_PROPERTY_KIND");
  } else if (n == 11) {
    auto a = entry(false, 17, 16, "measure", "m");
    vround(V::declare_quantitative_measure_catalog({a}, t));
    code(V::declare_quantitative_measure_catalog({a, a}, t), "VALUES_DUPLICATE_MEASURE_IDENTIFIER");
    a.value.source_reference.source_path.clear();
    code(V::declare_quantitative_measure_catalog({a}, t), "VALUES_MISSING_MEASURE_PROVENANCE");
  } else if (n == 5) {
    auto a = entry(false, 102, 101, "expression", "a");
    a.value.payload = "dE/dt = beta(t)(1-E)-alpha E";
    auto r = V::compile_axiomatic_dynamics_expression(a, t);
    vround(r);
    assert(r.value_if()->entries()[0].value.payload == a.value.payload);
    assert(r.value_if()->metadata().unresolved.size() == 2);
    code(V::compile_axiomatic_dynamics_expression(a, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    auto b = a;
    b.source_object = "other";
    code(V::compile_axiomatic_dynamics_expression(b, t), "VALUES_UNEXPECTED_SOURCE_OBJECT");
    b = a;
    b.value.payload = "";
    code(V::compile_axiomatic_dynamics_expression(b, t), "VALUES_EMPTY_EXPRESSION");
    b.value.payload = "x = (y";
    code(V::compile_axiomatic_dynamics_expression(b, t), "VALUES_EXPRESSION_PARSE_ERROR");
  } else if (n == 7) {
    auto a = entry(false, 61, 60, "domain_expression", "a");
    a.value.payload = "U = {(s,d,c,t,e) | predicates}";
    std::vector<std::string> tuple{"s", "d", "c", "t", "e"};
    a.symbol_references = tuple;
    std::vector<SourceEntry> preds;
    for (const auto& name : tuple)
      preds.push_back(entry(false, 61, 60, name, name));
    auto r = V::compile_validity_domain_membership_ast(a, tuple, preds, t);
    vround(r);
    assert(r.value_if()->entries()[0].symbol_references == tuple);
    assert(r.value_if()->entries()[1].value.payload == preds[0].value.payload);
    auto short_tuple = tuple;
    short_tuple.pop_back();
    code(V::compile_validity_domain_membership_ast(a, short_tuple, preds, t),
         "VALUES_MISSING_TUPLE_COMPONENT");
    auto bad = preds;
    bad[0].role = "unknown";
    code(V::compile_validity_domain_membership_ast(a, tuple, bad, t),
         "VALUES_UNKNOWN_MEMBERSHIP_PREDICATE");
    code(V::compile_validity_domain_membership_ast(a, tuple, preds, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    a.value.payload = "U = {(s,d";
    code(V::compile_validity_domain_membership_ast(a, tuple, preds, t),
         "VALUES_EXPRESSION_PARSE_ERROR");
  } else if (n == 12) {
    auto a = entry(false, 37, 36, "space", "a"), b = entry(false, 37, 36, "space", "b"),
         e = entry(false, 37, 36, "association", "edge");
    e.symbol_references = {"b", "a"};
    auto r = V::declare_value_space_structure({b, a}, {e}, t);
    vround(r);
    assert(r.value_if()->entries()[0].identity == "b" &&
           r.value_if()->entries()[1].identity == "a" &&
           r.value_if()->entries()[2].symbol_references == e.symbol_references);
    code(V::declare_value_space_structure({a, a}, {}, t), "VALUES_DUPLICATE_SPACE_IDENTIFIER");
    code(V::declare_value_space_structure({a}, {e}, t), "VALUES_EDGE_ENDPOINT_MISSING");
    code(V::declare_value_space_structure({a, b}, {e}, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    e.role = "unknown";
    code(V::declare_value_space_structure({a, b}, {e}, t), "VALUES_UNKNOWN_STRUCTURE_EDGE");
  } else if (n == 13) {
    std::vector<SourceEntry> e{
        entry(false, 9, 8, "professional", "1"), entry(false, 43, 42, "decision_weight", "2"),
        entry(false, 46, 45, "transmission_system", "3"), entry(false, 73, 72, "numeric", "4")};
    vround(V::bind_value_function_operator_descriptors(e, t));
    code(V::bind_value_function_operator_descriptors(e, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    e.pop_back();
    code(V::bind_value_function_operator_descriptors(e, t), "VALUES_MISSING_OPERATOR_ROLE");
  } else
    assert(false);
}
int main(int argc, char** argv) {
  assert(argc == 3);
  if (std::string_view(argv[1]) == "dynamics")
    dynamics(static_cast<unsigned>(std::stoul(argv[2])));
  else
    values(static_cast<unsigned>(std::stoul(argv[2])));
}
