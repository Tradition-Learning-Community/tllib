#ifdef TLLIB_EVIDENCE_COMMIT
#include "../acceptance_evidence.hpp"
#endif
#include <cassert>
#include "pinned_artifacts.hpp"
#include <tllib/domains/community/specification.hpp>
#include <tllib/domains/disciple/deferred.hpp>
#include <tllib/domains/huit_dimensions/equations.hpp>
#include <tllib/domains/invariants/collective_ethics.hpp>
using namespace tllib;
namespace dis = domains::disciple;
namespace com = domains::community;
namespace huit = domains::huit_dimensions;
namespace inv = domains::invariants;
shared::ScientificReference ref(std::string path) {
  return {std::move(path), {}, {}, {}, {}, {}};
}
shared::Traceability trace(const std::array<std::vector<std::string>, 8>& paths) {
  shared::Traceability t;
  for (std::size_t i = 0; i < paths.size(); ++i)
    for (const auto& p : paths[i])
      t.categories[i].push_back(ref(p));
  return t;
}
shared::OpaqueValue opaque(std::string type, shared::ScientificReference r,
                           std::string p = std::string("opaque\0bytes", 12)) {
  return {std::move(type), std::move(p), std::move(r), {}};
}
shared::UnresolvedItem unresolved(std::string id, shared::ScientificReference r) {
  return {std::move(id), "source_unresolved", std::move(r), "scientific_execution",
          shared::UnresolvedStatus::preserved_unresolved};
}
template <class R> void code(const core::Result<R>& r, std::string_view expected) {
  assert(!r && r.error_if()->stable_code == expected);
}
// Independent locked candidate-IR fixtures: do not derive expected IDs from implementation.
struct DiscipleOracle {
  std::vector<shared::ScientificReference> references;
  std::vector<std::string> relations;
  std::string operation_id, behavior, representation;
};
DiscipleOracle disciple_oracle(unsigned n) {
  switch (n) {
  case 3:
    return {{
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-037",
              "Structure interne du Disciple (8‑uplet)",
              "Générateur d’identité émergente $\\mathcal{G}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{81, 83}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-053",
              "Équations dynamiques du Disciple",
              "Dynamique de génération d’identité",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{162, 164}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-054",
              "Équations dynamiques du Disciple",
              "Évolution de la réceptivité",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{170, 172}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-060",
              "Limites et capacités du Disciple",
              "Bornes supérieures de transformation",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{198, 200}}},
            {"TLC-SR-DISCIPLE-036", "TLC-SR-DISCIPLE-052", "TLC-SR-DISCIPLE-053", "TLC-SR-DISCIPLE-059"},
            "TLC-FC-01-DISCIPLE-003-OP-UNRESOLVED",
            "Evaluate the evolution laws expressed by the cited differential or stochastic equations.",
            "deferred_computational_operation"};
  case 4:
    return {{
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-052",
              "Équations dynamiques du Disciple",
              "Évolution par trajectoire $\\mathcal{T}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{152, 158}}},
            {"TLC-SR-DISCIPLE-051"},
            "",
            "",
            "blocked_structural_descriptor"};
  case 5:
    return {{
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-031",
              "Structure interne du Disciple (8‑uplet)",
              std::nullopt,
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{17, 19}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-034",
              "Structure interne du Disciple (8‑uplet)",
              "Système de réceptivité adaptative $\\mathcal{R}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{50, 52}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-035",
              "Structure interne du Disciple (8‑uplet)",
              "Système de trajectoire dynamique $\\mathcal{T}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{61, 63}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-036",
              "Structure interne du Disciple (8‑uplet)",
              "Processeur de feedback intégré $\\mathcal{F}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{73, 75}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-039",
              "Structure interne du Disciple (8‑uplet)",
              "Contrôleur de cohérence interne $\\mathcal{C}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{102, 104}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-055",
              "Équations dynamiques du Disciple",
              "Traitement du feedback",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{176, 178}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-056",
              "Limites et capacités du Disciple",
              "Horizon d’apprentissage",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{185, 187}}},
            {"TLC-SR-DISCIPLE-030", "TLC-SR-DISCIPLE-033", "TLC-SR-DISCIPLE-034", "TLC-SR-DISCIPLE-035", "TLC-SR-DISCIPLE-038", "TLC-SR-DISCIPLE-054", "TLC-SR-DISCIPLE-055"},
            "TLC-FC-01-DISCIPLE-005-OP-UNRESOLVED",
            "Evaluate the transformations expressed by the cited equations once their mathematical contract is selected.",
            "deferred_computational_operation"};
  case 8:
    return {{
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-010",
              "Structure interne du Disciple (8‑uplet)",
              "Opérateur d’actualisation progressive $\\mathcal{A}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{91, 92}},
             {"maths/01-disciple/disciple.md", "TLC-SO-DISCIPLE-038",
              "Structure interne du Disciple (8‑uplet)",
              "Opérateur d’actualisation progressive $\\mathcal{A}$",
              "68a4d4c728bab655631543b3e1788d4f0da31e8e", shared::LineRange{94, 96}}},
            {"TLC-SR-DISCIPLE-009", "TLC-SR-DISCIPLE-037"},
            "",
            "",
            "structural_operator_descriptor"};
  default:
    assert(false);
    return {};
  }
}
void disciple(unsigned n) {
  const auto oracle = disciple_oracle(n);
  const auto& refs = oracle.references;
  auto t = trace(dis::detail::paths(n));
  dis::DeferredEvidence e{dis::detail::feature(n),
                          refs,
                          {opaque("OpaqueInput", refs.front())},
                          unresolved(dis::detail::unresolved_id(n), refs.front()),
                          t};
  using R = dis::DeferredScientificOperation;
  auto call = [&](dis::DeferredEvidence evidence, bool execute = false) {
    switch (n) {
    case 3:
      return R::prepare_deferred_dynamics(std::move(evidence), execute);
    case 4:
      return R::describe_blocked_dynamics(std::move(evidence), execute);
    case 5:
      return R::prepare_deferred_equation(std::move(evidence), execute);
    default:
      return R::describe_structural_operator(std::move(evidence), execute);
    }
  };
  auto r = call(e);
  assert(r && !r.value_if()->executable());
  assert(r.value_if()->evidence().opaque_inputs.front().canonical() ==
         e.opaque_inputs.front().canonical());
  auto bytes = r.value_if()->canonical();
  auto back = R::from_wire(bytes, n);
  assert(back && back.value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  assert(r.value_if()->evidence().references == refs);
  assert(r.value_if()->source_relations() == oracle.relations);
  assert(r.value_if()->operation_id() == oracle.operation_id);
  assert(r.value_if()->operation_status() == "unresolved");
  assert(r.value_if()->behavior() == oracle.behavior);
  assert(r.value_if()->representation() == oracle.representation);
  assert(r.value_if()->evidence().traceability.canonical() == t.canonical());
  assert(r.value_if()->evidence().unresolved.canonical() == e.unresolved.canonical());
  const std::vector<std::string> dependencies =
      n == 4 ? std::vector<std::string>{"TLC-FC-01-DISCIPLE-009", "TLC-DDEP-DISCIPLE-MASTER-002"}
             : std::vector<std::string>{"TLC-FC-01-DISCIPLE-009"};
  assert(r.value_if()->dependencies() == dependencies);
  const std::string scope = n == 4 ? "symbol_only;blocks_execution_only" : "";
  assert(r.value_if()->master_dependency_scope() == scope);
  auto repeated = call(e);
  assert(repeated && repeated.value_if()->canonical() == bytes);
  shared::wire::Writer expected(e.feature_id);
  expected.add(oracle.representation);
  expected.add(oracle.operation_id);
  expected.add("unresolved");
  expected.add(oracle.behavior);
  expected.sequence(refs);
  expected.sequence(e.opaque_inputs);
  expected.add(e.unresolved.canonical());
  expected.add(t.canonical());
  shared::detail::write_strings(expected, oracle.relations);
  shared::detail::write_strings(expected, dependencies);
  expected.add(scope);
  assert(bytes == expected.data);
  code(call(e, true), n == 4 ? "DISCIPLE_UNRESOLVED_SEMANTICS" : "DISCIPLE_UNRESOLVED_OPERATION");
  auto bad = e;
  bad.feature_id = "wrong";
  code(call(bad), "DISCIPLE_INVALID_FEATURE_ID");
  bad = e;
  bad.traceability.categories[2].clear();
  code(call(bad), "DISCIPLE_MISSING_SOURCE_ARTIFACT");
  bad = e;
  bad.references[0].line_range = shared::LineRange{1, 1};
  code(call(bad), "DISCIPLE_SOURCE_REFERENCE_MISMATCH");
  bad = e;
  bad.unresolved.status = shared::UnresolvedStatus::external_provider_required;
  code(call(bad), "DISCIPLE_SOURCE_REFERENCE_MISMATCH");
#ifdef TLLIB_EVIDENCE_COMMIT
  for (unsigned i = 1; i <= (n == 8 ? 6u : 7u); ++i) {
    const auto id = "TLC-FC-01-DISCIPLE-00" + std::to_string(n) + "-AT-00" + std::to_string(i);
    tllib::test::emit_acceptance(id, "m01_disciple_" + std::to_string(n));
  }
#endif
}
void community(unsigned n) {
  auto t = trace(com::detail::paths(n));
  t.categories[0][0].line_range = n == 3 ? shared::LineRange{67, 134} : shared::LineRange{49, 76};
  std::vector<shared::UnresolvedItem> u;
  for (auto id : com::detail::unresolved_ids())
    u.push_back(unresolved(id, t.categories[0][0]));
  com::SpecificationRequest e{com::detail::feature(n),
                              "describe_feature_specification",
                              {opaque("OpaqueInput", t.categories[0][0])},
                              {}};
  using R = com::CommunitySpecificationResult;
  auto call = [&](com::SpecificationRequest v, shared::Traceability a,
                  std::vector<shared::UnresolvedItem> b) {
    return n == 3 ? R::process_003(std::move(v), std::move(a), std::move(b))
                  : R::process_004(std::move(v), std::move(a), std::move(b));
  };
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_before = tllib::test::read_pinned_chain(e.feature_id, "community", t);
#endif
  auto r = call(e, t, u);
  const std::vector<std::string> objects =
      n == 3 ? std::vector<std::string>{"TLC-SO-COMMUNITY-029", "TLC-SO-COMMUNITY-040",
                                       "TLC-SO-COMMUNITY-044"}
             : std::vector<std::string>{"TLC-SO-COMMUNITY-027", "TLC-SO-COMMUNITY-028",
                                       "TLC-SO-COMMUNITY-030"};
  assert(r && r.value_if()->unresolved().size() == 29);
  assert(r.value_if()->feature_id() == "TLC-FC-02-COMMUNITY-00" + std::to_string(n));
  assert(r.value_if()->state() == "completed" && r.value_if()->status() == "preserved_unresolved");
  assert(r.value_if()->deterministic_serialization() && r.value_if()->dependencies().empty());
  assert(r.value_if()->source_objects() == objects);
  assert(r.value_if()->source_artifacts().canonical() == t.canonical());
  assert(r.value_if()->traceability().canonical() == t.canonical());
  assert(r.value_if()->opaque_values().size() == 1);
  assert(r.value_if()->opaque_values()[0].canonical() == e.opaque_values[0].canonical());
  for (std::size_t i = 0; i < u.size(); ++i)
    assert(r.value_if()->unresolved()[i].canonical() == u[i].canonical());
  auto bytes = r.value_if()->canonical();
  auto repeated = call(e, t, u);
  assert(repeated && repeated.value_if()->canonical() == bytes);
  shared::wire::Writer expected(e.feature_id);
  expected.add("preserved_unresolved");
  shared::detail::write_strings(expected, objects);
  expected.sequence(e.opaque_values);
  expected.sequence(u);
  expected.add(t.canonical());
  assert(bytes == expected.data);
  assert(R::from_wire(bytes, n));
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  auto bad = e;
  bad.feature_id = "other";
  code(call(bad, t, u), "COMMUNITY_ERR_FEATURE_ID_MISMATCH");
  bad = e;
  bad.operation = "request_scientific_execution";
  code(call(bad, t, u), "COMMUNITY_ERR_UNSUPPORTED_EXECUTION_REQUEST");
  bad = e;
  bad.operation = "validate_feature_specification";
  bad.supplied_source_references = t;
  assert(call(bad, t, u).value_if()->canonical() == bytes);
  auto uu = u;
  uu[0].unresolved_id = "other";
  code(call(e, t, uu), "COMMUNITY_ERR_UNRESOLVED_NOT_PRESERVED");
  uu = u;
  std::swap(uu[0], uu[1]);
  code(call(e, t, uu), "COMMUNITY_ERR_UNRESOLVED_NOT_PRESERVED");
  auto tt = t;
  tt.categories[2].clear();
  code(call(e, tt, u), "COMMUNITY_ERR_SOURCE_ARTIFACT_MISSING");
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_after = tllib::test::read_pinned_chain(
      e.feature_id, "community", r.value_if()->source_artifacts());
  assert(pinned_after.bytes == pinned_before.bytes);
  const auto& ir = pinned_after.bytes[2];
  tllib::test::require_tokens(ir, {"source_contract_preserved: true", "source_ir_preserved: true",
                                    "scientific_source_modified: false"});
  auto pos = ir.find("source_objects:");
  assert(pos != std::string::npos);
  for (const auto& object : objects) {
    pos = ir.find(object, pos);
    assert(pos != std::string::npos);
    pos += object.size();
  }
#ifdef TLLIB_EVIDENCE_COMMIT
  tllib::test::emit_acceptance("COMMUNITY-00" + std::to_string(n) + "-OR-004",
                               "m01_community_" + std::to_string(n));
#endif
#endif
#ifdef TLLIB_EVIDENCE_COMMIT
  // OR-009 tests transport metadata key ordering, outside this typed native request.
  for (auto suffix : {"001", "002", "003", "005", "006", "007", "008", "010"})
    tllib::test::emit_acceptance("COMMUNITY-00" + std::to_string(n) + "-OR-" + suffix,
                                 "m01_community_" + std::to_string(n));
#endif
}
void equations() {
  auto t = trace(huit::detail::paths());
  std::vector<shared::UnresolvedItem> u;
  for (auto id : huit::detail::unresolved_ids())
    u.push_back(unresolved(id, huit::detail::reference(true)));
  huit::EquationEvidence e{
      {{"principle_message_equation", opaque("OpaqueLimitEquation", huit::detail::reference(true))},
       {"just_mean_equation", opaque("OpaqueArgminEquation", huit::detail::reference(false))}},
      t,
      u,
      {"TLC-EA-HUIT-006-001"}};
  using R = huit::SymbolicEquationSet;
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_before = tllib::test::read_pinned_chain(
      "TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006", "huit-dimensions", t);
#endif
  auto r = R::bind_symbolic_equation_definitions(e);
  assert(r);
  const auto& actual = r.value_if()->evidence();
  assert(actual.equations.size() == 2);
  assert(actual.equations.at("principle_message_equation").semantic_type_id == "OpaqueLimitEquation");
  assert(actual.equations.at("just_mean_equation").semantic_type_id == "OpaqueArgminEquation");
  assert(actual.traceability.canonical() == t.canonical());
  assert(actual.assumption_refs == e.assumption_refs);
  assert(actual.unresolved_refs.size() == 8);
  for (std::size_t i = 0; i < u.size(); ++i)
    assert(actual.unresolved_refs[i].canonical() == u[i].canonical());
  for (const auto& [role, payload] : e.equations)
    assert(actual.equations.at(role).canonical() == payload.canonical());
  assert(r.value_if()->scientific_evaluation() == "not_performed");
  auto bytes = r.value_if()->canonical();
  auto decoded = R::from_wire(bytes);
  assert(decoded && decoded.value_if()->canonical() == bytes);
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1)));
  auto repeat = R::bind_symbolic_equation_definitions(e);
  assert(repeat && repeat.value_if()->canonical() == bytes);
  auto reordered = e;
  reordered.equations.clear();
  reordered.equations.emplace("just_mean_equation", e.equations.at("just_mean_equation"));
  reordered.equations.emplace("principle_message_equation",
                              e.equations.at("principle_message_equation"));
  auto reordered_result = R::bind_symbolic_equation_definitions(reordered);
  assert(reordered_result && reordered_result.value_if()->canonical() == bytes);
  auto missing = e;
  missing.equations.erase("principle_message_equation");
  code(R::bind_symbolic_equation_definitions(missing), "FAIL_HUIT_006_MISSING_TRACE");
  auto similar = e;
  similar.equations.at("principle_message_equation").payload = "x + x";
  similar.equations.at("just_mean_equation").payload = "2*x";
  auto preserved = R::bind_symbolic_equation_definitions(similar);
  assert(preserved && preserved.value_if()->scientific_evaluation() == "not_performed");
  for (const auto& [role, payload] : similar.equations)
    assert(preserved.value_if()->evidence().equations.at(role).canonical() == payload.canonical());
  code(R::bind_symbolic_equation_definitions(e, true), "FAIL_HUIT_006_OPERATION");
  auto bad = e;
  bad.equations["just_mean_equation"].source_reference = huit::detail::reference(true);
  code(R::bind_symbolic_equation_definitions(bad), "FAIL_HUIT_006_OPERATION");
  bad = e;
  bad.unresolved_refs.pop_back();
  code(R::bind_symbolic_equation_definitions(bad), "FAIL_HUIT_006_MISSING_TRACE");
  code(R::bind_symbolic_equation_definitions(e, false, true), "FAIL_HUIT_006_SCIENTIFIC_INVENTION");
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_after = tllib::test::read_pinned_chain(
      "TLC-FC-03-HUIT-DIMENSIONS-DE-TL-006", "huit-dimensions", actual.traceability);
  assert(pinned_before.bytes == pinned_after.bytes);
  const std::vector<std::string> ids{
      "TLC-UNRES-HUIT-006-TYPE", "TLC-UNRES-HUIT-006-SIGNATURE", "TLC-UNRES-HUIT-006-UNITS",
      "TLC-UNRES-HUIT-006-ORDER", "TLC-UNRES-HUIT-006-AGGREGATION",
      "TLC-UNRES-HUIT-006-NUMERICS", "TLC-UNRES-HUIT-006-ORACLE", "TLC-UNRES-HUIT-006-BOUNDARY"};
  for (std::size_t j = 0; j < 4; ++j) {
    const auto& artifact = pinned_after.bytes[j];
    tllib::test::require_tokens(artifact, {"principle_message_equation", "just_mean_equation",
        "OpaqueLimitEquation", "OpaqueArgminEquation", "SymbolicEquationSet",
        "FAIL-HUIT-006-MISSING-TRACE", "FAIL-HUIT-006-OPERATION",
        "FAIL-HUIT-006-SCIENTIFIC-INVENTION"});
    for (const auto& id : ids)
      tllib::test::require_tokens(artifact, {id});
  }
  for (std::size_t j = 0; j < ids.size(); ++j)
    assert(actual.unresolved_refs[j].unresolved_id == ids[j]);
  tllib::test::require_tokens(pinned_after.bytes[0], {"ready_for_production_implementation: false"});
  tllib::test::require_tokens(pinned_after.bytes[2], {"scientific_execution_ready: false"});
  tllib::test::require_tokens(pinned_after.bytes[5], {"HD-006-CONFORMANCE"});
