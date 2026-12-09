#include "acceptance_evidence.hpp"

#include <tllib/shared/contracts.hpp>

#include <cassert>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
using namespace tllib;

namespace {
using namespace tllib::shared;

core::FeatureId master_id() {
  const auto id = core::FeatureId::parse("TLC-FC-00-MASTER-005");
  assert(id);
  return *id.value_if();
}

ScientificReference master_source() {
  return {"maths/00-master/master.md", {}, {}, {}, {}, {}};
}

UnresolvedItem unresolved_fixture() {
  // Supplemental carrier fields are test-only; the source path is normative.
  return {"fixture-unresolved",
          "fixture",
          {"registry/scientific-review/engineering-disposition.yaml", {}, {}, {}, {}, {}},
          "fixture-scope",
          UnresolvedStatus::preserved_unresolved};
}

StructuredError mismatch_error() {
  // The shared carrier receives the already detected condition; this is not
  // a Master feature implementation or a proof of Master mismatch detection.
  return {"MASTER_REFERENCE_SET_MISMATCH",
          "invalid_input",
          "reference set mismatch",
          master_id(),
          Recoverability::implementation_defined,
          PublicResult::no_partial_result,
          FailureAtomicity::no_observable_partial_result,
          {}};
}

DescriptorEnvelope empty_envelope() {
  return {master_id(), "declaration", {}, {}, {}, {}};
}

std::vector<std::string> transported(std::string_view bytes, std::string_view contract) {
  const auto wire_copy = wire::roundtrip(bytes, contract);
  assert(wire_copy && *wire_copy.value_if() == bytes);
  const auto fields = wire::decode(*wire_copy.value_if(), contract);
  assert(fields);
  return *fields.value_if();
}

void run_acceptance(std::string_view id, const char* specs_root) {
  if (id == "HC-FID-001") {
    const auto value = core::FeatureId::parse("TLC-FC-00-MASTER-005");
    assert(value && value.value_if()->str() == "TLC-FC-00-MASTER-005");
  } else if (id == "HC-FID-002") {
    const auto value = core::FeatureId::parse("tlc-fc-00-master-005");
    assert(!value && value.error_if() && !value.value_if());
  } else if (id == "HC-FID-003") {
    const auto original = master_id();
    wire::Writer w("TLC-HC-FEATURE-ID");
    w.add(original.str());
    const auto fields = transported(w.data, "TLC-HC-FEATURE-ID");
    assert(fields.size() == 4);
    const auto restored = core::FeatureId::parse(fields.at(3));
    assert(restored && *restored.value_if() == original);
  } else if (id == "HC-SREF-001") {
    auto ref = master_source();
    ref.section = "3. Structure interne du Maître (7-uplet)";
    ref.line_range = LineRange{41, 47};
    const auto accepted = validate(ref);
    assert(accepted && *accepted.value_if() == ref);
  } else if (id == "HC-SREF-002") {
    const auto result = validate(ScientificReference{"../outside.md", {}, {}, {}, {}, {}});
    assert(!result && result.error_if() && !result.value_if());
  } else if (id == "HC-SREF-003") {
    auto ref = master_source();
    ref.object_id = "TLC-SO-MASTER-008";
    const auto fields = transported(ref.canonical(), "TLC-HC-SCIENTIFIC-REFERENCE");
    assert(fields.size() == 10 && fields.at(3) == ref.source_path && fields.at(4) == "1" &&
           fields.at(5) == *ref.object_id);
    assert(fields.at(6) == "0" && fields.at(7) == "0" && fields.at(8) == "0" &&
           fields.at(9) == "0");
    ScientificReference restored{fields.at(3), fields.at(5), {}, {}, {}, {}};
    assert(validate(restored) && restored == ref);
  } else if (id == "HC-RCOL-001") {
    const auto kind = collection_kind("ordered_set");
    assert(kind && *kind.value_if() == CollectionKind::ordered_set);
  } else if (id == "HC-RCOL-002") {
    const auto kind = collection_kind("vector");
    assert(!kind && kind.error_if());
  } else if (id == "HC-RCOL-003") {
    ReferenceCollection collection;
    collection.kind = CollectionKind::ordered_set;
    collection.ordering = "preserved";
    collection.duplicates = "forbidden";
    collection.members = {std::string("TLC-SR-MASTER-007"), std::string("TLC-SR-MASTER-008")};
    const auto result = validate(collection);
    assert(result && result.value_if()->members == collection.members);
    const auto fields = transported(result.value_if()->canonical(), "TLC-HC-REFERENCE-COLLECTION");
    assert(fields.size() >= 4);
    const auto start = fields.size() - 4;
    assert(fields.at(start) == "identity");
    assert(fields.at(start + 1) == "TLC-SR-MASTER-007");
    assert(fields.at(start + 2) == "identity");
    assert(fields.back() == "TLC-SR-MASTER-008");
    collection.members.push_back(collection.members.front());
    assert(!validate(collection));
  } else if (id == "HC-OPA-001" || id == "HC-OPA-002") {
    const std::string payload =
        id == "HC-OPA-001" ? R"({"opaque":true})" : R"({"unknown_field":"preserve"})";
    // For OPA-002, required carrier metadata is supplemental fixture data.
    OpaqueValue value{"TLC-SO-MASTER-008", payload, master_source(), {}};
    const auto result = validate(value);
    assert(result && result.value_if()->payload == payload &&
           result.value_if()->semantic_type_id == value.semantic_type_id);
    const auto fields = transported(result.value_if()->canonical(), "TLC-HC-OPAQUE-VALUE");
    assert(fields.size() == 7 && fields.at(3) == value.semantic_type_id &&
           fields.at(4) == payload && fields.at(5) == value.source_reference.canonical());
    // The shared operation returns the same opaque bytes, not a scientific result.
  } else if (id == "HC-OPA-003") {
    const auto result = validate(OpaqueValue{"", "{}", master_source(), {}});
    assert(!result && result.error_if() && !result.value_if());
  } else if (id == "HC-ERR-001") {
    const auto first = validate(mismatch_error());
    assert(first);
    const auto first_error = to_core_error(*first.value_if());
    for (int i = 0; i < 3; ++i) {
      const auto next = validate(mismatch_error());
      assert(next);
      const auto delivered = to_core_error(*next.value_if());
      assert(delivered.stable_code == first_error.stable_code &&
             delivered.stable_code == "MASTER_REFERENCE_SET_MISMATCH");
    }
  } else if (id == "HC-ERR-002") {
    const auto err = mismatch_error();
    const auto fields = transported(err.canonical(), "TLC-HC-STRUCTURED-ERROR");
    assert(fields.at(3) == "MASTER_REFERENCE_SET_MISMATCH" &&
           fields.back() == "implementation_defined");
    const core::Result<DescriptorEnvelope> failed(to_core_error(err));
    assert(failed.error_if() && failed.error_if()->stable_code == fields.at(3));
  } else if (id == "HC-ERR-003") {
    const auto err = mismatch_error();
    assert(err.public_result == PublicResult::no_partial_result &&
           err.failure_atomicity == FailureAtomicity::no_observable_partial_result);
    const core::Result<DescriptorEnvelope> failed(to_core_error(err));
    assert(!failed && failed.error_if() && !failed.value_if());
    // A real failed validation also publishes no descriptor or partial value.
    auto envelope = empty_envelope();
    envelope.representation.clear();
    const auto rejected = validate(envelope);
    assert(!rejected && rejected.error_if() && !rejected.value_if());
  } else if (id == "HC-TRC-001") {
    const Traceability record;
    const auto result = validate(record);
    assert(result && result.value_if()->categories.size() == 8);
    assert(Traceability::names.at(0) == "scientific_sources");
    assert(Traceability::names.at(1) == "mathematical_contracts");
    assert(Traceability::names.at(2) == "source_irs");
    assert(Traceability::names.at(3) == "finalized_irs");
    assert(Traceability::names.at(4) == "algorithm_specifications");
    assert(Traceability::names.at(5) == "test_plans");
    assert(Traceability::names.at(6) == "acceptance_oracles");
    assert(Traceability::names.at(7) == "scientific_decisions");
    for (const auto& refs : result.value_if()->categories)
      assert(refs.empty());
  } else if (id == "HC-TRC-002") {
    Traceability record;
    record.categories.at(0).push_back({"/absolute/source.yaml", {}, {}, {}, {}, {}});
    const auto result = validate(record);
    assert(!result && result.error_if());
  } else if (id == "HC-TRC-003") {
    // The conformance runner supplies the verified, pinned checkout. No mock resolver.
    assert(specs_root);
    const auto root = std::filesystem::canonical(specs_root);
    Traceability record;
    record.categories.at(1).push_back(
        {"registry/math-contracts/TLC-FC-00-MASTER-005/contract.yaml", {}, {}, {}, {}, {}});
    const auto resolver = [&root](std::string_view relative) {
      std::error_code ec;
      const auto target = std::filesystem::canonical(root / std::string(relative), ec);
      if (ec || !std::filesystem::is_regular_file(target, ec) || ec)
        return false;
      const auto rel = target.lexically_relative(root);
      return !rel.empty() && !rel.is_absolute() && *rel.begin() != "..";
    };
    assert(record.resolves(resolver));
    record.categories.at(1).front().source_path += ".missing-fixture";
    assert(!record.resolves(resolver));
  } else if (id == "HC-UNR-001" || id == "HC-UNR-003") {
    const auto item = unresolved_fixture();
    auto envelope = empty_envelope();
    envelope.unresolved.push_back(item);
    const auto result = validate(envelope);
    assert(result && result.value_if()->unresolved.size() == 1);
    const auto& emitted = result.value_if()->unresolved.front();
    assert(emitted.status == UnresolvedStatus::preserved_unresolved);
    assert(emitted.source_reference == item.source_reference);
    assert(emitted.canonical() == item.canonical());
  } else if (id == "HC-UNR-002") {
    const auto result = unresolved_status("resolved_by_default");
    assert(!result && result.error_if());
  } else if (id == "HC-ENV-001") {
    const auto result = validate(empty_envelope());
    assert(result);
    const auto& env = *result.value_if();
    assert(env.feature_id.str() == "TLC-FC-00-MASTER-005" && env.representation == "declaration" &&
           env.references.empty() && env.unresolved.empty() && env.dependencies.empty() &&
           !env.package_status && !env.scientific_status && !env.execution_status);
    for (const auto& refs : env.provenance.categories)
      assert(refs.empty());
  } else if (id == "HC-ENV-002") {
    auto input = empty_envelope();
    const auto result = validate(input);
    assert(result);
    using Emitted = decltype(std::declval<core::Result<DescriptorEnvelope>&>().value_if());
    static_assert(std::is_same_v<Emitted, const DescriptorEnvelope*>);
    using EmittedRepresentation = decltype((std::declval<Emitted>()->representation));
    static_assert(!std::is_assignable_v<EmittedRepresentation, std::string>);
    using EmittedUnresolved = decltype((std::declval<Emitted>()->unresolved));
    static_assert(!std::is_assignable_v<EmittedUnresolved, std::vector<UnresolvedItem>>);
    const auto before = result.value_if()->canonical();
    input.representation = "caller mutation";
    assert(result.value_if()->canonical() == before);
  } else if (id == "HC-ENV-003") {
    auto envelope = empty_envelope();
    auto first = master_source();
    first.object_id = "TLC-SO-MASTER-008";
    auto second = first;
    second.object_id = "TLC-SO-MASTER-007";
    ReferenceCollection collection;
    collection.kind = CollectionKind::ordered_set;
    collection.members = {first, second};
    envelope.references.emplace("fixture", collection);
    const auto result = validate(envelope);
    assert(result);
    const auto& members = result.value_if()->references.at("fixture").members;
    assert(members.size() == 2);
    assert(std::get<ScientificReference>(members.at(0)) == first);
    assert(std::get<ScientificReference>(members.at(1)) == second);
    assert(first != second && first.canonical() != second.canonical());
  } else {
    throw std::invalid_argument("Unknown HC acceptance ID");
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc > 1) {
    if (argc > 3)
      return 2;
    run_acceptance(argv[1], argc == 3 ? argv[2] : nullptr);
    tllib::test::emit_acceptance(argv[1], argv[1]);
    return 0;
  }
  auto fid=core::FeatureId::parse("TLC-FC-00-MASTER-005");
  assert(fid && fid.value_if()->str()=="TLC-FC-00-MASTER-005");
  std::unordered_set<core::FeatureId> ids;ids.insert(*fid.value_if());
  ids.insert(*core::FeatureId::parse("TLC-FC-00-MASTER-005").value_if());assert(ids.size()==1);
  assert(!core::FeatureId::parse("tlc-fc-00-master-005"));
  assert(!core::FeatureId::parse("TLC-FC-00--MASTER-005"));
  assert(!core::FeatureId::parse("TLC-FC-00-MASTER-5"));
  assert(core::FeatureId::parse("TLC-FC-00-MASTER--005")); // matches source JSON schema
  assert(core::parse_package_status("pilot") && !core::parse_package_status("random"));
  assert(core::parse_scientific_status("external_provider_required") && !core::parse_scientific_status("unknown"));
  assert(core::parse_execution_status("conditionally_executable") && !core::parse_execution_status("running"));
  assert(core::DomainId::parse("low-data-architecture"));
  assert(!core::DomainId::parse("Low--Data"));
  assert(core::Version::parse("1.0.0") && !core::Version::parse("01.0.0"));
  assert(core::Fingerprint::parse(std::string(40,'a')));
  assert(!core::Fingerprint::parse("ab1"));
  assert(shared::supported_version("1.0.0") && !shared::supported_version("2.0.0"));
  shared::ScientificReference ref{"maths/00-master/master.md",std::string("TLC-SO-MASTER-008"),std::string("3. Structure interne"),{}, {},shared::LineRange{41,47}};
  assert(shared::validate(ref));
  assert(!shared::validate(shared::ScientificReference{"../outside.md",{}, {}, {}, {}, {}}));
  assert(!shared::validate(shared::ScientificReference{"/absolute/source.yaml",{}, {}, {}, {}, {}}));
  assert(!shared::validate(shared::ScientificReference{"safe//bad",{}, {}, {}, {}, {}}));
  assert(!shared::validate(shared::ScientificReference{"safe/",{}, {}, {}, {}, {}}));
  assert(!shared::validate(shared::ScientificReference{"safe/./bad",{}, {}, {}, {}, {}}));
  assert(!shared::validate(shared::ScientificReference{"safe/file",{}, {}, {}, {},shared::LineRange{7,5}}));
  for(auto id:shared::contract_ids) assert(id.starts_with("TLC-HC-"));
  assert(shared::collection_kind("ordered_set") && !shared::collection_kind("vector"));
  shared::ReferenceCollection col; col.kind=shared::CollectionKind::ordered_set;col.ordering="preserved";col.duplicates="forbidden";col.members={ref};col.maximum=2;
  assert(shared::validate(col));
  col.members.push_back(ref);assert(!shared::validate(col));col.members.pop_back();
  // HC-RCOL-003: source order and duplicate-free identity references.
  shared::ReferenceCollection relation_refs;relation_refs.kind=shared::CollectionKind::ordered_set;
  relation_refs.ordering="preserved";relation_refs.duplicates="forbidden";
  relation_refs.members={std::string("TLC-SR-MASTER-007"),std::string("TLC-SR-MASTER-008")};
  assert(shared::validate(relation_refs));
  const auto serialized_refs=relation_refs.canonical();
  std::swap(relation_refs.members[0],relation_refs.members[1]);
  assert(shared::validate(relation_refs));assert(serialized_refs!=relation_refs.canonical());
  relation_refs.members.push_back(std::string("TLC-SR-MASTER-008"));
  assert(!shared::validate(relation_refs));
  shared::ReferenceCollection map_collection;map_collection.kind=shared::CollectionKind::ordered_map;
  map_collection.members={ref};map_collection.keys={"first"};map_collection.key_contract="opaque_key";
  assert(shared::validate(map_collection));
  map_collection.keys.push_back("extra");assert(!shared::validate(map_collection));
  shared::UnresolvedItem item{"UNR-001","scientific_unresolved",ref,"operation",shared::UnresolvedStatus::preserved_unresolved};
  assert(shared::validate(item));
  assert(!shared::unresolved_status("resolved_by_default"));
  shared::OpaqueValue opaque{"TLC-SO-MASTER-008",std::string("{\"unknown_field\":\"preserve\"}\0",29),ref,{}};
  assert(shared::validate(opaque));
  assert(!shared::validate(shared::OpaqueValue{"","{}",ref,{}}));
  const auto bytes=opaque.canonical();
  auto decoded=shared::wire::decode(bytes,"TLC-HC-OPAQUE-VALUE");
  assert(decoded && decoded.value_if()->size()==7 && (*decoded.value_if())[4]==opaque.payload);
  assert(!shared::wire::decode(bytes,"TLC-HC-FEATURE-ID"));
  assert(!shared::wire::decode("3:TLHC29:TLC-HC-OPAQUE-VALUE5:1.0.0","TLC-HC-OPAQUE-VALUE"));
  shared::wire::Writer bad("TLC-HC-FEATURE-ID");bad.add("TLC-FC-00-MASTER-005");
  auto pos=bad.data.find("1.0.0");bad.data.replace(pos,5,"2.0.0");
  auto unsupported=shared::wire::decode(bad.data,"TLC-HC-FEATURE-ID");
  assert(!unsupported && unsupported.error_if()->code==core::ErrorCode::unsupported_version);
  shared::StructuredError err{"MASTER_REFERENCE_SET_MISMATCH","invalid_input","reference set mismatch",fid.value_if()?std::optional<core::FeatureId>(*fid.value_if()):std::nullopt,
    shared::Recoverability::recoverable,shared::PublicResult::no_partial_result,shared::FailureAtomicity::no_observable_partial_result,{{"count","1"}}};
  assert(shared::validate(err));assert(err.canonical()==err.canonical());
  const auto normalized=shared::to_core_error(err);
  assert(normalized.stable_code=="MASTER_REFERENCE_SET_MISMATCH" && normalized.feature_id==fid.value_if()->str());
  assert(normalized.context.at("count")=="1");
  shared::Traceability tr;assert(shared::validate(tr));
  tr.categories[0].push_back(ref);assert(shared::validate(tr));
  assert(tr.resolves([](std::string_view p){return p=="maths/00-master/master.md";}));
  assert(!tr.resolves([](std::string_view){return false;}));
  tr.categories[0].push_back(ref);assert(!shared::validate(tr));tr.categories[0].pop_back();
  shared::DescriptorEnvelope envelope{*fid.value_if(),"declaration",{{"objects",col}},{item},{},tr};
  assert(shared::validate(envelope));
  assert(!envelope.scientific_status && !envelope.execution_status); // empty status is valid (HC-ENV-001)
  envelope.package_status=core::PackageStatus::pilot;
  envelope.scientific_status=core::ScientificStatus::partially_defined;
  envelope.execution_status=core::ExecutionStatus::structural_only;
  auto result=shared::validate(envelope);assert(result && result.value_if()->canonical()==envelope.canonical());
  static_assert(std::is_same_v<decltype(std::declval<core::Result<shared::DescriptorEnvelope>&>().value_if()),const shared::DescriptorEnvelope*>);
  envelope.unresolved.push_back(item);assert(!shared::validate(envelope));
  assert(shared::wire::decode(ref.canonical(),"TLC-HC-SCIENTIFIC-REFERENCE"));
  assert(shared::wire::decode(col.canonical(),"TLC-HC-REFERENCE-COLLECTION"));
  assert(shared::wire::decode(item.canonical(),"TLC-HC-UNRESOLVED-ITEM"));
  assert(shared::wire::decode(err.canonical(),"TLC-HC-STRUCTURED-ERROR"));
  assert(shared::wire::decode(tr.canonical(),"TLC-HC-TRACEABILITY"));
  assert(shared::wire::decode(result.value_if()->canonical(),"TLC-HC-DESCRIPTOR-ENVELOPE"));
  const auto canonical_result=result.value_if()->canonical();
  auto rerendered=shared::wire::roundtrip(canonical_result,"TLC-HC-DESCRIPTOR-ENVELOPE");
  assert(rerendered && *rerendered.value_if()==canonical_result);
  const auto opaque_copy=shared::wire::roundtrip(opaque.canonical(),"TLC-HC-OPAQUE-VALUE");
  assert(opaque_copy && *opaque_copy.value_if()==opaque.canonical());
}
