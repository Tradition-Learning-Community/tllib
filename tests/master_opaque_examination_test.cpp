#include "acceptance_evidence.hpp"
#include <cassert>
#include <iostream>
#include <string>
#include <tllib/domains/master/opaque_examination.hpp>

using namespace tllib;
using namespace tllib::domains::master;
namespace p = providers;
namespace r = runtime;
namespace rs = runtime::resources;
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
static OpaqueExaminationRequest fixture(const OpaqueContract& contract) {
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
      shared::OpaqueValue{"fixture.opaque", std::string("a\0b", 3), ref("opaque-input"), "bytes"};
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
static void run_contract(const OpaqueContract& contract) {
  auto req = fixture(contract);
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
  if (symbol)
    assert(is_error(
        examine_opaque(contract.feature_id, req, ExaminationMode::evaluated, reg, {}, selection),
        "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE"));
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
  assert(req.opaque_inputs->payload == std::string("a\0b", 3));
}
int main(int argc, char** argv) {
  if (argc == 2) {
    const auto* contract = find_opaque_contract(argv[1]);
    assert(contract);
    run_contract(*contract);
    if (contract->feature_id == "TLC-FC-00-MASTER-003")
      tllib::test::emit_acceptance("AF13-T16", "tllib_master_opaque.003");
    return 0;
  }
  for (const auto& contract : opaque_contracts) {
    run_contract(contract);
    std::cout << contract.feature_id << " local technical cases OK\n";
  }
}