#ifdef TLLIB_EVIDENCE_COMMIT
  tllib::test::emit_acceptance("HD-006-CONFORMANCE", "m01_huit_6");
#endif
#endif
#ifdef TLLIB_EVIDENCE_COMMIT
  for (auto id : {"HD-006-NOMINAL", "HD-006-MISSING", "HD-006-ALIAS", "HD-006-TYPES",
                  "HD-006-CARDINALITY", "HD-006-OPAQUE", "HD-006-UNRESOLVED",
                  "HD-006-DETERMINISM", "HD-006-METAMORPHIC", "HD-006-NO-EVAL",
                  "HD-006-NO-SIMPLIFY"})
    tllib::test::emit_acceptance(id, "m01_huit_6");
#endif
}
void ethics() {
  auto t = trace(inv::detail::paths());
  auto v = opaque("OpaqueSymbolId", t.categories[0][0], "symbol");
  auto symbol = [&](std::string value) {
    return opaque("OpaqueSymbolId", t.categories[0][0], std::move(value));
  };
  inv::CollectiveEthicsEvidence e{std::string(inv::feature_id),
                                  "deferred_for_targeted_extraction",
                                  inv::detail::ids(),
                                  {"TLC-EA-INVARIANTS-006-001"},
                                  {},
                                  t,
                                  {symbol("space"), symbol("metric"), symbol("curvature"),
                                   symbol("dimension"), symbol("differential"), symbol("time"),
                                   symbol("gradient")},
                                  {v}};
  using R = inv::SymbolicCollectiveEthicsInvariant;
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_before = tllib::test::read_pinned_chain(
      e.feature_id, "invariants", e.source_references);
#endif
  auto r = R::construct_collective_ethics_invariant_expression(e);
  assert(r);
  const auto& roots = r.value_if()->roots();
  auto shape = [&](const auto& self, const inv::EthicsNode& node) -> std::string {
    assert(!node.evaluated());
    const auto source = node.source_reference();
    assert(source.source_path == "maths/04-invariants/invariants.md");
    assert(source.object_id == "TLC-SO-INVARIANTS-013");
    const shared::LineRange expected_range{114, 126};
    assert(source.line_range == expected_range);
    assert(source.source_commit == "68a4d4c728bab655631543b3e1788d4f0da31e8e");
    if (node.symbol) {
      assert(node.kind == "symbol" && node.children.empty());
      bool exact = false;
      for (auto* input : e.symbols.values())
        exact = exact || input->canonical() == node.symbol->canonical();
      assert(exact);
      return node.symbol->payload;
    }
    std::string result = node.kind;
    if (!node.children.empty()) {
      result += "(";
      for (std::size_t i = 0; i < node.children.size(); ++i) {
        if (i)
          result += ",";
        result += self(self, node.children[i]);
      }
      result += ")";
    }
    return result;
  };
  assert(shape(shape, roots[0]) ==
         "integral(space,multiply(apply(curvature,metric),sqrt(det(metric))),"
         "differential(dimension,differential))");
  assert(shape(shape, roots[1]) == "equals(derivative(collective_ethics_invariant,time),zero)");
  assert(shape(shape, roots[2]) == "equals(apply(gradient,collective_ethics_invariant),zero)");
  assert(r.value_if()->evidence().catalogue_status == "deferred_for_targeted_extraction");
  assert(r.value_if()->evidence().assumption_refs == e.assumption_refs);
  assert(r.value_if()->evidence().unresolved_refs.empty());
  assert(r.value_if()->evidence().source_references.canonical() == t.canonical());
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes));
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1)));
  code(R::construct_collective_ethics_invariant_expression(e, true),
       "ScientificEvaluationProhibited");
  auto bad = e;
  bad.symbols.metric_symbol.payload.clear();
  code(R::construct_collective_ethics_invariant_expression(bad), "MissingRequiredSymbol");
  bad = e;
  bad.symbols.metric_symbol.payload = " \t\n";
  code(R::construct_collective_ethics_invariant_expression(bad), "MissingRequiredSymbol");
  bad = e;
  bad.symbols.metric_symbol.semantic_type_id = "OpaqueScalar";
  code(R::construct_collective_ethics_invariant_expression(bad), "MissingRequiredSymbol");
  bad = e;
  bad.evidence_ids.pop_back();
  code(R::construct_collective_ethics_invariant_expression(bad), "MissingCollectiveEthicsEvidence");
  bad = e;
  bad.catalogue_status = "approved";
  code(R::construct_collective_ethics_invariant_expression(bad), "PreservationViolation");
  auto repeat = R::construct_collective_ethics_invariant_expression(e);
  assert(repeat && repeat.value_if()->canonical() == bytes);
