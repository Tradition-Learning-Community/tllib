#include "acceptance_evidence.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <string>
#include <tllib/domains/master/opaque_examination.hpp>
#include <vector>

using namespace tllib;
using namespace tllib::domains::master;
namespace p = providers;
namespace r = runtime;
namespace rs = runtime::resources;
// Independent oracle fixtures, not a second production contract catalogue.
// Transcribed from the nine pinned oracle.yaml and handoff contract.json files.
// Host provenance/symbols below remain technical fixtures only.
struct OracleFixture {
  std::string_view feature_id, operation_id;
  std::vector<std::string_view> objects, relations, unresolved;
  std::string_view dependency, payload;
};
static const std::array<OracleFixture, 9> oracle_fixtures = {{
    {"TLC-FC-00-MASTER-003", "EVALUATE-ADMISSIBLE-MASTER-CONSTRAINTS",
     {"TLC-SO-MASTER-007", "TLC-SO-MASTER-032", "TLC-SO-MASTER-033"},
     {"TLC-SR-MASTER-006", "TLC-SR-MASTER-030"},
     {},
     "community", R"({"token":"preserved_without_interpretation"})"},
    {"TLC-FC-00-MASTER-004", "EVALUATE-RESERVED-MASTER-CONSTRAINTS",
     {"TLC-SO-MASTER-004", "TLC-SO-MASTER-006", "TLC-SO-MASTER-017", "TLC-SO-MASTER-018",
      "TLC-SO-MASTER-019", "TLC-SO-MASTER-020", "TLC-SO-MASTER-021", "TLC-SO-MASTER-034"},
     {"TLC-SR-MASTER-003", "TLC-SR-MASTER-005", "TLC-SR-MASTER-016", "TLC-SR-MASTER-017",
      "TLC-SR-MASTER-018", "TLC-SR-MASTER-019", "TLC-SR-MASTER-020", "TLC-SR-MASTER-031",
      "TLC-SR-MASTER-036", "TLC-SR-MASTER-037"},
     {"TLC-GU-00319", "TLC-GU-00321", "TLC-GU-00328", "TLC-GU-00329", "TLC-GU-00330",
      "TLC-GU-00332", "TLC-GU-00339", "TLC-RELISS-MASTER-003", "TLC-UT-MASTER-002",
      "TLC-UT-MASTER-004", "TLC-UT-MASTER-011", "TLC-UT-MASTER-012", "TLC-UT-MASTER-013",
      "TLC-UT-MASTER-015", "TLC-UT-MASTER-022"},
     "disciple", R"({"token":"preserved_without_interpretation"})"},
    {"TLC-FC-00-MASTER-007", "EVALUATE-ADMISSIBLE-MASTER-DYNAMICS",
     {"TLC-SO-MASTER-026", "TLC-SO-MASTER-036"},
     {"TLC-SR-MASTER-026", "TLC-SR-MASTER-033"},
     {},
     "", R"({"trajectory":"opaque"})"},
    {"TLC-FC-00-MASTER-008", "EVALUATE-RESERVED-MASTER-DYNAMICS",
     {"TLC-SO-MASTER-025", "TLC-SO-MASTER-027", "TLC-SO-MASTER-028"},
     {"TLC-SR-MASTER-025", "TLC-SR-MASTER-027", "TLC-SR-MASTER-028"},
     {"TLC-GU-00333", "TLC-GU-00334", "TLC-GU-00335", "TLC-UT-MASTER-016", "TLC-UT-MASTER-017",
      "TLC-UT-MASTER-018"},
     "", R"({"dynamics":"opaque"})"},
    {"TLC-FC-00-MASTER-009", "EVALUATE-MASTER-RUPTURE-EQUATION",
     {"TLC-SO-MASTER-031"},
     {},
     {"TLC-GU-00338", "TLC-UT-MASTER-021"},
     "", R"({"equation_result":"opaque"})"},
    {"TLC-FC-00-MASTER-010", "EVALUATE-MASTER-INVARIANTS",
     {"TLC-SO-MASTER-022", "TLC-SO-MASTER-023", "TLC-SO-MASTER-024"},
     {"TLC-SR-MASTER-021", "TLC-SR-MASTER-022", "TLC-SR-MASTER-023", "TLC-SR-MASTER-024",
      "TLC-SR-MASTER-031"},
     {"TLC-GU-00331", "TLC-GU-00332", "TLC-RELISS-MASTER-001", "TLC-RELISS-MASTER-003",
      "TLC-UT-MASTER-014", "TLC-UT-MASTER-015"},
     "", R"({"invariant_checks":"opaque"})"},
    {"TLC-FC-00-MASTER-011", "EVALUATE-MASTER-METRICS",
     {"TLC-SO-MASTER-005", "TLC-SO-MASTER-011", "TLC-SO-MASTER-030"},
     {"TLC-SR-MASTER-004", "TLC-SR-MASTER-010", "TLC-SR-MASTER-026", "TLC-SR-MASTER-029"},
     {"TLC-GU-00320", "TLC-GU-00324", "TLC-GU-00337", "TLC-RELISS-MASTER-002",
      "TLC-UT-MASTER-003", "TLC-UT-MASTER-007", "TLC-UT-MASTER-020"},
     "", R"({"metrics":"opaque"})"},
    {"TLC-FC-00-MASTER-012", "EVALUATE-MASTER-OPERATORS",
     {"TLC-SO-MASTER-013", "TLC-SO-MASTER-014", "TLC-SO-MASTER-029"},
     {"TLC-SR-MASTER-012", "TLC-SR-MASTER-013", "TLC-SR-MASTER-028"},
     {"TLC-GU-00321", "TLC-GU-00325", "TLC-GU-00326", "TLC-GU-00328", "TLC-GU-00336",
      "TLC-UT-MASTER-004", "TLC-UT-MASTER-008", "TLC-UT-MASTER-009", "TLC-UT-MASTER-011",
      "TLC-UT-MASTER-019"},
     "community", R"({"operator_result":"opaque"})"},
    {"TLC-FC-00-MASTER-014", "EVALUATE-MASTER-DISCIPLE-RELATION",
     {"TLC-SO-MASTER-003"},
     {"TLC-SR-MASTER-002", "TLC-SR-MASTER-029"},
     {"TLC-GU-00343", "TLC-RELISS-MASTER-002", "TLC-UT-MASTER-026"},
     "disciple", R"({"relation_result":"opaque"})"},
}};
static shared::ScientificReference ref(std::string id) {
  // Technical provenance fixture, not a new scientific source or entity.
  return {"fixture/source", std::move(id), {}, {}, std::string(specs_snapshot), {}};
}
static shared::ReferenceCollection refs(std::span<const std::string_view> ids) {
  shared::ReferenceCollection out;
  out.kind = shared::CollectionKind::ordered_set;
  out.minimum = ids.size();
  out.maximum = ids.size();
  out.membership = "exact";
  out.ordering = "required";
  out.duplicates = "forbidden";
  for (auto id : ids)
    out.members.emplace_back(ref(std::string(id)));
  return out;
}
static OpaqueExaminationRequest fixture(const OpaqueContract& contract, std::string_view payload) {
  OpaqueExaminationRequest req{*core::FeatureId::parse(contract.feature_id).value_if(),
                               refs(contract.objects),
                               refs(contract.relations),
                               {},
                               {}};
  for (auto id : contract.unresolved)
    req.unresolved.push_back({std::string(id), "fixture", ref(std::string(id)), "fixture",
                              shared::UnresolvedStatus::preserved_unresolved});
  req.source_provenance.categories[0].push_back(ref(std::string(contract.feature_id)));
  req.opaque_inputs =
      shared::OpaqueValue{"fixture.opaque", std::string(payload), ref("opaque-input"), "bytes"};
  return req;
}
template <class T> static bool is_error(const core::Result<T>& result, std::string_view code) {
  return !result && result.error_if()->stable_code == code;
}
class Echo final : public p::Provider {
public:
  mutable int calls = 0;
  bool fail = false, missing_status = false;
  std::string reported_status = "unresolved";
  const OpaqueExaminationRequest* expected = nullptr;
  const OpaqueContract* contract = nullptr;
  core::Result<p::ProviderResponse> invoke(const p::ProviderRequest& request,
                                           const r::ExecutionContext&) const override {
    ++calls;
    assert(request.examination.reference_bundle);
    const auto& envelope = *request.examination.reference_bundle;
    assert(envelope.references.at("scientific_object_refs").canonical() ==
           expected->objects.canonical());
    assert(envelope.references.at("relation_refs").canonical() == expected->relations.canonical());
    assert(envelope.provenance.canonical() == expected->source_provenance.canonical());
    assert(envelope.unresolved.size() == expected->unresolved.size());
    for (std::size_t i = 0; i < envelope.unresolved.size(); ++i)
      assert(envelope.unresolved[i].canonical() == expected->unresolved[i].canonical());
    assert(request.operation_id == contract->operation_id);
    assert(request.examination.opaque_input &&
           request.examination.opaque_input->canonical() == expected->opaque_inputs->canonical());
    assert(request.payload == expected->opaque_inputs->payload);
    if (contract->dependency.empty())
      assert(!request.examination.external_symbol);
    else
      assert(request.examination.external_symbol &&
             request.examination.dependency_domain == contract->dependency);
    if (fail)
      return core::Error{core::ErrorCode::unavailable_capability,
                         "fixture failure",
                         {},
                         {},
                         {},
                         "FIXTURE_FAILURE"};
    return p::ProviderResponse{"fixture.output",
                               request.payload,
                               {},
                               {},
                               missing_status ? std::nullopt
                                              : std::optional<std::string>(reported_status)};
  }
};
static void run_contract(const OracleFixture& oracle, std::string_view payload) {
  const OpaqueContract contract{oracle.feature_id, oracle.operation_id, oracle.objects,
                                oracle.relations, oracle.unresolved, oracle.dependency};
  auto req = fixture(contract, payload);
  auto callback = std::make_shared<Echo>();
  callback->expected = &req;
  callback->contract = &contract;
  auto owner = std::make_shared<int>(1);
  auto access = rs::ResourceAccess::create(owner);
  assert(access);
  auto capability = *p::CapabilityId::parse("fixture.examination").value_if();
  p::ProviderRegistry::Builder builder;
  assert(builder.add({{capability,
                       {1, 0, 0},
                       "fixture.echo",
                       "fixture.input",
                       "fixture.output",
                       "fixture only",
                       false},
                      callback,
                      [](std::string_view) { return true; },
                      [](std::string_view) { return true; },
                      rs::ResourceBinding{"fixture.resource", *access.value_if(), {true, false}}}));
  auto registry = builder.freeze();
  assert(registry);
  const auto& reg = *registry.value_if();
  OpaqueEvaluationSelection selection{{capability, {1, 0, 0}, "fixture.input", "fixture.output"},
                                      "fixture.resource"};
  std::optional<SuppliedReadOnlySymbol> symbol;
  if (!contract.dependency.empty())
    symbol = SuppliedReadOnlySymbol{std::string(contract.dependency), ref("symbol-fixture")};
  auto unresolved =
      examine_opaque(contract.feature_id, req, ExaminationMode::unresolved, reg, {}, selection);
  assert(unresolved && unresolved.value_if()->evaluation_status() == "unresolved" &&
         !unresolved.value_if()->provider_response() && callback->calls == 0);
  const auto& envelope = unresolved.value_if()->descriptor();
  assert(envelope.references.at("scientific_object_refs").canonical() == req.objects.canonical());
  assert(envelope.references.at("relation_refs").canonical() == req.relations.canonical());
  assert(envelope.unresolved.size() == req.unresolved.size());
  for (std::size_t i = 0; i < envelope.unresolved.size(); ++i)
    assert(envelope.unresolved[i].canonical() == req.unresolved[i].canonical());
  assert(envelope.provenance.canonical() == req.source_provenance.canonical());
  assert(is_error(examine_opaque("TLC-FC-00-MASTER-999", req, ExaminationMode::unresolved, reg, {}),
                  "MASTER_INVALID_FEATURE_ID"));
  auto wrong = req;
  wrong.objects.members.emplace_back(std::string("unapproved"));
  assert(is_error(examine_opaque(contract.feature_id, wrong, ExaminationMode::unresolved, reg, {}),
                  "MASTER_REFERENCE_SET_MISMATCH"));
  wrong = req;
  wrong.relations.members.emplace_back(std::string("unapproved"));
  assert(is_error(examine_opaque(contract.feature_id, wrong, ExaminationMode::unresolved, reg, {}),
                  "MASTER_REFERENCE_SET_MISMATCH"));
  if (req.objects.members.size() > 1) {
    wrong = req;
    std::swap(wrong.objects.members[0], wrong.objects.members[1]);
    assert(
        is_error(examine_opaque(contract.feature_id, wrong, ExaminationMode::unresolved, reg, {}),
                 "MASTER_REFERENCE_SET_MISMATCH"));
  }
  if (!req.unresolved.empty()) {
    wrong = req;
    wrong.unresolved.pop_back();
    assert(
        is_error(examine_opaque(contract.feature_id, wrong, ExaminationMode::unresolved, reg, {}),
                 "MASTER_UNRESOLVED_SET_MISMATCH"));
  }
  if (symbol) {
    assert(is_error(
        examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {}, selection),
        "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE"));
    auto wrong_symbol = *symbol;
    wrong_symbol.domain = "wrong-domain";
    assert(is_error(examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                   selection, wrong_symbol),
                    "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE"));
  }
  wrong = req;
  wrong.source_provenance = {};
  assert(is_error(examine_opaque(contract.feature_id, wrong, ExaminationMode::unresolved, reg, {}),
                  "MASTER_PRESERVATION_VIOLATION"));
  assert(callback->calls == 0);
  assert(is_error(examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                 std::nullopt, symbol),
                  "MASTER_OPAQUE_PROVIDER_REQUIRED"));
  auto evaluated = examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                  selection, symbol);
  assert(evaluated && callback->calls == 1 &&
         evaluated.value_if()->evaluation_status() == "unresolved");
  assert(evaluated.value_if()->provider_response()->payload == req.opaque_inputs->payload);
  auto repeated = examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                 selection, symbol);
  assert(repeated && repeated.value_if()->descriptor().canonical() ==
                         evaluated.value_if()->descriptor().canonical());
  assert(repeated.value_if()->provider_response()->payload ==
         evaluated.value_if()->provider_response()->payload);
  assert(repeated.value_if()->evaluation_status() == evaluated.value_if()->evaluation_status());
  callback->fail = true;
  assert(is_error(examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                 selection, symbol),
                  "MASTER_OPAQUE_PROVIDER_FAILURE"));
  callback->fail = false;
  callback->missing_status = true;
  assert(is_error(examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                 selection, symbol),
                  "MASTER_PRESERVATION_VIOLATION"));
  callback->missing_status = false;
  callback->reported_status = "unsupported-status";
  assert(is_error(examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                 selection, symbol),
                  "MASTER_PRESERVATION_VIOLATION"));
  callback->reported_status = "evaluated";
  auto reported = examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {},
                                 selection, symbol);
  assert(reported && reported.value_if()->evaluation_status() == "evaluated");
  assert(reported.value_if()->descriptor().canonical() == envelope.canonical());
  assert(reported.value_if()->provider_response()->evaluation_status == "evaluated");
  assert(reported.value_if()->provider_response()->payload == req.opaque_inputs->payload);
  // A reported provider status does not alter the native scientific envelope.
  // The external provider failure cannot manufacture a result or change source data.
  assert(req.source_provenance.canonical() == envelope.provenance.canonical());
  assert(req.opaque_inputs->payload == payload);

  // Losing access to an evaluator does not erase the existing opaque content.
  const auto calls_before_expiration = callback->calls;
  owner.reset();
  assert(!access.value_if()->available());
  const auto unavailable = examine_opaque(contract.feature_id, req, ExaminationMode::evaluated,
                                          reg, {}, selection, symbol);
  assert(is_error(unavailable, "MASTER_OPAQUE_PROVIDER_FAILURE"));
  assert(unavailable.error_if()->context.at("cause") == "RESOURCE_OWNER_EXPIRED");
  const auto retained = examine_opaque(contract.feature_id, req, ExaminationMode::unresolved,
                                       reg, {}, selection);
  assert(retained && retained.value_if()->descriptor().canonical() == envelope.canonical());
  assert(retained.value_if()->evaluation_status() == "unresolved");
  assert(!retained.value_if()->provider_response());
  assert(req.opaque_inputs->payload == payload && callback->calls == calls_before_expiration);
}
static void run_oracle(const OracleFixture& oracle) {
  run_contract(oracle, oracle.payload);
  // Embedded NUL and empty bytes must not be interpreted by the adapter.
  run_contract(oracle, std::string_view("a\0b", 3));
  if (oracle.feature_id == "TLC-FC-00-MASTER-003")
    run_contract(oracle, {});
}
int main(int argc, char** argv) {
  for (const auto& oracle : oracle_fixtures) {
    if (argc == 1 || (argc == 2 && oracle.feature_id == argv[1])) {
      run_oracle(oracle);
      if (argc == 2) {
        if (oracle.feature_id == "TLC-FC-00-MASTER-003")
          tllib::test::emit_acceptance("AF13-T16", "tllib_master_opaque.003");
        return 0;
      }
      std::cout << oracle.feature_id << " independent oracle technical cases OK\n";
    }
  }
  return argc == 1 ? 0 : 1;
}
