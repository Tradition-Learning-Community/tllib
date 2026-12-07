#include "acceptance_evidence.hpp"
#include <cassert>
#include <stdexcept>
#include <string_view>
#include <tllib/domains/contextual_examination.hpp>

using namespace tllib::examination;
using tllib::core::ExecutionStatus;
using tllib::shared::OpaqueValue;
using tllib::shared::ScientificReference;

ScientificReference ref(const char* identity) {
  return {"fixtures/pc29", std::string(identity), {}, {}, {}, {}};
}

Request request() {
  const auto id = tllib::core::FeatureId::parse("TLC-FC-21-FAIRNESS-017");
  const auto snapshot = tllib::core::Fingerprint::parse("8d45656a9384c437bc972e0414735e2b689617c2");
  assert(id && snapshot);
  return {{*id.value_if(),
           *snapshot.value_if(),
           {1, 0, 0},
           ref("subject"),
           ref("property"),
           ref("rule"),
           ref("domain"),
           "occurrence",
           "revision"},
          ExecutionStatus::executable,
          Mode::evaluate,
          {"property", "opaque", ref("property"), {}}};
}

int main(int argc, char** argv) {
  if (argc != 2)
    return 1;
  const std::string_view test = argv[1];
  auto req = request();
  int calls = 0;
  auto evaluator = [&]() -> tllib::core::Result<bool> {
    ++calls;
    return false;
  };
  if (test == "inspection") {
    req.mode = Mode::inspect;
    const auto result = examine_local_predicate(req, req.scope, ref("method"), evaluator);
    assert(result && result.value_if()->conclusion == Conclusion::not_examined);
    assert(!result.value_if()->evidence && calls == 0);
  } else if (test == "forbidden") {
    req.scope.feature = *tllib::core::FeatureId::parse("TLC-FC-06-THEOREMS-004").value_if();
    req.execution_status = ExecutionStatus::structural_only;
    const auto result = examine_local_predicate(req, req.scope, ref("method"), evaluator);
    assert(!result && result.error_if()->stable_code == "EXAMINATION_EXECUTION_FORBIDDEN");
    assert(calls == 0);
    req.execution_status = ExecutionStatus::executable;
    const auto spoofed = examine_local_predicate(req, req.scope, ref("method"), evaluator);
    assert(!spoofed && spoofed.error_if()->stable_code == "EXAMINATION_INCOMPATIBLE_SCOPE");
    assert(calls == 0);
    tllib::test::emit_acceptance("AF11-T23", "PC29-context-forbidden");
  } else if (test == "false_and_true") {
    const auto result = examine_local_predicate(req, req.scope, ref("method"), evaluator);
    assert(result && result.value_if()->conclusion == Conclusion::refuted);
    assert(result.value_if()->evidence->reported_predicate == false && calls == 1);
    const auto positive = examine_local_predicate(req, req.scope, ref("method"),
                                                  [] { return tllib::core::Result<bool>(true); });
    assert(positive && positive.value_if()->conclusion == Conclusion::satisfied);
    assert(positive.value_if()->scope == req.scope);
  } else if (test == "unavailable_and_error") {
    const auto absent = examine_local_predicate(req, req.scope, ref("method"), {});
    assert(!absent && absent.error_if()->stable_code == "EXAMINATION_MEANS_UNAVAILABLE");
    const auto failed = examine_local_predicate(req, req.scope, ref("method"), [] {
      return tllib::core::Result<bool>(tllib::core::invalid("fixture error"));
    });
    assert(!failed && failed.error_if()->message == "fixture error");
    const auto thrown =
        examine_local_predicate(req, req.scope, ref("method"), []() -> tllib::core::Result<bool> {
          throw std::runtime_error("fixture");
        });
    assert(!thrown && thrown.error_if()->stable_code == "EXAMINATION_EVALUATOR_FAILED");
    req.scope.feature = *tllib::core::FeatureId::parse("TLC-FC-00-MASTER-003").value_if();
    req.execution_status = ExecutionStatus::conditionally_executable;
    const auto conditional = examine_local_predicate(req, req.scope, ref("method"), evaluator);
    assert(!conditional && conditional.error_if()->stable_code == "EXAMINATION_MEANS_UNAVAILABLE");
    assert(calls == 0);
  } else if (test == "scope") {
    auto other = req.scope;
    other.revision = "other";
    const auto mismatch = examine_local_predicate(req, other, ref("method"), evaluator);
    assert(!mismatch && mismatch.error_if()->stable_code == "EXAMINATION_INCOMPATIBLE_SCOPE");
    assert(calls == 0);
    other = req.scope;
    other.contract_version = {2, 0, 0};
    assert(!examine_local_predicate(req, other, ref("method"), evaluator));
    other = req.scope;
    other.property = ref("different");
    assert(!examine_local_predicate(req, other, ref("method"), evaluator));
    assert(calls == 0);
  } else if (test == "evidence_kinds") {
    for (const auto kind : {EvidenceKind::witness_found, EvidenceKind::sampled_test,
                            EvidenceKind::finite_exhaustive, EvidenceKind::supplied_proof,
                            EvidenceKind::opaque_result, EvidenceKind::incomplete_search}) {
      const Evidence supplied{req.scope,
                              kind,
                              ref("method"),
                              OpaqueValue{"fixture", std::string("a\0b", 3), ref("evidence"), {}},
                              {},
                              {ref("observation")},
                              {}};
      const auto result = capture_supplied(req, supplied);
      assert(result && result.value_if()->conclusion == Conclusion::not_established);
      assert(result.value_if()->evidence->kind == kind);
      assert(result.value_if()->evidence->content->canonical() == supplied.content->canonical());
    }
    Evidence incomplete{req.scope, EvidenceKind::incomplete_search, ref("method"), {}, false, {},
                        {}};
    assert(!capture_supplied(req, incomplete));
    incomplete.reported_predicate.reset();
    const auto result = capture_supplied(req, incomplete);
    assert(result && result.value_if()->conclusion == Conclusion::not_established);
    incomplete.scope.domain = ref("different-domain");
    assert(!capture_supplied(req, incomplete));
    tllib::test::emit_acceptance("AF15-T08", "PC29-context-evidence_kinds");
    tllib::test::emit_acceptance("AF15-T09", "PC29-context-evidence_kinds");
  } else if (test == "value_provenance") {
    ScientificValue value{{ref("quantity"), "occurrence-1", ref("context"), "unit"},
                          ValuePurpose::scientific_calibration,
                          OpaqueValue{"value", "equal-looking", ref("source"), {}},
                          ref("method"),
                          {ref("observation")},
                          {OpaqueValue{"limit", "unknown", ref("limit"), {}}}};
    auto expected = value.identity;
    const auto result = check_value(value, expected, ValuePurpose::scientific_calibration);
    assert(result && result.value_if()->purpose == ValuePurpose::scientific_calibration);
    assert(result.value_if()->value->canonical() == value.value->canonical());
    assert(result.value_if()->limits[0].canonical() == value.limits[0].canonical());
    expected.occurrence = "occurrence-2";
    assert(!check_value(value, expected, ValuePurpose::scientific_calibration));
    expected = value.identity;
    expected.quantity = ref("different-quantity");
    assert(!check_value(value, expected, ValuePurpose::scientific_calibration));
    expected = value.identity;
    expected.unit = "different-unit";
    assert(!check_value(value, expected, ValuePurpose::scientific_calibration));
    assert(!check_value(value, value.identity, ValuePurpose::ml_parameter_learning));
    value.value.reset();
    const auto absent = check_value(value, value.identity, ValuePurpose::scientific_calibration);
    assert(absent && !absent.value_if()->value);
  } else {
    return 1;
  }
  return 0;
}
