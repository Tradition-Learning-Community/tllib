#include <cassert>
#include <tllib/domains/huit_dimensions/structural.hpp>
#include <tllib/domains/invariants/structural.hpp>
namespace inv = tllib::domains::invariants;
namespace huit = tllib::domains::huit_dimensions;
tllib::shared::ScientificReference ref(unsigned n) {
  const auto row = inv::detail::objects[n - 1];
  return {std::string(inv::detail::source_path),
          inv::detail::object_id(n),
          {},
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
      auto result = huit::build_message_convergence_constraint(declaration, phases, declaration,
                                                               declaration, trace);
      assert(result && result.value_if()->convergence_evaluation == "unresolved" &&
             result.value_if()->trace.unresolved.size() == 9);
      assert(!huit::build_message_convergence_constraint(declaration, phases, declaration,
                                                         declaration, trace, true));
      phases.pop_back();
      assert(!huit::build_message_convergence_constraint(declaration, phases, declaration,
                                                         declaration, trace));
    } else {
      std::vector<huit::Law> laws{
          {"virtue_development_law", "OpaqueDifferentialLaw", huit_value("085", 138, 140)},
          {"capacity_evolution_law", "OpaqueStochasticLaw", huit_value("094", 179, 181)},
          {"practice_acquisition_law", "OpaqueDifferentialLaw", huit_value("108", 234, 236)},
          {"lived_experience_evolution_law", "OpaqueDifferentialLaw", huit_value("115", 258, 260)}};
      for (const auto& law : laws)
        trace.provenance.categories[0].push_back(law.expression.source_reference);
      auto result = huit::index_dimension_dynamics_laws(laws, trace);
      assert(result && result.value_if()->entries.size() == 4 &&
             result.value_if()->entries.at("capacity_evolution_law").expression.payload.size() ==
                 2);
      assert(!huit::index_dimension_dynamics_laws(laws, trace, true));
      laws[0].role = laws[1].role;
      assert(!huit::index_dimension_dynamics_laws(laws, trace));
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
  auto add_edge = [&](unsigned id) {
    input.relations.push_back({inv::detail::relation_id(id - 1), inv::detail::object_id(id),
                               inv::detail::object_id(1), "refers_to", ref(id)});
  };
  for (auto id : ids) {
    input.records.push_back({inv::detail::object_id(id),
                             std::string(inv::detail::objects[id - 1].type), opaque(id), opaque(id),
                             feature == 8 ? inv::detail::mapping(id) : std::vector<std::string>{}});
    if (feature != 8 && id > 1)
      add_edge(id);
  }
  if (feature == 8)
    for (unsigned id = 2; id <= 69; ++id)
      add_edge(id);
  auto result = run(input);
  assert(result && result.value_if()->result_type == type &&
         result.value_if()->preserved.records.size() == ids.size());
  assert(result.value_if()->preserved.records.front().statement.canonical() ==
         input.records.front().statement.canonical());
  auto bad = input;
  bad.records.push_back(bad.records.front());
  assert(!run(bad));
  bad = input;
  bad.records[0].object_id = "unknown";
  assert(!run(bad));
  bad = input;
  bad.request_promotion = true;
  assert(!run(bad));
  bad = input;
  bad.records[0].statement.source_reference.line_range.reset();
  assert(!run(bad));
  bad = input;
  bad.relations[0].target_id = "unknown";
  assert(!run(bad));
  if (feature == 4 || feature == 5 || feature == 3) {
    bad = input;
    bad.root.reset();
    assert(!run(bad));
  }
  if (feature == 8) {
    bad = input;
    bad.records[1].unresolved_ids.clear();
    assert(run(bad).error_if()->stable_code == "UnresolvedMappingLoss");
    bad = input;
    std::swap(bad.records[1].unresolved_ids, bad.records[2].unresolved_ids);
    assert(!run(bad));
  }
}
