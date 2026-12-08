#include <cassert>
#include <map>
#include <tllib/domains/huit_dimensions/structural.hpp>
#include <tllib/domains/invariants/structural.hpp>
namespace inv = tllib::domains::invariants;
namespace huit = tllib::domains::huit_dimensions;
// Source registry section membership, not a scientific classification.
std::string section(unsigned n) {
  const std::set<unsigned> master{2,  3,  4,  5,  6,  17, 18, 19, 20,
                                  21, 22, 23, 24, 25, 26, 27, 28, 29,
                                  30, 31, 32, 33, 34};
  const std::set<unsigned> disciple{7,  8,  9,  10, 11, 35, 36, 37, 38, 39,
                                   40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
                                   50, 51, 52};
  if (n == 1)
    return "Invariants de la maîtrise, du disciple et de la communauté";
  if (master.contains(n))
    return "Invariants du Maître";
  if (disciple.contains(n))
    return "Invariants du Disciple";
  return "Invariants de la Communauté";
}
tllib::shared::ScientificReference ref(unsigned n) {
  const auto row = inv::detail::objects[n - 1];
  return {std::string(inv::detail::source_path),
          inv::detail::object_id(n),
          section(n),
          {},
          std::string(inv::detail::source_commit),
          tllib::shared::LineRange{row.first, row.last}};
}
tllib::shared::OpaqueValue opaque(unsigned n) {
  return {"uninterpreted", std::string("\0?", 2), ref(n), {}};
}
tllib::shared::OpaqueValue huit_value(std::string id, unsigned first, unsigned last) {
  return {"opaque",
          std::string("\0!", 2),
          {"maths/03-huit-dimensions-de-tl/huit-dimensions-de-tl.md",
           "TLC-SO-HUIT-DIMENSIONS-DE-TL-" + id,
           {},
           {},
           "68a4d4c728bab655631543b3e1788d4f0da31e8e",
           tllib::shared::LineRange{first, last}},
          {}};
}
template <class T> void expect_error(const tllib::core::Result<T>& result, std::string_view code) {
  assert(!result && !result.value_if() && result.error_if());
  assert(result.error_if()->stable_code == code);
}
// Independent fixture from the locked unresolved-terms registry (009/065 is excluded).
std::vector<std::string> expected_unresolved(unsigned object) {
  const std::map<unsigned, std::string> mapping{
      {41, "TLC-UT-INVARIANTS-001"}, {50, "TLC-UT-INVARIANTS-002"}, {51, "TLC-UT-INVARIANTS-003"},
      {52, "TLC-UT-INVARIANTS-004"}, {54, "TLC-UT-INVARIANTS-005"}, {59, "TLC-UT-INVARIANTS-006"},
      {61, "TLC-UT-INVARIANTS-007"}, {63, "TLC-UT-INVARIANTS-008"}, {66, "TLC-UT-INVARIANTS-010"},
      {67, "TLC-UT-INVARIANTS-011"}, {69, "TLC-UT-INVARIANTS-012"}};
  const auto it = mapping.find(object);
  return it == mapping.end() ? std::vector<std::string>{} : std::vector<std::string>{it->second};
}
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string n = argv[1];
  if (n == "huit002" || n == "huit005") {
    const bool convergence = n == "huit002";
    const auto suffix = convergence ? "002" : "005";
    huit::Trace trace;
    for (auto key :
         {"TYPE", "SIGNATURE", "UNITS", "ORDER", "AGGREGATION", "NUMERICS", "ORACLE", "BOUNDARY"})
      trace.unresolved.push_back("TLC-UNRES-HUIT-" + std::string(suffix) + "-" + key);
    trace.assumptions = {"TLC-EA-HUIT-" + std::string(suffix) + "-001"};
    if (convergence) {
      trace.unresolved.push_back("TLC-UNRES-HUIT-002-IDENTITY");
      auto declaration = huit_value("011", 77, 84);
      trace.provenance.categories[0].push_back(declaration.source_reference);
      std::vector<std::string> phases{"germination", "crystallisation", "stabilisation"};
      auto gamma = declaration, limit = declaration;
      gamma.payload = "opaque Gamma";
      limit.payload = "opaque limit";
      const auto run = [&](const std::vector<std::string>& labels, const huit::Trace& source,
                           bool execute = false) {
        return huit::build_message_convergence_constraint(declaration, labels, gamma, limit, source,
                                                          execute);
      };
      const auto verify = [&](const huit::MessageConvergenceConstraint& value) {
        assert(value.convergence_evaluation == "unresolved");
        assert(value.feature_boundary_identity == "unresolved");
        assert(value.feature_boundary_status == "unresolved" && value.identity_status == "unresolved");
        assert(value.declaration.canonical() == declaration.canonical());
        assert(value.gamma.canonical() == gamma.canonical());
        assert(value.limit.canonical() == limit.canonical());
        assert(value.trace.provenance.canonical() == trace.provenance.canonical());
        assert(value.trace.unresolved == trace.unresolved &&
               value.trace.assumptions == trace.assumptions);
        assert(value.phase_labels == phases);
        assert(value.result_type == "MessageConvergenceConstraint");
        assert(value.contract_id == "TLC-LEC-TLC-FC-03-HUIT-DIMENSIONS-DE-TL-002-001");
        assert(std::set<std::string>(value.phase_labels.begin(), value.phase_labels.end()) ==
               std::set<std::string>(phases.begin(), phases.end()));
      };
      const auto result = run(phases, trace);
      assert(result);
      verify(*result.value_if());
      const auto repeated = run(phases, trace);
      assert(repeated && repeated.value_if()->phase_labels == phases);
      verify(*repeated.value_if());
      auto reordered = phases;
      std::reverse(reordered.begin(), reordered.end());
      const auto transformed = run(reordered, trace);
      assert(transformed);
      verify(*transformed.value_if());
      auto missing = trace;
      missing.unresolved.pop_back();
      expect_error(run(phases, missing), "FAIL_HUIT_002_MISSING_TRACE");
      missing = trace;
      missing.provenance.categories[0].clear();
      expect_error(run(phases, missing), "FAIL_HUIT_002_MISSING_TRACE");
      auto absent = declaration;
      absent.semantic_type_id.clear();
      expect_error(huit::build_message_convergence_constraint(absent, phases, gamma, limit, trace),
                   "FAIL_HUIT_002_MISSING_TRACE");
      auto wrong_gamma = gamma;
      wrong_gamma.source_reference.line_range = tllib::shared::LineRange{78, 84};
      expect_error(huit::build_message_convergence_constraint(declaration, phases, wrong_gamma,
                                                              limit, trace),
                   "FAIL_HUIT_002_MISSING_TRACE");
      missing = trace;
      missing.unresolved.push_back("extra");
      expect_error(run(phases, missing), "FAIL_HUIT_002_MISSING_TRACE");
      expect_error(run(phases, trace, true), "FAIL_HUIT_002_SCIENTIFIC_INVENTION");
      auto bad = phases;
      bad.pop_back();
      expect_error(run(bad, trace), "FAIL_HUIT_002_OPERATION");
      bad = phases;
      bad[0] = bad[1];
      expect_error(run(bad, trace), "FAIL_HUIT_002_OPERATION");
    } else {
      std::vector<huit::Law> laws{
          {"virtue_development_law", "OpaqueDifferentialLaw", huit_value("085", 138, 140)},
          {"capacity_evolution_law", "OpaqueStochasticLaw", huit_value("094", 179, 181)},
          {"practice_acquisition_law", "OpaqueDifferentialLaw", huit_value("108", 234, 236)},
          {"lived_experience_evolution_law", "OpaqueDifferentialLaw", huit_value("115", 258, 260)}};
      for (const auto& law : laws)
        trace.provenance.categories[0].push_back(law.expression.source_reference);
      const auto verify = [&](const huit::DimensionDynamicsCatalogue& value) {
        assert(value.entries.size() == laws.size());
        assert(value.scientific_evaluation == "not_performed");
        assert(value.result_type == "DimensionDynamicsCatalogue");
        assert(value.contract_id == "TLC-LEC-TLC-FC-03-HUIT-DIMENSIONS-DE-TL-005-001");
        assert(value.trace.provenance.canonical() == trace.provenance.canonical());
        assert(value.trace.unresolved == trace.unresolved &&
               value.trace.assumptions == trace.assumptions);
        for (const auto& law : laws) {
          const auto& entry = value.entries.at(law.role);
          assert(entry.role == law.role && entry.kind == law.kind);
          assert(entry.expression.canonical() == law.expression.canonical());
        }
      };
      const auto result = huit::index_dimension_dynamics_laws(laws, trace);
      assert(result);
      verify(*result.value_if());
      const auto repeated = huit::index_dimension_dynamics_laws(laws, trace);
      assert(repeated);
      verify(*repeated.value_if());
      auto reversed = laws;
      std::reverse(reversed.begin(), reversed.end());
      const auto transformed = huit::index_dimension_dynamics_laws(reversed, trace);
      assert(transformed);
      verify(*transformed.value_if());
      auto bad = laws;
      bad.erase(bad.begin());
      expect_error(huit::index_dimension_dynamics_laws(bad, trace), "FAIL_HUIT_005_MISSING_TRACE");
      bad = laws;
      bad[0].role = bad[1].role;
      expect_error(huit::index_dimension_dynamics_laws(bad, trace), "FAIL_HUIT_005_OPERATION");
      bad = laws;
      bad[0].expression.source_reference.line_range = tllib::shared::LineRange{139, 140};
      expect_error(huit::index_dimension_dynamics_laws(bad, trace), "FAIL_HUIT_005_MISSING_TRACE");
      bad = laws;
      bad[1].kind = "OpaqueDifferentialLaw";
      expect_error(huit::index_dimension_dynamics_laws(bad, trace), "FAIL_HUIT_005_MISSING_TRACE");
      auto missing = trace;
      missing.unresolved.pop_back();
      expect_error(huit::index_dimension_dynamics_laws(laws, missing),
                   "FAIL_HUIT_005_MISSING_TRACE");
      expect_error(huit::index_dimension_dynamics_laws(laws, trace, true),
                   "FAIL_HUIT_005_OPERATION");
      expect_error(huit::index_dimension_dynamics_laws(laws, trace, false, true),
                   "FAIL_HUIT_005_SCIENTIFIC_INVENTION");
    }
    return 0;
  }
  const auto feature = static_cast<unsigned>(std::stoul(n));
  using Fn = tllib::core::Result<inv::DocumentaryResult> (*)(const inv::DocumentaryInput&);
  Fn run = nullptr;
  std::vector<unsigned> ids;
  std::string status, type;
  switch (feature) {
  case 1:
    run = inv::build_admissibility_constraint_set;
    ids = {10, 32, 33, 46};
    status = "retained_with_reservations";
    type = "ConstraintSet";
    break;
  case 2:
    run = inv::index_definition_fragments;
    ids = {17, 22, 27, 35, 40, 45, 53, 58, 62};
    status = "rejected_as_feature";
    type = "DefinitionEvidenceIndex";
    break;
  case 3:
    run = inv::build_invariant_declaration_catalog;
    ids = {2,  3,  4,  5,  6,  8,  9,  11, 12, 14, 15, 16, 18, 19, 20, 23, 24,
           25, 28, 29, 30, 34, 36, 37, 38, 42, 43, 47, 48, 55, 56, 60, 64};
    status = "deferred_for_scientific_decision";
    type = "InvariantDeclarationCatalog";
    break;
  case 4:
    run = inv::declare_disciple_invariant_scope;
    ids = {7};
    status = "deferred_for_scientific_decision";
    type = "ScopedInvariantDeclaration";
    break;
  case 5:
    run = inv::attach_interpretation_annotations;
    ids = {31, 44, 49};
    status = "deferred_for_scientific_decision";
    type = "AnnotatedInvariantEvidence";
    break;
  case 7:
    run = inv::construct_disintegration_relation;
    ids = {68};
    status = "retained_with_reservations";
    type = "DisintegrationRelationRecord";
    break;
  case 8:
    run = inv::assemble_invariant_state_vocabulary;
    ids = {1, 41, 50, 51, 52, 54, 59, 61, 63, 66, 67, 69};
    status = "deferred_for_targeted_extraction";
    type = "InvariantStateVocabulary";
    break;
  case 10:
    run = inv::index_state_interpretation_fragments;
    ids = {21, 26, 39};
    status = "rejected_as_feature";
    type = "RejectedStateAnnotationIndex";
    break;
  default:
    assert(false);
    return 1;
  }
  inv::DocumentaryInput input;
  input.catalogue_status = status;
  input.assumption_id = "TLC-EA-INVARIANTS-" + n + "-001";
  input.root = ref(1);
  if (feature == 5) {
    auto truth = opaque(1);
    truth.payload = "unknown root truth";
    input.root_evidence = inv::RootEvidence{opaque(1), truth, "unresolved root status"};
  }
  auto add_edge = [&](unsigned id) {
    input.relations.push_back({inv::detail::relation_id(id - 1), inv::detail::object_id(id),
                               inv::detail::object_id(1), "refers_to", ref(id)});
  };
  for (auto id : ids) {
    input.records.push_back({inv::detail::object_id(id),
                             std::string(inv::detail::objects[id - 1].type), opaque(id), opaque(id),
                             feature == 8 ? expected_unresolved(id) : std::vector<std::string>{}});
    if (feature != 8 && id > 1)
      add_edge(id);
  }
  if (feature == 8)
    for (unsigned id = 2; id <= 69; ++id)
      add_edge(id);
  const auto verify = [&](const inv::DocumentaryResult& result) {
    assert(result.result_type == type && result.preserved.records.size() == ids.size());
    assert(result.feature_id == "TLC-FC-04-INVARIANTS-" + n);
    assert(result.snapshot == tllib::generated::specs_commit && !result.reservations.empty());
    assert(result.scope == (feature == 4 ? std::optional<std::string>{"disciple"} : std::nullopt));
    assert(!result.ir_reservations.empty());
    const auto& saved = result.preserved;
    if (feature == 5) {
      assert(saved.root_evidence && input.root_evidence);
      assert(saved.root_evidence->statement.canonical() ==
             input.root_evidence->statement.canonical());
      assert(saved.root_evidence->truth_conditions.canonical() ==
             input.root_evidence->truth_conditions.canonical());
      assert(saved.root_evidence->catalogue_status == input.root_evidence->catalogue_status);
    }
    assert(saved.catalogue_status == status && saved.assumption_id == input.assumption_id);
    assert(saved.root == input.root && !saved.request_promotion &&
           !saved.request_scientific_evaluation);
    assert(saved.relations.size() == input.relations.size());
    for (std::size_t i = 0; i < saved.records.size(); ++i) {
      const auto& original = input.records[i];
      const auto& record = saved.records[i];
      assert(record.object_id == original.object_id && record.object_type == original.object_type);
      assert(record.statement.canonical() == original.statement.canonical());
      assert(record.truth_conditions.canonical() == original.truth_conditions.canonical());
      assert(record.unresolved_ids == original.unresolved_ids);
      assert(result.find_object(original.object_id) == &record);
    }
    assert(!result.find_object("unknown"));
    for (std::size_t i = 0; i < saved.relations.size(); ++i) {
      const auto& original = input.relations[i];
      const auto& relation = saved.relations[i];
      assert(relation.relation_id == original.relation_id);
      assert(relation.source_id == original.source_id && relation.target_id == original.target_id);
      assert(relation.relation_type == "refers_to" && relation.reference == original.reference);
    }
  };
  const auto result = run(input);
  assert(result);
  verify(*result.value_if());
  const auto repeated = run(input);
  assert(repeated);
  verify(*repeated.value_if());
  assert(repeated.value_if()->reservations == result.value_if()->reservations);

  const std::string_view duplicate = feature == 1    ? "DuplicateAxiomId"
                                     : feature == 2  ? "DuplicateDefinitionId"
                                     : feature == 10 ? "DuplicateStateFragmentId"
                                                     : "DuplicateIdentifier";
  const std::string_view unknown = feature == 1   ? "UnknownAxiomId"
                                   : feature == 3 ? "UnknownDeclarationId"
                                   : feature == 4 ? "WrongScopeObject"
                                   : feature == 5 ? "UnknownAnnotationId"
                                   : feature == 7 ? "EndpointMismatch"
                                   : feature == 8 ? "UnknownStateTermId"
                                                  : "InvalidCoveredIdentifier";
  const std::string_view promotion = feature == 2                   ? "FeatureStatusPromotion"
                                     : feature == 4 || feature == 5 ? "StatusPromotionProhibited"
                                     : feature == 10                ? "OperationalStatePromotion"
                                                     : "ScientificEvaluationProhibited";
  const std::string_view endpoint = feature == 3   ? "DanglingEvidenceRelation"
                                    : feature == 4 ? "WrongScopeObject"
                                    : feature == 5 ? "AnnotationTargetMismatch"
                                    : feature == 7 ? "EndpointMismatch"
                                                   : "InvalidCoveredIdentifier";
  auto bad = input;
  bad.records.push_back(bad.records.front());
  expect_error(run(bad), duplicate);
  bad = input;
  bad.records[0].object_id = "unknown";
  expect_error(run(bad), unknown);
  bad = input;
  bad.request_promotion = true;
  expect_error(run(bad), promotion);
  bad = input;
  bad.request_scientific_evaluation = true;
  expect_error(run(bad), feature == 4 ? "ScientificEvaluationProhibited" : promotion);
  bad = input;
  bad.catalogue_status = "executable";
  expect_error(run(bad), promotion);
  bad = input;
  bad.assumption_id.clear();
  expect_error(run(bad), "MissingSourceReference");
  bad = input;
  bad.records[0].statement.source_reference.line_range.reset();
  expect_error(run(bad), "MissingSourceReference");
  bad = input;
  bad.relations[0].reference.source_path.clear();
  expect_error(run(bad), "MissingSourceReference");
  bad = input;
  bad.relations[0].target_id = "unknown";
  expect_error(run(bad), endpoint);
  if (feature == 3) {
    bad = input;
    bad.records.erase(bad.records.begin());
    expect_error(run(bad), "DanglingEvidenceRelation");
    bad = input;
    bad.records[0].statement.source_reference.section.reset();
    expect_error(run(bad), "MissingSourceReference");
    bad = input;
    bad.records[0].truth_conditions.source_reference.section = "Invariants du Disciple";
    expect_error(run(bad), "MissingSourceReference");
    bad = input;
    bad.relations[0].reference.section.reset();
    expect_error(run(bad), "MissingSourceReference");
  }
  if (feature == 5) {
    bad = input;
    bad.root_evidence.reset();
    expect_error(run(bad), "MissingSourceReference");
    bad = input;
    bad.root_evidence->truth_conditions.source_reference = ref(31);
    expect_error(run(bad), "MissingSourceReference");
    bad = input;
    std::swap(bad.records[0], bad.records[1]);
    expect_error(run(bad), "PreservationViolation");
    bad = input;
    bad.records[0].truth_conditions.payload = "different annotation";
    const auto changed = run(bad);
    assert(changed && changed.value_if()->preserved.root_evidence->truth_conditions.canonical() ==
                          input.root_evidence->truth_conditions.canonical());
    assert(changed.value_if()->preserved.root_evidence->catalogue_status ==
           input.root_evidence->catalogue_status);
  }
  if (feature == 7) {
    bad = input;
    bad.relations[0].relation_id = "unknown";
    expect_error(run(bad), "UnknownRelationId");
    bad = input;
    std::swap(bad.relations[0].source_id, bad.relations[0].target_id);
    expect_error(run(bad), "EndpointMismatch");
  }
  if (feature == 4 || feature == 5 || feature == 3) {
    bad = input;
    bad.root.reset();
    expect_error(run(bad), feature == 4 ? "MissingRootReference" : "MissingSourceReference");
  }
  if (feature == 8) {
    bad = input;
    for (std::size_t i = 1; i < input.records.size(); ++i) {
      bad = input;
      bad.records[i].unresolved_ids.clear();
      expect_error(run(bad), "UnresolvedMappingLoss");
    }
    bad = input;
    std::swap(bad.records[1].unresolved_ids, bad.records[2].unresolved_ids);
    expect_error(run(bad), "UnresolvedMappingLoss");
    bad = input;
    bad.records[1].unresolved_ids.push_back("TLC-UT-INVARIANTS-009");
    expect_error(run(bad), "UnresolvedMappingLoss");
    std::set<std::string> unresolved;
    for (const auto& record : result.value_if()->preserved.records)
      for (const auto& item : record.unresolved_ids)
        assert(unresolved.insert(item).second);
    const std::set<std::string> expected{
        "TLC-UT-INVARIANTS-001", "TLC-UT-INVARIANTS-002", "TLC-UT-INVARIANTS-003",
        "TLC-UT-INVARIANTS-004", "TLC-UT-INVARIANTS-005", "TLC-UT-INVARIANTS-006",
        "TLC-UT-INVARIANTS-007", "TLC-UT-INVARIANTS-008", "TLC-UT-INVARIANTS-010",
        "TLC-UT-INVARIANTS-011", "TLC-UT-INVARIANTS-012"};
    assert(unresolved == expected);
  }
}
