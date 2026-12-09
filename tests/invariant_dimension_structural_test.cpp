#include "acceptance_evidence.hpp"
#include "m01_structures/pinned_artifacts.hpp"
#include <cassert>
#include <map>
#include <tllib/domains/huit_dimensions/structural.hpp>
#include <tllib/domains/invariants/structural.hpp>
namespace inv = tllib::domains::invariants;
namespace huit = tllib::domains::huit_dimensions;
// Source registry section membership, not a scientific classification.
std::string section(unsigned n) {
  const std::set<unsigned> master{2,  3,  4,  5,  6,  17, 18, 19, 20, 21, 22, 23,
                                  24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34};
  const std::set<unsigned> disciple{7,  8,  9,  10, 11, 35, 36, 37, 38, 39, 40, 41,
                                    42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52};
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

#ifdef TLLIB_M01_SPEC_ROOT
// Only the scalar-list and identifier-array shapes used by the locked artifacts.
// This is test-side evidence extraction, never a scientific interpreter.
std::vector<std::string> yaml_list(const std::string& bytes, const std::string& key) {
  const auto pos = bytes.find("\n" + key + ":");
  assert(pos != std::string::npos);
  std::istringstream rows(bytes.substr(pos + 1));
  std::string line;
  std::getline(rows, line);
  std::vector<std::string> result;
  if (line.ends_with("[]"))
    return result;
  while (std::getline(rows, line)) {
    if (line.starts_with("- "))
      result.push_back(line.substr(2));
    else if (line.starts_with("  ") && !result.empty())
      result.back() += " " + line.substr(2);
    else
      break;
  }
  assert(!result.empty());
  return result;
}
std::vector<std::string> json_ids(const std::string& bytes, const std::string& key) {
  const auto start = bytes.find("\"" + key + "\"");
  assert(start != std::string::npos);
  const auto first = bytes.find('[', start);
  const auto last = bytes.find(']', first);
  assert(first != std::string::npos && last != std::string::npos);
  std::vector<std::string> result;
  auto q = bytes.find('"', first + 1);
  while (q != std::string::npos && q < last) {
    const auto end = bytes.find('"', q + 1);
    assert(end != std::string::npos && end < last);
    result.push_back(bytes.substr(q + 1, end - q - 1));
    q = bytes.find('"', end + 1);
  }
  return result;
}
std::string locked_file(const std::string& path) {
  std::ifstream input(std::filesystem::path(TLLIB_M01_SPEC_ROOT) / path, std::ios::binary);
  assert(input.is_open());
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
std::string registry_record(const std::string& bytes, const std::string& field,
                            const std::string& id) {
  const auto prefix = "\n- " + field + ": ";
  const auto start = bytes.find(prefix + id + "\n");
  assert(start != std::string::npos);
  const auto end = bytes.find(prefix, start + prefix.size());
  return bytes.substr(start, end == std::string::npos ? end : end - start);
}
tllib::test::PinnedArtifactChain chain_for(const std::string& feature, const std::string& domain) {
  const std::vector<std::string> paths{
      "registry/math-contracts/" + feature + "/contract.yaml",
      "ir/" + feature + "/ir.prototype.json",
      "registry/optimized-ir/" + domain + "/" + feature + "/ir.yaml",
      "registry/algorithms/" + domain + "/" + feature + "/algorithm.yaml",
      "ir/" + feature + "/test-plan.yaml",
      "registry/oracles/" + domain + "/" + feature + "/oracle.yaml"};
  tllib::shared::Traceability trace;
  for (std::size_t i = 0; i < paths.size(); ++i)
    trace.categories[i + 1].push_back(
        {paths[i], {}, {}, {}, std::string(tllib::generated::specs_commit), {}});
  return tllib::test::read_pinned_chain(feature, domain, trace);
}
void check_contract_identity(const tllib::test::PinnedArtifactChain& chain,
                             const std::string& feature, const std::string& operation,
                             const std::string& input_type, const std::string& output_type) {
  using tllib::test::require_tokens;
  const auto& a = chain.bytes;
  const auto contract = "TLC-LEC-" + feature + "-001";
  require_tokens(a[0], {contract, operation, input_type, output_type});
  require_tokens(a[1], {contract, operation, input_type, output_type});
  require_tokens(a[2], {input_type, output_type});
  require_tokens(a[3], {operation, input_type, output_type});
  require_tokens(a[4], {contract, operation});
  require_tokens(a[5], {operation});
  const auto handoff = locked_file("handoff/features/" + feature + "/acceptance.json");
  require_tokens(handoff, {feature});
}
void check_invariant_chain(const inv::DocumentaryResult& result, const std::string& suffix,
                           const std::string& operation, const std::string& input_type,
                           std::initializer_list<std::string_view> errors, std::string_view ir_post,
                           std::string_view algorithm_post) {
  using tllib::test::require_tokens;
  const auto chain = chain_for(result.feature_id, "invariants");
  const auto& a = chain.bytes;
  check_contract_identity(chain, result.feature_id, operation, input_type, result.result_type);
  const auto& saved = result.preserved;
  std::vector<std::string> objects, relations, unresolved;
  const auto registry =
      locked_file("registry/scientific-objects/invariants/scientific-objects.candidate.yaml");
  const auto relation_registry =
      locked_file("registry/scientific-objects/invariants/scientific-relations.candidate.yaml");
  const auto terms = locked_file("registry/scientific-objects/invariants/unresolved-terms.yaml");
  for (const auto& record : saved.records) {
    objects.push_back(record.object_id);
    const auto entry = registry_record(registry, "provisional_object_id", record.object_id);
    const auto& ref = record.statement.source_reference;
    assert(ref.line_range);
    const auto first = "start_line: " + std::to_string(ref.line_range->start) + "\n";
    const auto last = "end_line: " + std::to_string(ref.line_range->end) + "\n";
    require_tokens(entry, {"object_type: " + record.object_type + "\n", first, last,
                           "source_path: " + ref.source_path + "\n"});
    if (ref.section)
      require_tokens(entry, {"section: " + *ref.section + "\n"});
    for (const auto& id : record.unresolved_ids) {
      unresolved.push_back(id);
      const auto term = registry_record(terms, "unresolved_id", id);
      require_tokens(
          term, {"affected_object_ids:\n  - " + record.object_id + "\n", "status: unresolved"});
    }
  }
  for (const auto& relation : saved.relations) {
    relations.push_back(relation.relation_id);
    const auto entry =
        registry_record(relation_registry, "provisional_relation_id", relation.relation_id);
    require_tokens(entry, {"source_object_id: " + relation.source_id + "\n",
                           "target_object_id: " + relation.target_id + "\n",
                           "relation_type: " + relation.relation_type + "\n"});
  }
  assert(objects == yaml_list(a[0], "scientific_objects_covered"));
  assert(relations == yaml_list(a[0], "scientific_relations_covered"));
  assert(objects == json_ids(a[1], "source_objects"));
  assert(relations == json_ids(a[1], "source_relations"));
  assert(unresolved == yaml_list(a[0], "unresolved_propagated"));
  assert(unresolved == json_ids(a[1], "unresolved_propagated"));
  assert(unresolved == yaml_list(a[2], "unresolved_propagated"));
  assert(unresolved == yaml_list(a[3], "unresolved_conserved"));
  assert(result.reservations == yaml_list(a[0], "scientific_reservations"));
  assert(result.ir_reservations == yaml_list(a[2], "reservations"));
  assert(json_ids(a[1], "provisional_assumptions_propagated") ==
         std::vector<std::string>{saved.assumption_id});
  require_tokens(a[0], {"catalogue_status_preserved: " + saved.catalogue_status,
                        saved.assumption_id, "PRE-INVARIANTS-" + suffix + "-SPECIALIZED",
                        "POST-INVARIANTS-" + suffix + "-EFFECT",
                        "POST-INVARIANTS-" + suffix + "-RESERVATIONS"});
  require_tokens(a[1], {saved.catalogue_status, "PRE-INVARIANTS-" + suffix + "-SPECIALIZED",
                        "POST-INVARIANTS-" + suffix + "-EFFECT",
                        "POST-INVARIANTS-" + suffix + "-RESERVATIONS"});
  require_tokens(
      a[2], {"source_catalogue_status: " + saved.catalogue_status, "immutable: true", ir_post});
  require_tokens(a[3], {algorithm_post});
  for (const auto error : errors) {
    require_tokens(a[2], {error});
    require_tokens(a[3], {error});
    require_tokens(a[5], {error});
  }
}
void check_huit_chain(const std::string& feature, const std::string& suffix,
                      const std::string& operation, const std::string& output_type,
                      const huit::Trace& trace, const std::vector<huit::Law>& laws) {
  using tllib::test::require_tokens;
  const auto chain = chain_for(feature, "huit-dimensions");
  const auto& a = chain.bytes;
  const auto contract = "TLC-LEC-" + feature + "-001";
  require_tokens(a[0], {contract, operation, output_type});
  require_tokens(a[1], {contract, operation, output_type});
  require_tokens(a[2], {operation, output_type, "evaluated: false"});
  require_tokens(a[3], {operation, output_type});
  require_tokens(a[4], {contract, operation});
  require_tokens(a[5], {operation});
  std::vector<std::string> objects;
  for (const auto& law : laws) {
    const auto id = *law.expression.source_reference.object_id;
    objects.push_back(id);
    for (auto i : {0, 1, 2})
      require_tokens(a[i], {law.role, law.kind, id});
    require_tokens(a[3], {law.role, law.kind});
  }
  const auto same_set = [](const std::vector<std::string>& x, const std::vector<std::string>& y) {
    return x.size() == y.size() &&
           std::set<std::string>(x.begin(), x.end()) == std::set<std::string>(y.begin(), y.end());
  };
  assert(same_set(objects, yaml_list(a[0], "scientific_objects_covered")));
  assert(same_set(objects, json_ids(a[1], "source_objects")));
  assert(same_set(trace.unresolved, yaml_list(a[0], "scientific_reservations")));
  assert(same_set(trace.unresolved, json_ids(a[1], "unresolved_propagated")));
  assert(same_set(trace.unresolved, yaml_list(a[2], "unresolved_propagated")));
  assert(same_set(trace.unresolved, yaml_list(a[3], "unresolved_conserved")));
  assert(trace.assumptions == json_ids(a[1], "provisional_assumptions_propagated"));
  for (const auto& assumption : trace.assumptions) {
    require_tokens(a[0], {assumption});
    require_tokens(a[2], {assumption});
  }
  for (auto ending : {"MISSING-TRACE", "OPERATION", "SCIENTIFIC-INVENTION"}) {
    const auto error = "FAIL-HUIT-" + suffix + "-" + ending;
    for (auto i : {0, 1, 2, 3})
      require_tokens(a[i], {error});
  }
  if (suffix == "002") {
    require_tokens(a[2], {"three source phase labels are present",
                          "convergence evaluation and feature-boundary identity remain unresolved",
                          "no operator or payload is evaluated"});
    require_tokens(a[3],
                   {"Gamma and limit remain opaque", "boundary and identity remain unresolved"});
    require_tokens(a[5], {"named phase bindings remain identical",
                          "feature_boundary_status and identity_status equal unresolved"});
  } else {
    require_tokens(a[2], {"catalogue contains exactly four distinct entries",
                          "each entry preserves law kind source object and opaque expression",
                          "no differential or stochastic law is executed"});
    require_tokens(a[3], {"equation payloads and law kinds remain unchanged",
                          "no state transition is simulated"});
    require_tokens(a[5], {"semantic role catalogue is unchanged"});
  }
}
void publish_proofs(const std::string& feature, const std::string& testcase,
                    std::initializer_list<std::string_view> ids) {
  const auto handoff = locked_file("handoff/features/" + feature + "/acceptance.json");
  for (const auto id : ids) {
    assert(handoff.find("\"" + std::string(id) + "\"") != std::string::npos);
    tllib::test::emit_acceptance(id, testcase);
  }
}
#endif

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
        assert(value.feature_boundary_status == "unresolved" &&
               value.identity_status == "unresolved");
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
#ifdef TLLIB_M01_SPEC_ROOT
      check_huit_chain(result.value_if()->feature_id, "002", "build_message_convergence_constraint",
                       result.value_if()->result_type, result.value_if()->trace,
                       {{"convergence_declaration", "OpaqueConvergenceDeclaration", declaration}});
      publish_proofs(result.value_if()->feature_id, "DEV4-structural-huit002",
                     {"HD-002-NOMINAL", "HD-002-MISSING", "HD-002-PHASE", "HD-002-TRACE",
                      "HD-002-OPAQUE", "HD-002-UNRESOLVED", "HD-002-DETERMINISM",
                      "HD-002-METAMORPHIC", "HD-002-NO-CONVERGENCE", "HD-002-IDENTITY",
                      "HD-002-CONFORMANCE"});
#endif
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
#ifdef TLLIB_M01_SPEC_ROOT
      check_huit_chain(result.value_if()->feature_id, "005", "index_dimension_dynamics_laws",
                       result.value_if()->result_type, result.value_if()->trace, laws);
      publish_proofs(result.value_if()->feature_id, "DEV4-structural-huit005",
                     {"HD-005-NOMINAL", "HD-005-MISSING", "HD-005-DUPLICATE", "HD-005-TYPES",
                      "HD-005-CARDINALITY", "HD-005-OPAQUE", "HD-005-NO-SAMPLE",
                      "HD-005-UNRESOLVED", "HD-005-DETERMINISM", "HD-005-METAMORPHIC",
                      "HD-005-CONSERVATION", "HD-005-CONFORMANCE"});
#endif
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
#ifdef TLLIB_M01_SPEC_ROOT
  switch (feature) {
  case 1:
    check_invariant_chain(*result.value_if(), "001", "build_admissibility_constraint_set",
                          "AdmissibilityAxiomRecord[]",
                          {"DuplicateAxiomId", "UnknownAxiomId", "MissingSourceReference",
                           "ScientificEvaluationProhibited"},
                          "output cardinality equals validated input cardinality",
                          "no scientific truth value exists in the result");
    publish_proofs(result.value_if()->feature_id, "DEV4-structural-001",
                   {"INV001-ACCEPT-NOMINAL", "INV001-ACCEPT-PRECONDITION-DUPLICATE",
                    "INV001-ACCEPT-PRECONDITION-UNKNOWN", "INV001-ACCEPT-SOURCE-REFERENCE",
                    "INV001-ACCEPT-OPAQUE", "INV001-ACCEPT-ORDER", "INV001-ACCEPT-DETERMINISM",
                    "INV001-ACCEPT-RESERVATIONS", "INV001-ACCEPT-NO-SCIENCE",
                    "INV001-ACCEPT-CONFORMANCE"});
    break;
  case 2:
    check_invariant_chain(
        *result.value_if(), "002", "index_definition_fragments", "DefinitionFragment[]",
        {"DuplicateDefinitionId", "InvalidCoveredIdentifier", "MissingSourceReference",
         "FeatureStatusPromotion"},
        "every entry is documentary and non-executable",
        "no predicate, truth result, executable state, or inferred type is created");
    publish_proofs(result.value_if()->feature_id, "DEV4-structural-002",
                   {"INV002-ACCEPT-NOMINAL", "INV002-ACCEPT-DUPLICATE", "INV002-ACCEPT-UNKNOWN",
                    "INV002-ACCEPT-SOURCE-RANGE", "INV002-ACCEPT-STATUS", "INV002-ACCEPT-OPAQUE",
                    "INV002-ACCEPT-ORDER", "INV002-ACCEPT-DETERMINISM", "INV002-ACCEPT-ASSUMPTION",
                    "INV002-ACCEPT-CONFORMANCE"});
    break;
  case 3:
    check_invariant_chain(*result.value_if(), "003", "build_invariant_declaration_catalog",
                          "InvariantDeclarationEvidence[]",
                          {"UnknownDeclarationId", "DanglingEvidenceRelation",
                           "MissingSourceReference", "ScientificEvaluationProhibited"},
                          "declaration IDs, object types, source scopes, and linked evidence "
                          "relations equal the validated source evidence",
                          "no new relation or truth claim exists");
    publish_proofs(result.value_if()->feature_id, "DEV4-structural-003",
                   {"INV003-ACCEPT-NOMINAL", "INV003-ACCEPT-UNKNOWN-DECLARATION",
                    "INV003-ACCEPT-DANGLING-RELATION", "INV003-ACCEPT-SCOPE",
                    "INV003-ACCEPT-OPAQUE", "INV003-ACCEPT-DETERMINISM",
                    "INV003-ACCEPT-RESERVATIONS", "INV003-ACCEPT-NO-INFERRED-RELATIONS",
                    "INV003-ACCEPT-NO-SCIENCE", "INV003-ACCEPT-CONFORMANCE"});
    break;
  case 4:
    check_invariant_chain(
        *result.value_if(), "004", "declare_disciple_invariant_scope",
        "DiscipleInvariantScopeEvidence",
        {"WrongScopeObject", "MissingRootReference", "StatusPromotionProhibited"},
        "output scope is disciple and source root reference is unchanged",
        "no scope member, predicate, validation result, or truth value is invented");
    publish_proofs(
        result.value_if()->feature_id, "DEV4-structural-004",
        {"INV004-ACCEPT-NOMINAL", "INV004-ACCEPT-WRONG-OBJECT", "INV004-ACCEPT-MISSING-ROOT",
         "INV004-ACCEPT-OPAQUE", "INV004-ACCEPT-NO-MEMBERS", "INV004-ACCEPT-PROMOTION",
         "INV004-ACCEPT-DETERMINISM", "INV004-ACCEPT-RESERVATIONS", "INV004-ACCEPT-CONFORMANCE"});
    break;
  case 5:
    check_invariant_chain(*result.value_if(), "005", "attach_interpretation_annotations",
                          "InterpretationAnnotation[]",
                          {"UnknownAnnotationId", "AnnotationTargetMismatch", "DuplicateIdentifier",
                           "StatusPromotionProhibited"},
                          "annotations are non-normative and cannot change truth or status",
                          "result contains no computed truth, score, or status change");
    publish_proofs(result.value_if()->feature_id, "DEV4-structural-005",
                   {"INV005-ACCEPT-NOMINAL", "INV005-ACCEPT-UNKNOWN", "INV005-ACCEPT-TARGET",
                    "INV005-ACCEPT-DUPLICATE", "INV005-ACCEPT-OPAQUE",
                    "INV005-ACCEPT-TRUTH-NEUTRALITY", "INV005-ACCEPT-PROMOTION",
                    "INV005-ACCEPT-DETERMINISM", "INV005-ACCEPT-RESERVATIONS",
                    "INV005-ACCEPT-CONFORMANCE"});
    break;
  case 7:
    check_invariant_chain(
        *result.value_if(), "007", "construct_disintegration_relation",
        "RelationEndpointsAndEvidence",
        {"UnknownRelationId", "EndpointMismatch", "MissingSourceReference"},
        "one relation record exists with exact source, target, relation ID, and evidence reference",
        "no inferred edge or relation property exists");
    publish_proofs(result.value_if()->feature_id, "DEV4-structural-007",
                   {"INV007-ACCEPT-NOMINAL", "INV007-ACCEPT-RELATION-ID", "INV007-ACCEPT-ENDPOINT",
                    "INV007-ACCEPT-EVIDENCE", "INV007-ACCEPT-OPAQUE", "INV007-ACCEPT-NO-INFERENCE",
                    "INV007-ACCEPT-DETERMINISM", "INV007-ACCEPT-RESERVATIONS",
                    "INV007-ACCEPT-CONFORMANCE"});
    break;
  case 8:
    check_invariant_chain(
        *result.value_if(), "008", "assemble_invariant_state_vocabulary", "StateTermEvidence[]",
        {"UnknownStateTermId", "DuplicateIdentifier", "UnresolvedMappingLoss"},
        "each of the eleven unresolved IDs is attached exactly to its source-mapped affected term",
        "no state execution semantics or resolution claim exists");
    publish_proofs(
        result.value_if()->feature_id, "DEV4-structural-008",
        {"INV008-ACCEPT-NOMINAL", "INV008-ACCEPT-UNKNOWN-TERM", "INV008-ACCEPT-DUPLICATE",
         "INV008-ACCEPT-MISSING-UNRESOLVED", "INV008-ACCEPT-EXTRA-UNRESOLVED",
         "INV008-ACCEPT-MISATTACHED", "INV008-ACCEPT-OPAQUE", "INV008-ACCEPT-NO-TRANSITIONS",
         "INV008-ACCEPT-DETERMINISM", "INV008-ACCEPT-RESERVATIONS", "INV008-ACCEPT-CONFORMANCE"});
    break;
  case 10:
    check_invariant_chain(
        *result.value_if(), "010", "index_state_interpretation_fragments",
        "StateInterpretationFragment[]",
        {"DuplicateStateFragmentId", "InvalidCoveredIdentifier", "MissingSourceReference",
         "OperationalStatePromotion"},
        "every entry is non-operational and carries rejected_as_feature source metadata",
        "no state, transition, ordering, equality, or operational result is created");
    publish_proofs(result.value_if()->feature_id, "DEV4-structural-010",
                   {"INV010-ACCEPT-NOMINAL", "INV010-ACCEPT-DUPLICATE", "INV010-ACCEPT-UNKNOWN",
                    "INV010-ACCEPT-SOURCE", "INV010-ACCEPT-PROMOTION", "INV010-ACCEPT-OPAQUE",
                    "INV010-ACCEPT-NO-STATE-SEMANTICS", "INV010-ACCEPT-DETERMINISM",
                    "INV010-ACCEPT-STATUS", "INV010-ACCEPT-CONFORMANCE"});
    break;
  default:
    assert(false);
  }
#endif
}
