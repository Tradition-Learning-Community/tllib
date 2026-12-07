#include <cassert>
#ifdef TLLIB_EVIDENCE_COMMIT
#include "../acceptance_evidence.hpp"
#endif
#include <cmath>
#include <string_view>
#include <tllib/core/numeric_representation.hpp>
#include <tllib/core/operation_contract.hpp>
#include <tllib/domains/cohort/metrics.hpp>
#include <tllib/domains/cohort/trait_profile.hpp>
#include <tllib/shared/expression.hpp>
using namespace tllib::core;
using namespace tllib::shared;
namespace {
ScientificReference source(std::string path, std::optional<std::string> object = {}) {
  return {
      std::move(path), std::move(object), {}, {}, "8d45656a9384c437bc972e0414735e2b689617c2", {}};
}
FeatureId feature(std::string_view id) {
  auto r = FeatureId::parse(id);
  assert(r);
  return std::move(r).take_value();
}
SpaceSignature space() {
  return {"S", "basis1", "D", "unit1", "convention1"};
}
void numeric() {
  std::array<double, 4> data{1, 2, 3, 4};
  const std::array<std::size_t, 2> shape{2, 2};
  const std::array<std::ptrdiff_t, 2> strides{16, 8};
  auto buffer = std::as_bytes(std::span(data));
  auto array = ArrayView::create(buffer, 0, DType::float64, shape, strides);
  assert(array);
  auto d = describe_array(*array.value_if(), space());
  assert(d);
  assert(d.value_if()->signature.shape == std::vector<std::size_t>({2, 2}));
  assert(d.value_if()->strides == std::vector<std::ptrdiff_t>({16, 8}));
  assert(require_array(*array.value_if(), space(), d.value_if()->signature, Layout::row_major));
  assert(!require_array(*array.value_if(), space(), d.value_if()->signature, Layout::column_major));
  assert(!require_array(*array.value_if(), space(), d.value_if()->signature, {}, true));
  auto foreign = space();
  foreign.basis = "basis2";
  assert(!require_array(*array.value_if(), foreign, d.value_if()->signature));
}
void operation() {
  const RepresentationSignature scalar{space(), {}, "float64"};
  const OperationContract expected{"example",
                                   {{"input", scalar}},
                                   {{"parameter", scalar}},
                                   {{"output", scalar}},
                                   OperationEffect::pure};
  auto actual = expected;
  int calls = 0;
  auto call = [&](double a, double b) -> Result<double> {
    ++calls;
    return a + b;
  };
  auto value = invoke_local_pure<double>(expected, actual, {}, call, 1.0, 2.0);
  assert(value && *value.value_if() == 3.0 && calls == 1);
  actual.inputs[0].representation.space.basis = "wrong";
  assert(!invoke_local_pure<double>(expected, actual, {}, call, 1.0, 2.0) && calls == 1);
  actual = expected;
  actual.parameters[0].role = "different";
  assert(!invoke_local_pure<double>(expected, actual, {}, call, 1.0, 2.0) && calls == 1);
  actual = expected;
  actual.outputs[0].representation.shape = {2};
  assert(!invoke_local_pure<double>(expected, actual, {}, call, 1.0, 2.0) && calls == 1);
  actual = expected;
  actual.effect = OperationEffect::writes;
  assert(!invoke_local_pure<double>(actual, actual, {}, call, 1.0, 2.0) && calls == 1);
  tllib::runtime::CancellationSource cancel;
  cancel.request_stop();
  tllib::runtime::ExecutionContext context;
  context.cancellation = cancel.token();
  assert(!invoke_local_pure<double>(expected, expected, context, call, 1.0, 2.0) && calls == 1);
}
void expression() {
  auto id = feature("TLC-FC-05-DYNAMICS-003");
  auto src = source("maths/05-dynamics/dynamics.md");
  const OpaqueValue opaque{"source", std::string("-C\0lambda", 9), src, "binary"};
  ExpressionEvidence e{
      id,
      "e1",
      "unevaluated",
      opaque,
      {},
      {},
      {{id, "e1", "1", "C", "operand", "domain1", src},
       {id, "e1", "2", "C", "parameter", "domain2", src},
       {id, "e1", "3", "lambda", "parameter", {}, src},
       {id, "e1", "4", "R", "operand", {}, src}},
      {{"first", opaque}, {"second", opaque}},
      {},
      {{"unknown", "unresolved", src, "evaluation", UnresolvedStatus::preserved_unresolved}}};
  e.provenance.categories[0].push_back(src);
  auto valid = ExpressionDescriptor::create(e);
  assert(valid);
  const auto bytes = valid.value_if()->canonical();
  auto copy = ExpressionDescriptor::from_wire(bytes);
  assert(copy);
  assert(copy.value_if()->canonical() == bytes &&
         copy.value_if()->evidence().expression.payload == opaque.payload);
  const auto& occ = copy.value_if()->evidence().occurrences;
  assert(occ[0].spelling == occ[1].spelling && occ[0].occurrence_id != occ[1].occurrence_id &&
         occ[0].domain != occ[1].domain);
  auto other = e;
  other.identity = "e2";
  other.feature = feature("TLC-FC-05-DYNAMICS-007");
  for (auto& o : other.occurrences) {
    o.expression_id = other.identity;
    o.feature = other.feature;
  }
  auto second = ExpressionDescriptor::create(other);
  assert(second);
  assert(second.value_if()->evidence().occurrences[0].canonical() != occ[0].canonical());
  e.occurrences[1].occurrence_id = "1";
  assert(!ExpressionDescriptor::create(e));
  assert(!ExpressionDescriptor::from_wire(bytes.substr(0, bytes.size() - 1)));
}
using namespace tllib::domains::cohort;
TraitProfileEvidence profile() {
  auto src = source(std::string(trait_trace_paths[0]));
  TraitProfileEvidence e{std::string(trait_profile_id),
                         {},
                         {"coordinate-domain", "[0,1] or continuous interval", src, {}},
                         {},
                         {},
                         false};
  for (std::size_t i = 0; i < trait_order.size(); ++i)
    e.coordinates.push_back({std::string(trait_order[i]), std::to_string(i), src, {}});
  for (std::size_t i = 0; i < trait_trace_paths.size(); ++i)
    e.provenance.categories[i].push_back(source(std::string(trait_trace_paths[i])));
  for (auto id : trait_reservations)
    e.reservations.push_back({std::string(id), "source-reservation", src, "scientific-resolution",
                              UnresolvedStatus::preserved_unresolved});
  return e;
}
void cohort_nominal() {
  auto e = profile();
  auto valid = TraitProfile::create(e);
  assert(valid);
  auto v = valid.value_if();
  assert(v->coordinates().size() == 12);
  for (std::size_t i = 0; i < 12; ++i)
    assert(v->coordinates()[i].payload == e.coordinates[i].payload);
  assert(v->evidence().coordinate_domain_descriptor.canonical() ==
         e.coordinate_domain_descriptor.canonical());
  assert(v->evidence().reservations.size() == 2);
  for (std::size_t i = 0; i < e.reservations.size(); ++i)
    assert(v->evidence().reservations[i].canonical() == e.reservations[i].canonical());
  assert(v->evidence().provenance.canonical() == e.provenance.canonical());
  assert(v->source_space_declaration() == "T_cog tensor T_aff tensor T_beh tensor T_mot ~ R^12");
  auto descriptor = v->descriptor();
  assert(descriptor && descriptor.value_if()->execution_status == ExecutionStatus::structural_only);
  auto b = v->canonical();
  auto copy = TraitProfile::from_wire(b);
  assert(copy && copy.value_if()->canonical() == b);
  assert(!TraitProfile::from_wire(b.substr(0, b.size() - 1)));
}
void cohort_count() {
  for (std::size_t n : {std::size_t{0}, std::size_t{11}, std::size_t{13}, std::size_t{81}}) {
    auto e = profile();
    e.coordinates.resize(n);
    auto r = TraitProfile::create(std::move(e));
    assert(!r && !r.value_if() && r.error_if()->stable_code == "InvalidTraitCoordinateCount");
  }
  auto e = profile();
  e.feature_id = "TLC-FC-16-COHORT-002";
  auto r = TraitProfile::create(e);
  assert(!r && r.error_if()->stable_code == "FeatureIdentityMismatch");
}
void cohort_preserve() {
  auto e = profile();
  e.canonicalization_requested = true;
  auto r = TraitProfile::create(e);
  assert(!r && r.error_if()->stable_code == "CoordinateDomainCanonicalizationProhibited");
  e = profile();
  e.reservations.pop_back();
  assert(!TraitProfile::create(e));
  e = profile();
  e.provenance.categories[0].clear();
  assert(!TraitProfile::create(e));
  e = profile();
  e.coordinates[2].payload = std::string("opaque\0input", 12);
  auto v = TraitProfile::create(e);
  assert(v);
  auto b = v.value_if()->canonical();
  auto r2 = TraitProfile::from_wire(b);
  assert(r2 && r2.value_if()->coordinates()[2].payload == e.coordinates[2].payload);
}
// A numeric representation is supplied separately from the opaque COHORT-001 record.
#ifndef TLLIB_M01_STRUCTURES_STANDALONE
void cohort_compatible() {
  std::array<double, 12> a{}, b{}, zero{};
  a[0] = 3.0;
  a[1] = 4.0;
  b[0] = 4.0;
  b[1] = 3.0;
  const RepresentationSignature sig{space(), {12}, "float64"};
  const auto result = cohort_metrics(a, sig, b, sig);
  assert(result && std::abs(result.value_if()->euclidean_distance - std::sqrt(2.0)) < 1e-15);
  assert(std::abs(result.value_if()->cosine_similarity - 24.0 / 25.0) < 1e-15);
  const auto identical = cohort_metrics(a, sig, a, sig);
  assert(identical && identical.value_if()->euclidean_distance == 0.0 &&
         std::abs(identical.value_if()->cosine_similarity - 1.0) < 1e-15);
  const auto reversed = cohort_metrics(b, sig, a, sig);
  assert(reversed &&
         reversed.value_if()->euclidean_distance == result.value_if()->euclidean_distance);
  auto incompatible = sig;
  incompatible.space.basis = "other";
  auto refused = cohort_metrics(a, sig, zero, incompatible);
  assert(!refused && !refused.value_if() && refused.error_if()->code == ErrorCode::invalid_domain);
  auto undefined = cohort_metrics(a, sig, zero, sig);
  assert(!undefined && !undefined.value_if() &&
         undefined.error_if()->stable_code == "ZeroCosineNorm");
  incompatible = sig;
  incompatible.scalar_type = "int32";
  assert(!cohort_metrics(a, sig, b, incompatible));
}
#endif
} // namespace
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string_view c = argv[1];
  if (c == "numeric")
    numeric();
  else if (c == "operation")
    operation();
  else if (c == "expression")
    expression();
  else if (c == "cohort_nominal") {
    cohort_nominal();
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("TLC-FC-16-COHORT-001-AT-001", "m01_cohort_nominal");
#endif
  } else if (c == "cohort_count") {
    cohort_count();
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("TLC-FC-16-COHORT-001-AT-002", "m01_cohort_count");
#endif
  } else if (c == "cohort_preserve") {
    cohort_preserve();
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("TLC-FC-16-COHORT-001-AT-003", "m01_cohort_preserve");
#endif
#ifndef TLLIB_M01_STRUCTURES_STANDALONE
  } else if (c == "cohort_cardinality") {
    cohort_nominal();
    cohort_count();
    cohort_preserve();
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("AF12-T01", "m01_cohort_cardinality");
#endif
  } else if (c == "cohort_compatible") {
    cohort_compatible();
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("TLC-FC-16-COHORT-002-AT-001", "m01_cohort_compatible");
    tllib::test::emit_acceptance("TLC-FC-16-COHORT-002-AT-002", "m01_cohort_compatible");
    tllib::test::emit_acceptance("TLC-FC-16-COHORT-002-AT-003", "m01_cohort_compatible");
    tllib::test::emit_acceptance("AF12-T02", "m01_cohort_compatible");
    tllib::test::emit_acceptance("AF12-T03", "m01_cohort_compatible");
    tllib::test::emit_acceptance("AF12-T04", "m01_cohort_compatible");
#endif
#endif
  } else
    return 1;
}
