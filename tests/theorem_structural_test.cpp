#include "acceptance_evidence.hpp"
#include "m01_structures/pinned_artifacts.hpp"
#include <cassert>
#include <tllib/domains/contextual_examination.hpp>
#include <tllib/domains/theorems/structural.hpp>
using namespace tllib::domains::theorems;
OpaqueValue opaque(std::size_t a = 20, std::size_t b = 20) {
  return {"opaque",
          std::string("\0?", 2),
          {"maths/06-theorems/theorems.md",
           {},
           {},
           {},
           std::string(tllib::generated::specs_commit),
           tllib::shared::LineRange{a, b}},
          {}};
}
// Exercise the actual catalogue-mode boundary, not a hypothetical proof engine.
void refuse_evaluation(const std::string& feature, const OpaqueValue& property) {
  using namespace tllib;
  using namespace tllib::examination;
  auto id = core::FeatureId::parse(feature);
  auto snapshot = core::Fingerprint::parse(generated::specs_commit);
  assert(id && snapshot);
  const auto& ref = property.source_reference;
  const auto fid = *id.value_if();
  const auto pin = *snapshot.value_if();
  const Scope scope{fid, pin, {1, 0, 0}, ref, ref, ref, ref, "fixture", {}};
  Request request{scope, core::ExecutionStatus::structural_only, Mode::evaluate, property};
  int calls = 0;
  auto result = examine_local_predicate(request, request.scope, ref, [&]() -> core::Result<bool> {
    ++calls;
    return true;
  });
  assert(!result && result.error_if()->stable_code == "EXAMINATION_EXECUTION_FORBIDDEN");
  assert(calls == 0);
}
template <class T> void expect_error(const Result<T>& result, std::string_view code) {
  assert(!result && !result.value_if() && result.error_if());
  assert(result.error_if()->stable_code == code);
}
#ifdef TLLIB_M01_SPEC_ROOT
void check_pinned_proof(const DeclarationMetadata& metadata, std::string_view proof) {
  const auto path = std::filesystem::path(TLLIB_M01_SPEC_ROOT) / "registry" / "optimized-ir" /
                    "theorems" / metadata.feature_id / "ir.yaml";
  std::ifstream input(path, std::ios::binary);
  assert(input.is_open());
  const std::string source{std::istreambuf_iterator<char>(input),
                           std::istreambuf_iterator<char>()};
  assert(metadata.proof_status == "partial");
  assert(metadata.formalization == "not_formalized");
  assert(metadata.proof_reference == proof);
  tllib::test::require_tokens(source,
                              {"associated_result_status: partial",
                               "formalization_status: not_formalized",
                               "proof_reference: " + std::string(proof),
                               "proof_verification_performed: false"});
  if (metadata.feature_id.ends_with("007"))
    tllib::test::require_tokens(
        source, {"unresolved_propagated: [TLC-UT-THEOREMS-002, TLC-UT-THEOREMS-003, TLC-UT-THEOREMS-004]"});
}
#endif
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string n = argv[1];
  if (n == "001") {
    const auto axiom = opaque(), experience = opaque();
    const std::vector<std::string> clauses{"bounded-energy", "controlled-variation",
                                           "stationary-law"};
    const auto claim = assemble_experiential_conservation_claim(axiom, experience, clauses);
    assert(claim);
    const auto& record = *claim.value_if();
    assert(record.axiom.canonical() == axiom.canonical());
    assert(record.experience.canonical() == experience.canonical());
    assert(record.clauses == clauses && record.metadata.scientific_status == "unevaluated");
    tllib::test::emit_acceptance("THEOREMS-001-A01", "DEV4-theorem-001");
    const auto absent = assemble_experiential_conservation_claim({}, experience, clauses);
    assert(!absent && absent.error_if()->stable_code == "MISSING_AXIOM_REFERENCE");
    tllib::test::emit_acceptance("THEOREMS-001-A02", "DEV4-theorem-001");
    for (const auto& invalid : std::vector<std::vector<std::string>>{
             {"bounded-energy", "stationary-law"},
             {"bounded-energy", "controlled-variation", "stationary-law", "extra"},
             {"bounded-energy", "bounded-energy", "stationary-law"},
             {"bounded-energy", "controlled-variation", "different"}}) {
      const auto failure = assemble_experiential_conservation_claim(axiom, experience, invalid);
      assert(!failure && failure.error_if()->stable_code == "INCOMPLETE_CONSERVATION_CLAUSES");
    }
    tllib::test::emit_acceptance("THEOREMS-001-A03", "DEV4-theorem-001");
    auto changed = experience;
    changed.payload = "another opaque token";
    const auto replacement = assemble_experiential_conservation_claim(axiom, changed, clauses);
    assert(replacement && replacement.value_if()->experience.canonical() == changed.canonical());
    assert(replacement.value_if()->axiom.canonical() == record.axiom.canonical());
    assert(replacement.value_if()->clauses == record.clauses);
    assert(replacement.value_if()->metadata.scientific_status == record.metadata.scientific_status);
    assert(replacement.value_if()->metadata.proof_reference == record.metadata.proof_reference);
    tllib::test::emit_acceptance("THEOREMS-001-A04", "DEV4-theorem-001");
    const auto repeated = assemble_experiential_conservation_claim(axiom, experience, clauses);
    assert(repeated && repeated.value_if()->axiom.canonical() == record.axiom.canonical());
    assert(repeated.value_if()->experience.canonical() == record.experience.canonical());
    assert(repeated.value_if()->clauses == record.clauses);
    assert(repeated.value_if()->metadata.proof_status == record.metadata.proof_status);
    tllib::test::emit_acceptance("THEOREMS-001-A05", "DEV4-theorem-001");
    refuse_evaluation(record.metadata.feature_id, experience);
    tllib::test::emit_acceptance("THEOREMS-001-A06", "DEV4-theorem-001");
#ifdef TLLIB_M01_SPEC_ROOT
    check_pinned_proof(record.metadata, "PROOF-THEOREMS-006");
    tllib::test::emit_acceptance("THEOREMS-001-A07", "DEV4-theorem-001");
#endif
  } else if (n == "002" || n == "003") {
    bool dynamics = n == "002";
    std::vector<EquationRecord> records;
    if (dynamics) {
      records.push_back({detail::object("027"), "trajectory", opaque(109, 111)});
      records.push_back({detail::object("028"), "identity-wave", opaque(118, 120)});
      records.push_back({detail::object("030"), "receptivity", opaque(133, 135)});
    } else {
      records.push_back({detail::object("016"), "stability-bound", opaque(24, 26)});
      records.push_back({detail::object("017"), "emergence-probability", opaque(35, 37)});
      records.push_back({detail::object("026"), "trajectory-convergence", opaque(102, 104)});
      records.push_back({detail::object("029"), "wave-speed", opaque(122, 124)});
    }
    auto run =
        dynamics ? register_theorem_dynamics_equations : catalogue_explicit_theorem_equations;
    for (std::size_t i = 0; i < records.size(); ++i)
      records[i].expression.payload = "distinct expression " + std::to_string(i);
    const auto verify = [&](const EquationCatalogue& catalogue) {
      assert(catalogue.records.size() == records.size());
      assert(catalogue.metadata.scientific_status == "unevaluated");
      for (const auto& entry : records) {
        const auto* by_id = catalogue.find_object(entry.object_id);
        const auto* by_role = catalogue.find_role(entry.role);
        assert(by_id && by_id == by_role);
        assert(by_id->role == entry.role && by_id->object_id == entry.object_id);
        assert(by_id->expression.canonical() == entry.expression.canonical());
      }
      assert(!catalogue.find_object("unknown") && !catalogue.find_role("unknown"));
    };
    const auto result = run(records);
    assert(result);
    verify(*result.value_if());
    auto reversed = records;
    std::reverse(reversed.begin(), reversed.end());
    const auto repeated = run(reversed);
    assert(repeated);
    verify(*repeated.value_if());
    auto bad = records;
    bad.pop_back();
    expect_error(run(bad), dynamics ? "MISSING_DYNAMICS_EQUATION" : "MISSING_EQUATION_ROLE");
    bad = records;
    bad[0].role.clear();
    expect_error(run(bad), dynamics ? "UNKNOWN_DYNAMICS_ROLE" : "MISSING_EQUATION_ROLE");
    bad = records;
    bad[0].role = bad[1].role;
    expect_error(run(bad), dynamics ? "UNKNOWN_DYNAMICS_ROLE" : "DUPLICATE_EQUATION_ROLE");
    bad = records;
    bad[0].object_id = bad[1].object_id;
    expect_error(run(bad), dynamics ? "DUPLICATE_SCIENTIFIC_OBJECT" : "DUPLICATE_EQUATION_ROLE");
    bad = records;
    bad[0].expression.source_reference.source_path.clear();
    expect_error(run(bad), dynamics ? "MISSING_DYNAMICS_EQUATION" : "MISSING_SOURCE_REFERENCE");
    refuse_evaluation(result.value_if()->metadata.feature_id, records[0].expression);
    if (dynamics) {
      tllib::test::emit_acceptance("THEOREMS-002-A01", "DEV4-theorem-002");
      tllib::test::emit_acceptance("THEOREMS-002-A02", "DEV4-theorem-002");
      tllib::test::emit_acceptance("THEOREMS-002-A03", "DEV4-theorem-002");
      tllib::test::emit_acceptance("THEOREMS-002-A04", "DEV4-theorem-002");
      tllib::test::emit_acceptance("THEOREMS-002-A05", "DEV4-theorem-002");
      tllib::test::emit_acceptance("THEOREMS-002-A06", "DEV4-theorem-002");
      tllib::test::emit_acceptance("THEOREMS-002-A07", "DEV4-theorem-002");
    } else {
      tllib::test::emit_acceptance("THEOREMS-003-A01", "DEV4-theorem-003");
      tllib::test::emit_acceptance("THEOREMS-003-A02", "DEV4-theorem-003");
      tllib::test::emit_acceptance("THEOREMS-003-A03", "DEV4-theorem-003");
      tllib::test::emit_acceptance("THEOREMS-003-A04", "DEV4-theorem-003");
      tllib::test::emit_acceptance("THEOREMS-003-A05", "DEV4-theorem-003");
      tllib::test::emit_acceptance("THEOREMS-003-A06", "DEV4-theorem-003");
      tllib::test::emit_acceptance("THEOREMS-003-A07", "DEV4-theorem-003");
    }
  } else if (n == "004") {
    const auto op = opaque();
    auto condition = opaque();
    condition.payload = "condition";
    const auto h = construct_transmission_ergodicity_hypothesis(op, condition);
    assert(h && h.value_if()->metadata.scientific_status == "hypothesis_not_verified");
    assert(h.value_if()->operator_symbol.canonical() == op.canonical());
    assert(h.value_if()->condition.canonical() == condition.canonical());
    tllib::test::emit_acceptance("THEOREMS-004-A01", "DEV4-theorem-004");
    const auto no_op = construct_transmission_ergodicity_hypothesis({}, condition);
    assert(!no_op && no_op.error_if()->stable_code == "MISSING_OPERATOR_SYMBOL");
    tllib::test::emit_acceptance("THEOREMS-004-A02", "DEV4-theorem-004");
    const auto no_condition = construct_transmission_ergodicity_hypothesis(op, {});
    assert(!no_condition && no_condition.error_if()->stable_code == "MISSING_ERGODICITY_CONDITION");
    tllib::test::emit_acceptance("THEOREMS-004-A03", "DEV4-theorem-004");
    const auto wrong = construct_transmission_ergodicity_hypothesis(opaque(21, 21), condition);
    assert(!wrong && wrong.error_if()->stable_code == "SOURCE_REFERENCE_MISMATCH");
    tllib::test::emit_acceptance("THEOREMS-004-A04", "DEV4-theorem-004");
    assert(h.value_if()->metadata.proof_status.empty());
    assert(h.value_if()->metadata.formalization == "not_formalized");
    tllib::test::emit_acceptance("THEOREMS-004-A05", "DEV4-theorem-004");
    const auto repeated = construct_transmission_ergodicity_hypothesis(op, condition);
    assert(repeated && repeated.value_if()->operator_symbol.canonical() == op.canonical());
    assert(repeated.value_if()->condition.canonical() == condition.canonical());
    assert(repeated.value_if()->metadata.scientific_status ==
           h.value_if()->metadata.scientific_status);
    tllib::test::emit_acceptance("THEOREMS-004-A06", "DEV4-theorem-004");
    refuse_evaluation(h.value_if()->metadata.feature_id, condition);
    tllib::test::emit_acceptance("THEOREMS-004-A07", "DEV4-theorem-004");
    tllib::test::emit_acceptance("AF15-T11", "DEV4-theorem-004");
  } else if (n == "005") {
    SourcedClaim t{"transform", opaque(54, 55)}, r{"remove", opaque(66, 67)};
    const std::map<std::string, SourcedClaim> removals{{"Message", r}};
    const auto verify = [&](const CNSClaims& claims) {
      assert(claims.metadata.scientific_status == "blocked_local");
      assert(claims.metadata.proof_reference == "PROOF-THEOREMS-003");
      assert(claims.metadata.proof_status == "partial");
      assert(claims.metadata.formalization == "not_formalized");
      assert(claims.transformation.identity == t.identity);
      assert(claims.transformation.value.canonical() == t.value.canonical());
      assert(claims.removals.size() == 1);
      const auto& removal = claims.removals.at("Message");
      assert(removal.identity == r.identity && removal.identity != t.identity);
      assert(removal.value.canonical() == r.value.canonical());
    };
    const auto result = register_cns_operator_claims(t, removals);
    assert(result);
    verify(*result.value_if());
    const auto repeated = register_cns_operator_claims(t, removals);
    assert(repeated);
    verify(*repeated.value_if());
    expect_error(register_cns_operator_claims({}, removals), "MISSING_TRANSFORMATION_CLAIM");
    auto missing_transform = t;
    missing_transform.value.source_reference.source_path.clear();
    expect_error(register_cns_operator_claims(missing_transform, removals),
                 "MISSING_TRANSFORMATION_CLAIM");
    expect_error(register_cns_operator_claims(t, {}), "MISSING_REMOVAL_CLAIM_SOURCE");
    auto bad = r;
    bad.value = opaque(1, 1);
    expect_error(register_cns_operator_claims(t, {{"Message", bad}}),
                 "MISSING_REMOVAL_CLAIM_SOURCE");
    bad = r;
    bad.value = opaque(54, 55);
    expect_error(register_cns_operator_claims(t, {{"Message", bad}}), "CLAIM_FAMILY_COLLISION");
    expect_error(register_cns_operator_claims(r, removals), "CLAIM_FAMILY_COLLISION");
    bad = r;
    bad.identity = t.identity;
    expect_error(register_cns_operator_claims(t, {{"Message", bad}}), "CLAIM_FAMILY_COLLISION");
    refuse_evaluation(result.value_if()->metadata.feature_id, t.value);
    tllib::test::emit_acceptance("THEOREMS-005-A01", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A02", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A03", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A04", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A05", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A06", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A07", "DEV4-theorem-005");
    tllib::test::emit_acceptance("THEOREMS-005-A08", "DEV4-theorem-005");
  } else if (n == "006") {
    std::vector<TheoremDeclaration> rows{
        {detail::object("002"),
         "RESULT-THEOREMS-001",
         opaque(13, 16),
         "partial",
         "PROOF-THEOREMS-001",
         {}},
        {detail::object("003"), "RESULT-THEOREMS-002", opaque(31, 38), "partial",
         "PROOF-THEOREMS-002", 1},
        {detail::object("004"), "RESULT-THEOREMS-003", opaque(49, 52), "partial",
         "PROOF-THEOREMS-003", 1},
        {detail::object("008"),
         "RESULT-THEOREMS-004",
         opaque(92, 95),
         "partial",
         "PROOF-THEOREMS-004",
         {}},
        {detail::object("009"), "RESULT-THEOREMS-005", opaque(114, 124), "absent", {}, {}},
        {detail::object("010"),
         "RESULT-THEOREMS-006",
         opaque(129, 136),
         "partial",
         "PROOF-THEOREMS-005",
         {}}};
    const auto verify = [&](const TheoremIndex& index) {
      assert(index.declarations.size() == rows.size());
      assert(index.metadata.scientific_status == "unevaluated");
      for (const auto& row : rows) {
        const auto lookup = index.lookup(row.object_id);
        assert(lookup);
        const auto& found = *lookup.value_if();
        assert(found.object_id == row.object_id && found.result_id == row.result_id);
        assert(found.statement.canonical() == row.statement.canonical());
        assert(found.proof_status == row.proof_status &&
               found.proof_reference == row.proof_reference);
        assert(found.explicit_quantifier_count == row.explicit_quantifier_count);
        assert(found.proof_status != "complete");
      }
      expect_error(index.lookup("unknown"), "UNKNOWN_THEOREM_ID");
    };
    const auto result = index_theorem_declarations(rows);
    assert(result);
    verify(*result.value_if());
    const auto repeated = index_theorem_declarations(rows);
    assert(repeated);
    verify(*repeated.value_if());
    auto bad = rows;
    bad[0].proof_status = {};
    expect_error(index_theorem_declarations(bad), "MISSING_PROOF_STATUS");
    bad = rows;
    bad[1].explicit_quantifier_count = {};
    expect_error(index_theorem_declarations(bad), "MISSING_PROOF_STATUS");
    bad = rows;
    bad.push_back(rows[0]);
    expect_error(index_theorem_declarations(bad), "DUPLICATE_THEOREM_ID");
    bad = rows;
    bad[0].statement = opaque(1, 2);
    expect_error(index_theorem_declarations(bad), "UNKNOWN_THEOREM_ID");
    bad = rows;
    bad[0].object_id = "unknown";
    expect_error(index_theorem_declarations(bad), "UNKNOWN_THEOREM_ID");
    refuse_evaluation(result.value_if()->metadata.feature_id, rows[0].statement);
    tllib::test::emit_acceptance("THEOREMS-006-A01", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A02", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A03", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A04", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A05", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A06", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A07", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A08", "DEV4-theorem-006");
    tllib::test::emit_acceptance("THEOREMS-006-A09", "DEV4-theorem-006");
  } else if (n == "007") {
    std::map<std::string, OpaqueValue> objects;
    for (auto id : {"001", "012", "013", "015"})
      objects.emplace(detail::object(id), opaque());
    std::vector<ContextRelation> edges{{detail::relation("011"), detail::object("001"), opaque()},
                                       {detail::relation("012"), detail::object("012"), opaque()},
                                       {detail::relation("014"), detail::object("015"), opaque()}};
    std::vector<std::string> missing{detail::unresolved("002"), detail::unresolved("003"),
                                     detail::unresolved("004")};
    auto sequence = opaque(), limit = opaque();
    sequence.payload = "sequence";
    limit.payload = "limit";
    const auto verify = [&](const StabilityContext& context) {
      assert(context.sequence.canonical() == sequence.canonical());
      assert(context.limit.canonical() == limit.canonical());
      assert(context.objects.size() == objects.size() && context.relations.size() == edges.size());
      for (const auto& [id, value] : objects)
        assert(context.objects.at(id).canonical() == value.canonical());
      for (const auto& edge : edges) {
        const auto found = std::find_if(context.relations.begin(), context.relations.end(),
                                        [&](const auto& item) { return item.id == edge.id; });
        assert(found != context.relations.end() && found->target == edge.target);
        assert(found->evidence.canonical() == edge.evidence.canonical());
      }
      assert(context.unresolved == missing);
      assert(context.metadata.proof_reference == "PROOF-THEOREMS-001");
      assert(context.metadata.proof_status == "partial");
      assert(context.metadata.formalization == "not_formalized");
      assert(context.metadata.scientific_status == "unevaluated");
    };
    const auto result =
        construct_community_stability_state(sequence, limit, objects, edges, missing);
    assert(result);
    verify(*result.value_if());
    auto reversed = edges;
    std::reverse(reversed.begin(), reversed.end());
    const auto repeated =
        construct_community_stability_state(sequence, limit, objects, reversed, missing);
    assert(repeated);
    verify(*repeated.value_if());
    expect_error(construct_community_stability_state({}, limit, objects, edges, missing),
                 "MISSING_COMMUNITY_SEQUENCE");
    expect_error(construct_community_stability_state(sequence, {}, objects, edges, missing),
                 "MISSING_LIMIT_STATE");
    auto bad_edges = edges;
    bad_edges[0].target = "unknown";
    expect_error(construct_community_stability_state(sequence, limit, objects, bad_edges, missing),
                 "DANGLING_STABILITY_RELATION");
    bad_edges = edges;
    bad_edges[0].id = bad_edges[1].id;
    expect_error(construct_community_stability_state(sequence, limit, objects, bad_edges, missing),
                 "DANGLING_STABILITY_RELATION");
    auto bad_missing = missing;
    bad_missing[0] = bad_missing[1];
    expect_error(construct_community_stability_state(sequence, limit, objects, edges, bad_missing),
                 "DANGLING_STABILITY_RELATION");
    refuse_evaluation(result.value_if()->metadata.feature_id, sequence);
    tllib::test::emit_acceptance("THEOREMS-007-A01", "DEV4-theorem-007");
    tllib::test::emit_acceptance("THEOREMS-007-A02", "DEV4-theorem-007");
    tllib::test::emit_acceptance("THEOREMS-007-A03", "DEV4-theorem-007");
    tllib::test::emit_acceptance("THEOREMS-007-A04", "DEV4-theorem-007");
    tllib::test::emit_acceptance("THEOREMS-007-A05", "DEV4-theorem-007");
    tllib::test::emit_acceptance("THEOREMS-007-A06", "DEV4-theorem-007");
    tllib::test::emit_acceptance("THEOREMS-007-A07", "DEV4-theorem-007");
#ifdef TLLIB_M01_SPEC_ROOT
    check_pinned_proof(result.value_if()->metadata, "PROOF-THEOREMS-001");
    assert(result.value_if()->unresolved_status == "preserved_unresolved");
    assert(result.value_if()->scientific_assertion == "none");
    tllib::test::emit_acceptance("THEOREMS-007-A08", "DEV4-theorem-007");
#endif
  } else if (n == "008") {
    std::array<std::string, 8> labels{"Message",    "Principles",   "Values",   "Virtues",
                                      "Capacities", "Competencies", "Practice", "Lived Experience"};
    std::array<std::string, 8> ids{"001", "005", "007", "008", "009", "010", "011", "012"};
    std::vector<DimensionRole> roles;
    for (std::size_t i = 0; i < 8; ++i)
      roles.push_back({i + 1, labels[i], opaque(), detail::unresolved(ids[i])});
    roles[0].role.payload = "distinct opaque role";
    const auto verify = [&](const SufficiencyRoles& bundle) {
      assert(bundle.roles.size() == roles.size());
      for (std::size_t i = 0; i < roles.size(); ++i) {
        const auto& expected = roles[i];
        const auto& actual = bundle.roles[i];
        assert(actual.ordinal == i + 1 && actual.label == expected.label);
        assert(actual.unresolved_mapping == expected.unresolved_mapping);
        assert(actual.role.canonical() == expected.role.canonical());
      }
      assert(bundle.metadata.scientific_status == "unevaluated");
      assert(bundle.metadata.proof_reference == "PROOF-THEOREMS-003");
      assert(bundle.metadata.proof_status == "partial");
      assert(bundle.metadata.formalization == "not_formalized");
    };
    auto reversed = roles;
    std::reverse(reversed.begin(), reversed.end());
    const auto result = assemble_eight_dimension_sufficiency_roles(reversed);
    assert(result);
    verify(*result.value_if());
    const auto repeated = assemble_eight_dimension_sufficiency_roles(roles);
    assert(repeated);
    verify(*repeated.value_if());
    auto bad = roles;
    bad.pop_back();
    expect_error(assemble_eight_dimension_sufficiency_roles(bad), "MISSING_DIMENSION_ROLE");
    bad = roles;
    bad[0].ordinal = bad[1].ordinal;
    expect_error(assemble_eight_dimension_sufficiency_roles(bad), "DUPLICATE_SOURCE_ORDINAL");
    bad = roles;
    bad[0].unresolved_mapping = "unknown";
    expect_error(assemble_eight_dimension_sufficiency_roles(bad),
                 "DROPPED_CROSS_DOMAIN_UNRESOLVED");
    bad = roles;
    bad[0].unresolved_mapping = bad[1].unresolved_mapping;
    expect_error(assemble_eight_dimension_sufficiency_roles(bad),
                 "DROPPED_CROSS_DOMAIN_UNRESOLVED");
    refuse_evaluation(result.value_if()->metadata.feature_id, roles[0].role);
    tllib::test::emit_acceptance("THEOREMS-008-A01", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A02", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A03", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A04", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A05", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A06", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A07", "DEV4-theorem-008");
    tllib::test::emit_acceptance("THEOREMS-008-A08", "DEV4-theorem-008");
  } else if (n == "009") {
    const DimensionRole p{2, "Principles", opaque(82, 82), detail::unresolved("006")};
    auto label = opaque(82, 82);
    label.payload = "opaque rational coherence";
    const auto result = construct_principles_role_descriptor(p, label);
    assert(result);
    const auto& descriptor = *result.value_if();
    assert(descriptor.role.label == p.label && descriptor.role.ordinal == p.ordinal);
    assert(descriptor.role.unresolved_mapping == p.unresolved_mapping);
    assert(descriptor.role.role.canonical() == p.role.canonical());
    assert(descriptor.rational_coherence_label.canonical() == label.canonical());
    assert(descriptor.metadata.scientific_status == "unevaluated");

    const auto reject = [&](DimensionRole role, OpaqueValue coherence, std::string_view code) {
      const auto failure = construct_principles_role_descriptor(role, coherence);
      assert(!failure && !failure.value_if() && failure.error_if()->stable_code == code);
    };
    auto bad = p;
    bad.label = "Values";
    reject(bad, label, "WRONG_DIMENSION_LABEL");
    bad = p;
    bad.ordinal = 3;
    reject(bad, label, "WRONG_SOURCE_ORDINAL");
    bad = p;
    bad.role = opaque(81, 81);
    reject(bad, label, "WRONG_SOURCE_ORDINAL");
    reject(p, opaque(83, 83), "WRONG_SOURCE_ORDINAL");
    bad = p;
    bad.unresolved_mapping = "";
    reject(bad, label, "MISSING_PRINCIPLES_UNRESOLVED");

    const auto repeated = construct_principles_role_descriptor(p, label);
    assert(repeated);
    assert(repeated.value_if()->role.role.canonical() == descriptor.role.role.canonical());
    assert(repeated.value_if()->rational_coherence_label.canonical() ==
           descriptor.rational_coherence_label.canonical());
    assert(repeated.value_if()->role.unresolved_mapping == descriptor.role.unresolved_mapping);
    assert(repeated.value_if()->metadata.scientific_status ==
           descriptor.metadata.scientific_status);
    refuse_evaluation(descriptor.metadata.feature_id, p.role);
    tllib::test::emit_acceptance("THEOREMS-009-A01", "DEV4-theorem-009");
    tllib::test::emit_acceptance("THEOREMS-009-A02", "DEV4-theorem-009");
    tllib::test::emit_acceptance("THEOREMS-009-A03", "DEV4-theorem-009");
    tllib::test::emit_acceptance("THEOREMS-009-A04", "DEV4-theorem-009");
    tllib::test::emit_acceptance("THEOREMS-009-A05", "DEV4-theorem-009");
    tllib::test::emit_acceptance("THEOREMS-009-A06", "DEV4-theorem-009");
    tllib::test::emit_acceptance("THEOREMS-009-A07", "DEV4-theorem-009");
  } else
    assert(false);
}