#ifdef TLLIB_M01_SPEC_ROOT
  const auto pinned_after = tllib::test::read_pinned_chain(
      e.feature_id, "invariants", r.value_if()->evidence().source_references);
  assert(pinned_before.bytes == pinned_after.bytes);
  const std::array<std::string, 3> templates{
      "integral(value_space_symbol,multiply(apply(scalar_curvature_operator_symbol,metric_symbol),"
      "sqrt(det(metric_symbol))),differential(dimension_symbol,differential_symbol))",
      "equals(derivative(collective_ethics_invariant,time_symbol),zero)",
      "equals(apply(gradient_operator_symbol,collective_ethics_invariant),zero)"};
  for (auto j : {0u, 1u, 2u, 3u, 4u, 5u}) {
    const auto compact = tllib::test::without_ascii_whitespace(pinned_after.bytes[j]);
    for (const auto& expression : templates)
      tllib::test::require_tokens(compact, {expression});
  }
  for (auto j : {0u, 1u, 2u, 3u}) {
    const auto& artifact = pinned_after.bytes[j];
    tllib::test::require_tokens(artifact, {"CollectiveEthicsExpressionSymbols",
                                          "SymbolicCollectiveEthicsInvariant",
                                          "MissingRequiredSymbol", "MissingCollectiveEthicsEvidence"});
  }
  for (auto j : {0u, 1u, 3u})
    tllib::test::require_tokens(pinned_after.bytes[j],
                                {"construct_collective_ethics_invariant_expression"});
  // The optimized IR names the three AST construction operations independently.
  tllib::test::require_tokens(pinned_after.bytes[2],
                              {"construct_integral_ast", "construct_time_conservation_ast",
                               "construct_gradient_conservation_ast"});
  for (auto j : {0u, 1u, 2u}) {
    tllib::test::require_tokens(pinned_after.bytes[j], {"TLC-EA-INVARIANTS-006-001",
                                                        "deferred_for_targeted_extraction"});
  }
  for (auto j : {2u, 3u})
    tllib::test::require_tokens(pinned_after.bytes[j], {"ScientificEvaluationProhibited",
                                                        "PreservationViolation"});
  tllib::test::require_tokens(pinned_after.bytes[0], {"ready_for_production_implementation: false"});
  tllib::test::require_tokens(pinned_after.bytes[2], {"production_scientific_execution: not_ready"});
  tllib::test::require_tokens(pinned_after.bytes[5], {"INV006-ACCEPT-CONFORMANCE"});
#ifdef TLLIB_EVIDENCE_COMMIT
  tllib::test::emit_acceptance("INV006-ACCEPT-CONFORMANCE", "m01_invariants_6");
#endif
#endif
#ifdef TLLIB_EVIDENCE_COMMIT
  for (auto id : {"INV006-ACCEPT-NOMINAL", "INV006-ACCEPT-SHAPE",
                  "INV006-ACCEPT-MISSING-SYMBOL", "INV006-ACCEPT-MISSING-EVIDENCE",
                  "INV006-ACCEPT-OPAQUE", "INV006-ACCEPT-NO-EVALUATION",
                  "INV006-ACCEPT-NO-SIMPLIFICATION", "INV006-ACCEPT-DETERMINISM",
                  "INV006-ACCEPT-RESERVATIONS"})
    tllib::test::emit_acceptance(id, "m01_invariants_6");
#endif
}
int main(int argc, char** argv) {
  assert(argc == 3);
  std::string_view d = argv[1];
  unsigned n = static_cast<unsigned>(std::stoul(argv[2]));
  if (d == "disciple")
    disciple(n);
  else if (d == "community")
    community(n);
  else if (d == "huit")
    equations();
  else if (d == "invariants")
    ethics();
  else
    assert(false);
}
