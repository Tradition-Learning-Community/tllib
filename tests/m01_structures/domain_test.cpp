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
    assert(r.value_if()->equations().size() == e.size());
    for (std::size_t i = 0; i < e.size(); ++i)
      assert(r.value_if()->equations()[i].canonical() == e[i].canonical());
    assert(r.value_if()->metadata().representation == "DynamicsBundle[OpaqueEquation]");
    assert(r.value_if()->status() == "unevaluated");
    assert((r.value_if()->metadata().unresolved ==
            std::vector<std::string>{"types_initial_conditions_stochastic_details",
                                     "solver_and_discretization"}));
    assert(r.value_if()->metadata().provenance.canonical() == t.canonical());
    auto repeated = dyn::DynamicsBundle::create(e, {}, t);
    assert(repeated && repeated.value_if()->canonical() == r.value_if()->canonical());
    auto changed = e;
    changed[1].value.payload = "opaque replacement";
    auto altered = dyn::DynamicsBundle::create(changed, {}, t);
    roundtrip(altered);
    for (std::size_t i = 0; i < e.size(); ++i)
      assert(altered.value_if()->equations()[i].canonical() == changed[i].canonical());
    assert(altered.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
    auto duplicate = e;
    duplicate.push_back(e.front());
    auto duplicated = dyn::DynamicsBundle::create(duplicate, {}, t);
    roundtrip(duplicated);
    assert(duplicated.value_if()->equations().back().canonical() == e.front().canonical());
    changed = e;
    changed[0].classification.reset();
    code(dyn::DynamicsBundle::create(changed, {}, t), "TYPE_SHAPE_MISMATCH");
    auto reverse = e;
    std::reverse(reverse.begin(), reverse.end());
    auto reversed = dyn::DynamicsBundle::create(reverse, {}, t);
    roundtrip(reversed);
    for (std::size_t i = 0; i < reverse.size(); ++i)
      assert(reversed.value_if()->equations()[i].canonical() == reverse[i].canonical());
    roundtrip(dyn::DynamicsBundle::create({}, {}, t));
    e[0].symbol_references = {"unbound"};
    code(dyn::DynamicsBundle::create(e, {}, t), "UNKNOWN_SOURCE_IDENTIFIER");
    code(dyn::DynamicsBundle::create(e, {}, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 3) {
    auto e = entry(true, 20, 19, "expression", "20");
    e.value.semantic_type_id = "OpaqueStochasticExpression";
    e.classification = "blocked_locally";
    auto r = dyn::UnevaluatedStochasticEquation::create(e, {}, t);
    roundtrip(r);
    assert(r.value_if()->expression().canonical() == e.canonical());
    assert((r.value_if()->metadata().unresolved ==
            std::vector<std::string>{"catalogue_blocked_locally", "stochastic_semantics"}));
    assert(r.value_if()->metadata().provenance.canonical() == t.canonical());
    assert(dyn::UnevaluatedStochasticEquation::create(e, {}, t).value_if()->canonical() ==
           r.value_if()->canonical());
    assert(r.value_if()->metadata().representation == "UnevaluatedStochasticEquation");
    assert(r.value_if()->expression().source_relation == "TLC-SR-DYNAMICS-019");
    assert(r.value_if()->expression().classification == "blocked_locally");
    assert(r.value_if()->local_status() == "blocked_locally");
    assert(r.value_if()->evaluation() == "unevaluated");
    auto changed = e;
    changed.value.payload = "opaque replacement";
    auto changed_result = dyn::UnevaluatedStochasticEquation::create(changed, {}, t);
    assert(changed_result);
    assert(changed_result.value_if()->expression().canonical() == changed.canonical());
    assert(changed_result.value_if()->metadata().canonical() ==
           r.value_if()->metadata().canonical());
    changed = e;
    changed.value.semantic_type_id = "OpaqueScalar";
    code(dyn::UnevaluatedStochasticEquation::create(changed, {}, t), "TYPE_SHAPE_MISMATCH");
    changed = e;
    changed.value.payload.clear();
    code(dyn::UnevaluatedStochasticEquation::create(changed, {}, t), "TYPE_SHAPE_MISMATCH");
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
    assert(r.value_if()->components()[0].canonical() == e.canonical());
    assert(r.value_if()->completeness() == "unasserted");
    assert(r.value_if()->state_space() == "undefined");
    auto empty = dyn::StateCandidateRecord::create({}, t);
    roundtrip(empty);
    assert(empty.value_if()->components().empty());
    assert(empty.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
    assert(empty.value_if()->completeness() == "unasserted");
    assert(r.value_if()->metadata().representation == "StateCandidateRecord");
    assert((r.value_if()->metadata().unresolved ==
            std::vector<std::string>{
                "TLC-UT-DYNAMICS-001", "TLC-UT-DYNAMICS-002", "TLC-UT-DYNAMICS-003",
                "TLC-UT-DYNAMICS-004", "TLC-UT-DYNAMICS-005", "TLC-UT-DYNAMICS-006",
                "TLC-UT-DYNAMICS-008", "TLC-UT-DYNAMICS-009", "TLC-UT-DYNAMICS-010",
                "TLC-UT-DYNAMICS-011", "TLC-UT-DYNAMICS-012"}));
    auto other = entry(true, 12, 11, "component", "TLC-SO-DYNAMICS-012");
    const std::vector<SourceEntry> supplied{other, e};
    auto pair = dyn::StateCandidateRecord::create(supplied, t);
    roundtrip(pair);
    assert(pair.value_if()->components().size() == 2);
    assert(pair.value_if()->components()[0].canonical() == other.canonical());
    assert(pair.value_if()->components()[1].canonical() == e.canonical());
    assert(pair.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
    assert(pair.value_if()->completeness() == "unasserted");
    assert(pair.value_if()->state_space() == "undefined");
    auto repeated = dyn::StateCandidateRecord::create(supplied, t);
    assert(repeated && repeated.value_if()->canonical() == pair.value_if()->canonical());
    auto malformed = e;
    malformed.value.semantic_type_id.clear();
    code(dyn::StateCandidateRecord::create({other, malformed}, t), "TYPE_SHAPE_MISMATCH");
    auto invalid = e;
    invalid.source_object = "unknown";
    code(dyn::StateCandidateRecord::create({invalid}, t), "UNKNOWN_SOURCE_IDENTIFIER");
    code(dyn::StateCandidateRecord::create({e, e}, t), "TYPE_SHAPE_MISMATCH");
    code(dyn::StateCandidateRecord::create({e}, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
  } else if (n == 7) {
    auto e = entry(true, 8, 7, "expression", "8");
    e.value.semantic_type_id = "OpaqueExpression";
    auto hint = e.value;
    hint.semantic_type_id = "OpaqueTag";
    auto r = dyn::UnclassifiedStateEvolutionNode::create(e, hint, t);
    roundtrip(r);
    assert(r.value_if()->classification() == "unresolved");
    assert(r.value_if()->expression().canonical() == e.canonical());
    assert(r.value_if()->hint()->canonical() == hint.canonical());
    assert((r.value_if()->metadata().unresolved ==
            std::vector<std::string>{"TLC-UT-DYNAMICS-007", "state_vs_evolution_boundary"}));
    assert(r.value_if()->metadata().representation == "UnclassifiedStateEvolutionNode");
    assert(r.value_if()->expression().source_relation == "TLC-SR-DYNAMICS-007");
    assert(r.value_if()->hint_role() == "metadata_only");
    assert(r.value_if()->metadata().provenance.canonical() == t.canonical());
    auto changed_hint = hint;
    changed_hint.payload = "alternate opaque hint";
    auto altered = dyn::UnclassifiedStateEvolutionNode::create(e, changed_hint, t);
    roundtrip(altered);
    assert(altered.value_if()->classification() == "unresolved");
    assert(altered.value_if()->expression().canonical() == e.canonical());
    assert(altered.value_if()->hint()->canonical() == changed_hint.canonical());
    assert(altered.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
    auto absent = dyn::UnclassifiedStateEvolutionNode::create(e, {}, t);
    roundtrip(absent);
    assert(!absent.value_if()->hint());
    assert(absent.value_if()->expression().canonical() == e.canonical());
    assert(absent.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
    assert(dyn::UnclassifiedStateEvolutionNode::create(e, hint, t).value_if()->canonical() ==
           r.value_if()->canonical());
    code(dyn::UnclassifiedStateEvolutionNode::create(e, e.value, t), "TYPE_SHAPE_MISMATCH");
    auto invalid = e;
    invalid.value.semantic_type_id = "OpaqueScalar";
    code(dyn::UnclassifiedStateEvolutionNode::create(invalid, {}, t), "TYPE_SHAPE_MISMATCH");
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
           dyn::viability_predicates[1].comparison == ">=" &&
           dyn::viability_predicates[2].comparison == "<=" &&
           dyn::viability_predicates[3].comparison == "<=");
    for (std::size_t i = 0; i < bounds.size(); ++i)
      assert(r.value_if()->bounds()[i].canonical() == bounds[i].canonical());
    assert(r.value_if()->metadata().representation == "UnevaluatedPredicateSet");
    assert(r.value_if()->community_state().canonical() == state.canonical());
    assert((r.value_if()->metadata().unresolved ==
            std::vector<std::string>{"UNRES-TIME", "UNRES-L", "UNRES-NORM", "UNRES-MEMORY-NOTATION",
                                     "UNRES-OUTPUT"}));
    assert(r.value_if()->metadata().provenance.canonical() == t.canonical());
    const std::array<std::string_view, 4> expected_ids{"SYM-NMIN", "SYM-LAMBDAMIN", "SYM-DELTAMAX",
                                                       "SYM-MMAX"};
    for (std::size_t i = 0; i < expected_ids.size(); ++i) {
      assert(r.value_if()->bounds()[i].identity == expected_ids[i]);
      assert(r.value_if()->bounds()[i].source_object == "TLC-SO-DYNAMICS-015");
      assert(r.value_if()->bounds()[i].source_relation == "TLC-SR-DYNAMICS-014");
    }
    auto repeated = dyn::UnevaluatedPredicateSet::create(state, bounds, t);
    assert(repeated && repeated.value_if()->canonical() == r.value_if()->canonical());
    auto changed = bounds;
    changed[2].value.payload = "changed opaque bound";
    auto altered = dyn::UnevaluatedPredicateSet::create(state, changed, t);
    roundtrip(altered);
    assert(altered.value_if()->community_state().canonical() == state.canonical());
    for (std::size_t i = 0; i < changed.size(); ++i)
      assert(altered.value_if()->bounds()[i].canonical() == changed[i].canonical());
    assert(altered.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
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
    assert(r.value_if()->metadata().representation == "UnevaluatedIntegralExpression");
    assert((r.value_if()->metadata().unresolved ==
            std::vector<std::string>{"domains_and_convergence", "kernel_parameter_types"}));
    assert(r.value_if()->external_input().canonical() == signal.canonical());
    assert(r.value_if()->kernel().canonical() == kernel.canonical());
    assert(r.value_if()->parameters().size() == 1);
    assert(r.value_if()->parameters()[0].canonical() == p.canonical());
    assert(r.value_if()->metadata().provenance.canonical() == t.canonical());
    auto repeated = dyn::UnevaluatedIntegralExpression::create(signal, kernel, {p}, t);
    assert(repeated && repeated.value_if()->canonical() == r.value_if()->canonical());
    auto changed = kernel;
    changed.value.payload = "opaque kernel replacement";
    auto altered = dyn::UnevaluatedIntegralExpression::create(signal, changed, {p}, t);
    roundtrip(altered);
    assert(altered.value_if()->external_input().canonical() == signal.canonical());
    assert(altered.value_if()->kernel().canonical() == changed.canonical());
    assert(altered.value_if()->parameters()[0].canonical() == p.canonical());
    assert(altered.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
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
    assert(r.value_if()->metadata().representation == "UnevaluatedOperatorApplication");
    assert((
        r.value_if()->metadata().unresolved ==
        std::vector<std::string>{"operator_signatures_absent", "community_symbol_reconciliation"}));
    assert(r.value_if()->operation().canonical() == op.canonical());
    assert(r.value_if()->metadata().provenance.canonical() == t.canonical());
    const std::vector<SourceEntry> args{b, a, b};
    for (std::size_t i = 0; i < args.size(); ++i)
      assert(r.value_if()->arguments()[i].canonical() == args[i].canonical());
    auto repeated = dyn::UnevaluatedOperatorApplication::create(op, args, t);
    assert(repeated && repeated.value_if()->canonical() == r.value_if()->canonical());
    auto changed = args;
    changed[1].value.payload = "opaque replacement";
    auto altered = dyn::UnevaluatedOperatorApplication::create(op, changed, t);
    roundtrip(altered);
    for (std::size_t i = 0; i < args.size(); ++i)
      assert(altered.value_if()->arguments()[i].canonical() == changed[i].canonical());
    assert(altered.value_if()->operation().canonical() == op.canonical());
    assert(altered.value_if()->metadata().canonical() == r.value_if()->metadata().canonical());
    a.value.semantic_type_id = "other";
    code(dyn::UnevaluatedOperatorApplication::create(op, {a}, t), "TYPE_SHAPE_MISMATCH");
    op.identity = "other";
    code(dyn::UnevaluatedOperatorApplication::create(op, {}, t), "UNKNOWN_SOURCE_IDENTIFIER");
  } else
    assert(false);
#ifdef TLLIB_EVIDENCE_COMMIT
  const auto emit = [&](std::initializer_list<std::string_view> suffixes) {
    for (auto suffix : suffixes)
      tllib::test::emit_acceptance("DYN-00" + std::to_string(n) + "-" + std::string(suffix),
                                   "m01_dynamics_" + std::to_string(n));
  };
  switch (n) {
  case 1:
    emit({"NOMINAL", "OPAQUE-BOUNDARY", "UNKNOWN-SOURCE", "TYPE-SHAPE", "UNRESOLVED", "DETERMINISM",
          "METAMORPHIC-OPAQUE", "FORBIDDEN-SEMANTICS"});
    break;
  case 2:
    emit({"NOMINAL", "OPAQUE-EQUATION", "MISSING-SYMBOL", "TYPE-SHAPE", "ORDER", "UNRESOLVED",
          "DETERMINISM", "METAMORPHIC-PAYLOAD", "FORBIDDEN-SEMANTICS"});
    break;
  case 3:
    emit({"NOMINAL", "OPAQUE-STOCHASTICITY", "WRONG-SHAPE", "UNKNOWN-SOURCE", "UNRESOLVED",
          "ROUND-TRIP", "DETERMINISM", "METAMORPHIC-HANDLE", "FORBIDDEN-SEMANTICS"});
    break;
  case 4:
    emit({"NOMINAL", "OPAQUE-KERNEL", "UNKNOWN-PARAMETER", "TYPE-SHAPE", "UNRESOLVED",
          "CONSERVATION", "DETERMINISM", "METAMORPHIC-KERNEL", "FORBIDDEN-SEMANTICS"});
    break;
  case 5:
    emit({"NOMINAL", "OPAQUE-SIGNATURE", "UNKNOWN-OPERATOR", "TYPE-SHAPE", "ORDER", "UNRESOLVED",
          "DETERMINISM", "METAMORPHIC-ARGUMENT", "FORBIDDEN-SEMANTICS"});
    break;
  case 6:
    emit({"NOMINAL", "PARTIAL-CANDIDATE", "EMPTY-CANDIDATE", "UNKNOWN-COMPONENT", "TYPE-SHAPE",
          "CONSERVATION", "UNRESOLVED", "DETERMINISM", "METAMORPHIC-SUBSET",
          "FORBIDDEN-SEMANTICS"});
    break;
  case 7:
    emit({"NOMINAL", "OPAQUE-HINT", "NO-HINT", "WRONG-EXPRESSION-SHAPE", "WRONG-HINT-SHAPE",
          "UNRESOLVED", "CONSERVATION", "DETERMINISM", "METAMORPHIC-HINT", "FORBIDDEN-SEMANTICS"});
    break;
  }
#endif
}
void check_value_record(const core::Result<val::ValueSymbolicRecord>& result,
                        std::string_view feature, std::string_view representation,
                        const std::vector<std::string>& unresolved,
                        const std::vector<SourceEntry>& entries, const shared::Traceability& trace,
                        const shared::SymbolTable& symbols = {}) {
  vround(result);
  const auto& record = *result.value_if();
  assert(record.metadata().feature_id == feature);
  assert(record.metadata().representation == representation);
  assert(record.metadata().unresolved == unresolved);
  assert(record.metadata().assumption_id == "TLC-EA-" + std::string(feature) + "-001");
  assert(record.metadata().provenance.canonical() == trace.canonical());
  assert(record.entries().size() == entries.size());
  for (std::size_t i = 0; i < entries.size(); ++i)
    assert(record.entries()[i].canonical() == entries[i].canonical());
  assert(record.symbols().size() == symbols.size());
  for (const auto& [key, value] : symbols)
    assert(record.symbols().at(key).canonical() == value.canonical());
}
void check_value_repeat(const core::Result<val::ValueSymbolicRecord>& first,
                        const core::Result<val::ValueSymbolicRecord>& second) {
  assert(first && second && first.value_if()->canonical() == second.value_if()->canonical());
}
void values(unsigned n) {
  using V = val::ValueSymbolicRecord;
  auto t = trace("values", val::detail::feature_id(n));
  if (n == 1) {
    auto a = entry(false, 38, 37, "axiom", "A");
    auto b = entry(false, 38, 37, "axiom", "B");
    auto c = entry(false, 38, 37, "axiom", "C");
    b.value.payload = std::string("opaque\0B", 8);
    const std::vector<SourceEntry> entries{a, b, c};
    auto r = V::compile_axiomatic_foundation_constraint_ast(entries, t);
    check_value_record(r, "TLC-FC-09-VALUES-001", "AxiomaticConstraintAst",
                       {"axiom_scientific_status", "constraint_truth_semantics"}, entries, t);
    check_value_repeat(r, V::compile_axiomatic_foundation_constraint_ast(entries, t));
    code(V::compile_axiomatic_foundation_constraint_ast({}, t), "VALUES_EMPTY_STATEMENT_SET");
    code(V::compile_axiomatic_foundation_constraint_ast({a, a}, t),
         "VALUES_DUPLICATE_STATEMENT_IDENTIFIER");
    auto bad = a;
    bad.source_object = "other";
    code(V::compile_axiomatic_foundation_constraint_ast({bad}, t),
         "VALUES_UNKNOWN_SOURCE_IDENTIFIER");
    code(V::compile_axiomatic_foundation_constraint_ast(entries, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-001-NOMINAL", "VALUES-001-EMPTY", "VALUES-001-UNKNOWN", "VALUES-001-DUPLICATE",
          "VALUES-001-ORDER", "VALUES-001-OPAQUE", "VALUES-001-UNRESOLVED",
          "VALUES-001-DETERMINISM", "VALUES-001-NO-INVENTION"})
      tllib::test::emit_acceptance(id, "m01_values_1");
#endif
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
    const std::array<std::string_view, 4> expected_roles{"short_term", "context_orientation",
                                                         "context_hierarchy", "group_impact"};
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
    const std::vector<std::string> unresolved{"state_domains", "initial_conditions",
                                              "solver_and_discretization"};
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
    for (const auto id : {"VALUES-003-NOMINAL", "VALUES-003-MISSING-SOURCE", "VALUES-003-UNBOUND",
                          "VALUES-003-DUPLICATE-ROLE", "VALUES-003-ORDER", "VALUES-003-UNRESOLVED",
                          "VALUES-003-DETERMINISM", "VALUES-003-NO-SOLVER"})
      tllib::test::emit_acceptance(id, "m01_values_3");
#endif
  } else if (n == 4) {
    std::vector<SourceEntry> e{entry(false, 94, 93, "consolidation", "1"),
                               entry(false, 98, 97, "motivation", "2"),
                               entry(false, 101, 100, "collective_feedback", "3")};
    e[0].classification = "consolidation-blocker";
    e[1].classification = "motivation-blocker";
    e[2].classification = "collective-feedback-blocker";
    auto r = V::assemble_deferred_value_dynamics_ast(e, t);
    check_value_record(
        r, "TLC-FC-09-VALUES-004", "DeferredValueDynamicsAst",
        {"consolidation_semantics", "motivation_semantics", "collective_feedback_semantics"}, e, t);
    check_value_repeat(r, V::assemble_deferred_value_dynamics_ast(e, t));
    auto bad = e;
    bad.erase(bad.begin() + 1);
    code(V::assemble_deferred_value_dynamics_ast(bad, t), "VALUES_MISSING_REQUIRED_ROLE");
    bad = e;
    bad[0].role = "motivation";
    code(V::assemble_deferred_value_dynamics_ast(bad, t), "VALUES_SOURCE_ROLE_MISMATCH");
    bad = e;
    bad[0].source_object = "other";
    code(V::assemble_deferred_value_dynamics_ast(bad, t), "VALUES_UNKNOWN_SOURCE_IDENTIFIER");
    code(V::assemble_deferred_value_dynamics_ast(e, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-004-NOMINAL", "VALUES-004-MISSING-ROLE", "VALUES-004-ROLE-MISMATCH",
          "VALUES-004-UNKNOWN", "VALUES-004-ROLE-SEPARATION", "VALUES-004-UNRESOLVED",
          "VALUES-004-DETERMINISM", "VALUES-004-EXTERNAL"})
      tllib::test::emit_acceptance(id, "m01_values_4");
#endif
  } else if (n == 6) {
    auto a = entry(false, 97, 96, "decision", "1");
    auto b = entry(false, 100, 99, "collective", "2");
    a.symbol_references = {"decision-token"};
    const shared::SymbolTable s{{"decision-token", a.value}};
    const std::vector<SourceEntry> e{a, b};
    auto r = V::assemble_value_transformation_ast(e, s, t);
    check_value_record(r, "TLC-FC-09-VALUES-006", "ValueTransformationAst",
                       {"input_output_domains", "evaluation_algorithm"}, e, t, s);
    assert(r.value_if()->entries()[0].source_relation == "TLC-SR-VALUES-096");
    assert(r.value_if()->entries()[1].source_relation == "TLC-SR-VALUES-099");
    check_value_repeat(r, V::assemble_value_transformation_ast(e, s, t));
    code(V::assemble_value_transformation_ast({a}, s, t), "VALUES_MISSING_TRANSFORMATION_BRANCH");
    auto wrong = a;
    wrong.role = "collective";
    code(V::assemble_value_transformation_ast({wrong, b}, s, t), "VALUES_BRANCH_SOURCE_MISMATCH");
    code(V::assemble_value_transformation_ast(e, {}, t), "VALUES_UNBOUND_SYMBOL");
    code(V::assemble_value_transformation_ast(e, s, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-006-NOMINAL", "VALUES-006-MISSING-BRANCH", "VALUES-006-SOURCE-MISMATCH",
          "VALUES-006-UNBOUND", "VALUES-006-BRANCHES", "VALUES-006-UNRESOLVED",
          "VALUES-006-DETERMINISM", "VALUES-006-NO-INVENTION"})
      tllib::test::emit_acceptance(id, "m01_values_6");
#endif
  } else if (n == 8) {
    auto c = entry(false, 41, 40, "claim", "1");
    auto before = c.value, after = c.value;
    before.payload = std::string("before\0", 7);
    after.payload = std::string("after\0", 6);
    auto r = V::compile_fundamental_principle_invariant(before, after, c, t);
    check_value_record(r, "TLC-FC-09-VALUES-008", "FundamentalPrincipleInvariant",
                       {"principle_equality_semantics", "permitted_transformation_scope"}, {c}, t,
                       {{"before", before}, {"after", after}});
    check_value_repeat(r, V::compile_fundamental_principle_invariant(before, after, c, t));
    code(V::compile_fundamental_principle_invariant(before, {}, c, t),
         "VALUES_MISSING_PRINCIPLE_REFERENCE");
    auto bad = c;
    bad.source_relation = "other";
    code(V::compile_fundamental_principle_invariant(before, after, bad, t),
         "VALUES_SOURCE_CLAIM_MISMATCH");
    code(V::compile_fundamental_principle_invariant(before, after, c, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-008-NOMINAL", "VALUES-008-MISSING-REF", "VALUES-008-CLAIM-MISMATCH",
          "VALUES-008-PRESERVE", "VALUES-008-UNRESOLVED", "VALUES-008-DETERMINISM",
          "VALUES-008-NO-EQUALITY"})
      tllib::test::emit_acceptance(id, "m01_values_8");
#endif
  } else if (n == 9) {
    auto c = entry(false, 51, 50, "claim", "1");
    auto perturbation = c.value, radius = c.value;
    perturbation.payload = std::string("delta\0", 6);
    radius.payload = "opaque-radius";
    auto r = V::compile_partial_invariance_predicate(perturbation, radius, c, t);
    check_value_record(r, "TLC-FC-09-VALUES-009", "PartialInvariancePredicate",
                       {"norm_semantics", "relative_order_semantics", "radius_domain"}, {c}, t,
                       {{"perturbation", perturbation}, {"radius", radius}});
    check_value_repeat(r, V::compile_partial_invariance_predicate(perturbation, radius, c, t));
    code(V::compile_partial_invariance_predicate(perturbation, {}, c, t),
         "VALUES_MISSING_RADIUS_SYMBOL");
    code(V::compile_partial_invariance_predicate(perturbation, radius, {}, t),
         "VALUES_MISSING_ORDER_CLAIM");
    auto bad = c;
    bad.source_relation = "other";
    code(V::compile_partial_invariance_predicate(perturbation, radius, bad, t),
         "VALUES_SOURCE_CLAIM_MISMATCH");
    code(V::compile_partial_invariance_predicate(perturbation, radius, c, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-009-NOMINAL", "VALUES-009-MISSING-RADIUS", "VALUES-009-MISSING-ORDER",
          "VALUES-009-CLAIM-MISMATCH", "VALUES-009-PRESERVE", "VALUES-009-UNRESOLVED",
          "VALUES-009-DETERMINISM", "VALUES-009-NO-EVALUATION"})
      tllib::test::emit_acceptance(id, "m01_values_9");
#endif
  } else if (n == 10) {
    std::vector<SourceEntry> e;
    for (auto role : {"invariance", "hierarchy", "motivation", "context", "integration"})
      e.push_back(entry(false, 3, 2, role, role));
    auto r = V::assemble_essential_property_predicates(e, t);
    check_value_record(r, "TLC-FC-09-VALUES-010", "EssentialPropertyPredicateSet",
                       {"property_evaluation_semantics", "cross_property_consistency"}, e, t);
    check_value_repeat(r, V::assemble_essential_property_predicates(e, t));
    auto reverse = e;
    std::reverse(reverse.begin(), reverse.end());
    check_value_repeat(r, V::assemble_essential_property_predicates(reverse, t));
    auto bad = e;
    bad.erase(bad.begin() + 3);
    code(V::assemble_essential_property_predicates(bad, t), "VALUES_MISSING_PROPERTY_KIND");
    bad = e;
    bad.push_back(e[1]);
    code(V::assemble_essential_property_predicates(bad, t), "VALUES_DUPLICATE_PROPERTY_KIND");
    bad = e;
    bad[0].role = "other";
    code(V::assemble_essential_property_predicates(bad, t), "VALUES_UNKNOWN_PROPERTY_KIND");
    code(V::assemble_essential_property_predicates(e, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-010-NOMINAL", "VALUES-010-MISSING", "VALUES-010-DUPLICATE", "VALUES-010-UNKNOWN",
          "VALUES-010-ORDER-SEPARATION", "VALUES-010-UNRESOLVED", "VALUES-010-DETERMINISM",
          "VALUES-010-NO-EVALUATION"})
      tllib::test::emit_acceptance(id, "m01_values_10");
#endif
  } else if (n == 11) {
    auto a = entry(false, 17, 16, "measure", "m");
    auto b = entry(false, 17, 16, "measure", "n");
    a.value.payload = std::string("formula\0scale\0unit\0interpretation", 33);
    const std::vector<SourceEntry> e{a, b};
    auto r = V::declare_quantitative_measure_catalog(e, t);
    check_value_record(r, "TLC-FC-09-VALUES-011", "QuantitativeMeasureCatalog",
                       {"metric_formulas", "scales_and_units", "comparison_semantics"}, e, t);
    check_value_repeat(r, V::declare_quantitative_measure_catalog(e, t));
    assert(!V::declare_quantitative_measure_catalog({}, t));
    code(V::declare_quantitative_measure_catalog({a, a}, t), "VALUES_DUPLICATE_MEASURE_IDENTIFIER");
    auto bad = a;
    bad.value.source_reference.source_path.clear();
    code(V::declare_quantitative_measure_catalog({bad}, t), "VALUES_MISSING_MEASURE_PROVENANCE");
    bad = a;
    bad.source_object = "other";
    code(V::declare_quantitative_measure_catalog({bad}, t), "VALUES_UNKNOWN_SOURCE_IDENTIFIER");
    code(V::declare_quantitative_measure_catalog(e, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id : {"VALUES-011-NOMINAL", "VALUES-011-DUPLICATE", "VALUES-011-PROVENANCE",
                          "VALUES-011-UNKNOWN", "VALUES-011-OPAQUE", "VALUES-011-UNRESOLVED",
                          "VALUES-011-DETERMINISM", "VALUES-011-EXTERNAL"})
      tllib::test::emit_acceptance(id, "m01_values_11");
#endif
  } else if (n == 5) {
    auto a = entry(false, 102, 101, "expression", "a");
    a.value.payload = "dE/dt = beta(t)(1-E)-alpha E";
    auto r = V::compile_axiomatic_dynamics_expression(a, t);
    check_value_record(r, "TLC-FC-09-VALUES-005", "AxiomaticDynamicsExpressionNode",
                       {"axiomatic_dynamics_classification", "evaluation_semantics"}, {a}, t);
    assert(r.value_if()->entries()[0].source_object == "TLC-SO-VALUES-102");
    check_value_repeat(r, V::compile_axiomatic_dynamics_expression(a, t));
    code(V::compile_axiomatic_dynamics_expression(a, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    auto b = a;
    b.source_object = "other";
    code(V::compile_axiomatic_dynamics_expression(b, t), "VALUES_UNEXPECTED_SOURCE_OBJECT");
    b = a;
    b.value.payload = "";
    code(V::compile_axiomatic_dynamics_expression(b, t), "VALUES_EMPTY_EXPRESSION");
    for (const auto malformed : {"x = (y", "x == y", "x = y = z", "= y", "x = ()"}) {
      b.value.payload = malformed;
      code(V::compile_axiomatic_dynamics_expression(b, t), "VALUES_EXPRESSION_PARSE_ERROR");
    }
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id : {"VALUES-005-NOMINAL", "VALUES-005-EMPTY", "VALUES-005-SOURCE",
                          "VALUES-005-PARSE", "VALUES-005-SEPARATION", "VALUES-005-UNRESOLVED",
                          "VALUES-005-DETERMINISM", "VALUES-005-NO-EVALUATION"})
      tllib::test::emit_acceptance(id, "m01_values_5");
#endif
  } else if (n == 7) {
    auto a = entry(false, 61, 60, "domain_expression", "a");
    a.value.payload = "U = {(s,d,c,t,e) | predicates}";
    const std::vector<std::string> tuple{"s", "d", "c", "t", "e"};
    a.symbol_references = tuple;
    std::vector<SourceEntry> preds;
    for (const auto& name : tuple)
      preds.push_back(entry(false, 61, 60, name, name));
    auto r = V::compile_validity_domain_membership_ast(a, tuple, preds, t);
    std::vector<SourceEntry> entries{a};
    entries.insert(entries.end(), preds.begin(), preds.end());
    check_value_record(r, "TLC-FC-09-VALUES-007", "ValidityDomainMembershipAst",
                       {"carrier_set_definitions", "membership_evaluation_policy"}, entries, t);
    check_value_repeat(r, V::compile_validity_domain_membership_ast(a, tuple, preds, t));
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
    for (const auto malformed : {"U = {(s,d", "U == {s}", "U = {s} = V", "U = {}"}) {
      a.value.payload = malformed;
      code(V::compile_validity_domain_membership_ast(a, tuple, preds, t),
           "VALUES_EXPRESSION_PARSE_ERROR");
    }
    a.value.payload = "U = {(s,d,c,t,e) | p(s)=q(s)}";
    entries[0] = a;
    check_value_record(V::compile_validity_domain_membership_ast(a, tuple, preds, t),
                       "TLC-FC-09-VALUES-007", "ValidityDomainMembershipAst",
                       {"carrier_set_definitions", "membership_evaluation_policy"}, entries, t);
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-007-NOMINAL", "VALUES-007-MISSING-COMPONENT", "VALUES-007-UNKNOWN-PREDICATE",
          "VALUES-007-PARSE", "VALUES-007-ORDER", "VALUES-007-UNRESOLVED", "VALUES-007-DETERMINISM",
          "VALUES-007-NO-MEMBERSHIP-EVAL"})
      tllib::test::emit_acceptance(id, "m01_values_7");
#endif
  } else if (n == 12) {
    auto a = entry(false, 37, 36, "space", "a"), b = entry(false, 37, 36, "space", "b"),
         e = entry(false, 37, 36, "association", "edge");
    e.symbol_references = {"b", "a"};
    auto r = V::declare_value_space_structure({b, a}, {e}, t);
    check_value_record(r, "TLC-FC-09-VALUES-012", "ValueSpaceStructure",
                       {"space_dimensions", "topology_and_metric", "edge_semantics"}, {b, a, e}, t);
    check_value_repeat(r, V::declare_value_space_structure({b, a}, {e}, t));
    code(V::declare_value_space_structure({a, a}, {}, t), "VALUES_DUPLICATE_SPACE_IDENTIFIER");
    code(V::declare_value_space_structure({a}, {e}, t), "VALUES_EDGE_ENDPOINT_MISSING");
    code(V::declare_value_space_structure({a, b}, {e}, t, true), "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    auto bad = e;
    bad.role = "unknown";
    code(V::declare_value_space_structure({a, b}, {bad}, t), "VALUES_UNKNOWN_STRUCTURE_EDGE");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id : {"VALUES-012-NOMINAL", "VALUES-012-DUPLICATE", "VALUES-012-ENDPOINT",
                          "VALUES-012-EDGE-KIND", "VALUES-012-SEPARATION", "VALUES-012-UNRESOLVED",
                          "VALUES-012-DETERMINISM", "VALUES-012-NO-GEOMETRY"})
      tllib::test::emit_acceptance(id, "m01_values_12");
#endif
  } else if (n == 13) {
    const std::vector<SourceEntry> e{
        entry(false, 9, 8, "professional", "1"), entry(false, 43, 42, "decision_weight", "2"),
        entry(false, 46, 45, "transmission_system", "3"), entry(false, 73, 72, "numeric", "4")};
    auto r = V::bind_value_function_operator_descriptors(e, t);
    check_value_record(r, "TLC-FC-09-VALUES-013", "ValueOperatorRegistry",
                       {"operator_signatures", "numeric_representation", "return_semantics"}, e, t);
    check_value_repeat(r, V::bind_value_function_operator_descriptors(e, t));
    code(V::bind_value_function_operator_descriptors(e, t, true),
         "UNRESOLVED_SCIENTIFIC_SEMANTICS");
    auto bad = e;
    bad.pop_back();
    code(V::bind_value_function_operator_descriptors(bad, t), "VALUES_MISSING_OPERATOR_ROLE");
    bad = e;
    bad.push_back(e[0]);
    code(V::bind_value_function_operator_descriptors(bad, t), "VALUES_DUPLICATE_OPERATOR_ROLE");
    bad = e;
    bad[0].source_relation = "other";
    code(V::bind_value_function_operator_descriptors(bad, t), "VALUES_DESCRIPTOR_SOURCE_MISMATCH");
#ifdef TLLIB_EVIDENCE_COMMIT
    for (const auto id :
         {"VALUES-013-NOMINAL", "VALUES-013-MISSING", "VALUES-013-DUPLICATE",
          "VALUES-013-SOURCE-MISMATCH", "VALUES-013-OPAQUE", "VALUES-013-UNRESOLVED",
          "VALUES-013-DETERMINISM", "VALUES-013-NO-INVOKE"})
      tllib::test::emit_acceptance(id, "m01_values_13");
#endif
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
