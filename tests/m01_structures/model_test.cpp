#include <cassert>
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
void disciple(unsigned n) {
  auto refs = dis::detail::references(n);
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
  assert(r.value_if()->source_relations().size() == refs.size());
  if (n == 4)
    assert(r.value_if()->master_dependency_scope() == "symbol_only;blocks_execution_only");
  if (n == 3 || n == 5)
    assert(!r.value_if()->behavior().empty());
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
  auto r = call(e, t, u);
  assert(r && r.value_if()->unresolved().size() == 29 &&
         r.value_if()->source_objects() == com::detail::objects(n));
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes, n));
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1), n));
  auto bad = e;
  bad.operation = "request_scientific_execution";
  code(call(bad, t, u), "COMMUNITY_ERR_UNSUPPORTED_EXECUTION_REQUEST");
  bad = e;
  bad.operation = "validate_feature_specification";
  bad.supplied_source_references = t;
  assert(call(bad, t, u).value_if()->canonical() == bytes);
  auto uu = u;
  std::swap(uu[0], uu[1]);
  code(call(e, t, uu), "COMMUNITY_ERR_UNRESOLVED_NOT_PRESERVED");
  auto tt = t;
  tt.categories[2].clear();
  code(call(e, tt, u), "COMMUNITY_ERR_SOURCE_ARTIFACT_MISSING");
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
  auto r = R::bind_symbolic_equation_definitions(e);
  assert(r);
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes));
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1)));
  code(R::bind_symbolic_equation_definitions(e, true), "FAIL_HUIT_006_OPERATION");
  auto bad = e;
  bad.equations["just_mean_equation"].source_reference = huit::detail::reference(true);
  code(R::bind_symbolic_equation_definitions(bad), "FAIL_HUIT_006_OPERATION");
  bad = e;
  bad.unresolved_refs.pop_back();
  code(R::bind_symbolic_equation_definitions(bad), "FAIL_HUIT_006_MISSING_TRACE");
  code(R::bind_symbolic_equation_definitions(e, false, true), "FAIL_HUIT_006_SCIENTIFIC_INVENTION");
}
void ethics() {
  auto t = trace(inv::detail::paths());
  auto v = opaque("OpaqueSymbolId", t.categories[0][0], "symbol");
  inv::CollectiveEthicsEvidence e{std::string(inv::feature_id),
                                  "deferred_for_targeted_extraction",
                                  inv::detail::ids(),
                                  {"TLC-EA-INVARIANTS-006-001"},
                                  {},
                                  t,
                                  {v, v, v, v, v, v, v},
                                  {v}};
  using R = inv::SymbolicCollectiveEthicsInvariant;
  auto r = R::construct_collective_ethics_invariant_expression(e);
  assert(r);
  const auto& roots = r.value_if()->roots();
  assert(roots[0].kind == "integral" && roots[0].children[1].kind == "multiply" &&
         roots[0].children[1].children[1].children[0].kind == "det" &&
         roots[1].children[0].kind == "derivative" && roots[2].children[0].kind == "apply");
  auto bytes = r.value_if()->canonical();
  assert(R::from_wire(bytes));
  assert(!R::from_wire(bytes.substr(0, bytes.size() - 1)));
  code(R::construct_collective_ethics_invariant_expression(e, true),
       "ScientificEvaluationProhibited");
  auto bad = e;
  bad.symbols.metric_symbol.payload.clear();
  code(R::construct_collective_ethics_invariant_expression(bad), "MissingRequiredSymbol");
  bad = e;
  bad.evidence_ids.pop_back();
  code(R::construct_collective_ethics_invariant_expression(bad), "MissingCollectiveEthicsEvidence");
  bad = e;
  bad.catalogue_status = "approved";
  code(R::construct_collective_ethics_invariant_expression(bad), "PreservationViolation");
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
