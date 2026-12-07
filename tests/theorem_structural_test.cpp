#include <cassert>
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
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string n = argv[1];
  if (n == "001") {
    auto claim = assemble_experiential_conservation_claim(
        opaque(), opaque(), {"bounded-energy", "controlled-variation", "stationary-law"});
    assert(claim && claim.value_if()->metadata.proof_status == "partial" &&
           claim.value_if()->experience.payload.size() == 2);
    assert(!assemble_experiential_conservation_claim({}, opaque(), {}));
    assert(!assemble_experiential_conservation_claim(opaque(), opaque(),
                                                     {"bounded-energy", "stationary-law"}));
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
    auto result = run(records);
    assert(result && result.value_if()->records.size() == records.size());
    assert(result.value_if()->records[0].expression.canonical() ==
           records[0].expression.canonical());
    assert(result.value_if()->find_object(records[0].object_id) &&
           result.value_if()->find_role(records[0].role));
    assert(!result.value_if()->find_object("unknown") && !result.value_if()->find_role("unknown"));
    auto bad = records;
    bad.pop_back();
    assert(!run(bad));
    bad = records;
    bad[0].role = bad[1].role;
    assert(!run(bad));
    bad = records;
    bad[0].object_id = bad[1].object_id;
    assert(!run(bad));
  } else if (n == "004") {
    auto h = construct_transmission_ergodicity_hypothesis(opaque(), opaque());
    assert(h && h.value_if()->metadata.scientific_status == "hypothesis_not_verified");
    assert(construct_transmission_ergodicity_hypothesis({}, opaque()).error_if()->stable_code ==
           "MISSING_OPERATOR_SYMBOL");
    assert(construct_transmission_ergodicity_hypothesis(opaque(), {}).error_if()->stable_code ==
           "MISSING_ERGODICITY_CONDITION");
    assert(construct_transmission_ergodicity_hypothesis(opaque(21, 21), opaque())
               .error_if()
               ->stable_code == "SOURCE_REFERENCE_MISMATCH");
  } else if (n == "005") {
    SourcedClaim t{"transform", opaque(54, 55)}, r{"remove", opaque(66, 67)};
    auto result = register_cns_operator_claims(t, {{"Message", r}});
    assert(result && result.value_if()->metadata.scientific_status == "blocked_local");
    assert(!register_cns_operator_claims({}, {{"Message", r}}));
    assert(!register_cns_operator_claims(t, {}));
    r.identity = t.identity;
    assert(register_cns_operator_claims(t, {{"Message", r}}).error_if()->stable_code ==
           "CLAIM_FAMILY_COLLISION");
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
    auto result = index_theorem_declarations(rows);
    assert(result);
    assert(result.value_if()->lookup(detail::object("009")).value_if()->proof_status == "absent");
    assert(!result.value_if()->lookup("unknown"));
    auto bad = rows;
    bad[0].proof_status = {};
    assert(!index_theorem_declarations(bad));
    bad = rows;
    bad[1].explicit_quantifier_count = {};
    assert(!index_theorem_declarations(bad));
    bad = rows;
    bad.push_back(rows[0]);
    assert(!index_theorem_declarations(bad));
  } else if (n == "007") {
    std::map<std::string, OpaqueValue> objects;
    for (auto id : {"001", "012", "013", "015"})
      objects.emplace(detail::object(id), opaque());
    std::vector<ContextRelation> edges{{detail::relation("011"), detail::object("001"), opaque()},
                                       {detail::relation("012"), detail::object("012"), opaque()},
                                       {detail::relation("014"), detail::object("015"), opaque()}};
    std::vector<std::string> missing{detail::unresolved("002"), detail::unresolved("003"),
                                     detail::unresolved("004")};
    assert(construct_community_stability_state(opaque(), opaque(), objects, edges, missing));
    assert(!construct_community_stability_state({}, opaque(), objects, edges, missing));
    assert(!construct_community_stability_state(opaque(), {}, objects, edges, missing));
    edges[0].target = "unknown";
    assert(!construct_community_stability_state(opaque(), opaque(), objects, edges, missing));
  } else if (n == "008") {
    std::array<std::string, 8> labels{"Message",    "Principles",   "Values",   "Virtues",
                                      "Capacities", "Competencies", "Practice", "Lived Experience"};
    std::array<std::string, 8> ids{"001", "005", "007", "008", "009", "010", "011", "012"};
    std::vector<DimensionRole> roles;
    for (std::size_t i = 0; i < 8; ++i)
      roles.push_back({i + 1, labels[i], opaque(), detail::unresolved(ids[i])});
    std::reverse(roles.begin(), roles.end());
    auto result = assemble_eight_dimension_sufficiency_roles(roles);
    assert(result && result.value_if()->roles[0].ordinal == 1);
    auto bad = roles;
    bad.pop_back();
    assert(!assemble_eight_dimension_sufficiency_roles(bad));
    bad = roles;
    bad[0].ordinal = bad[1].ordinal;
    assert(!assemble_eight_dimension_sufficiency_roles(bad));
    bad = roles;
    bad[0].unresolved_mapping = "unknown";
    assert(!assemble_eight_dimension_sufficiency_roles(bad));
  } else if (n == "009") {
    DimensionRole p{2, "Principles", opaque(82, 82), detail::unresolved("006")};
    assert(construct_principles_role_descriptor(p, opaque(82, 82)));
    p.label = "Values";
    assert(!construct_principles_role_descriptor(p, opaque(82, 82)));
    p.label = "Principles";
    p.ordinal = 3;
    assert(!construct_principles_role_descriptor(p, opaque(82, 82)));
    p.ordinal = 2;
    p.unresolved_mapping = "";
    assert(!construct_principles_role_descriptor(p, opaque(82, 82)));
  } else
    assert(false);
}
