#include "acceptance_evidence.hpp"
#include <array>
#include <cassert>
#include <limits>
#include <type_traits>
#include <tllib/domains/values/coherence_matrix.hpp>

using tllib::domains::values::validate_systemic_coherence_matrix_structure;
namespace shared = tllib::shared;
using Row = std::span<const double>;

template <class T> void rejected(const tllib::core::Result<T>& result, std::string_view code) {
  assert(!result && !result.value_if() && result.error_if()->stable_code == code);
}

int main() {
  const std::array a{0., -1.}, b{1., .5}, c{-1., 1.}, d{1., -1.};
  const std::array<Row, 2> matrix{a, b}, boundaries{c, d};
  const auto validated = validate_systemic_coherence_matrix_structure(2, matrix);
  assert(validated && validated.value_if()->accepted);
  const auto closed = validate_systemic_coherence_matrix_structure(2, boundaries);
  assert(closed && closed.value_if()->accepted);
  rejected(validate_systemic_coherence_matrix_structure(3, matrix),
           "VALUES_DECLARED_ORDER_MISMATCH");
  const std::array<Row, 2> ragged{a, Row(b).first(1)};
  rejected(validate_systemic_coherence_matrix_structure(2, ragged), "VALUES_NON_SQUARE_MATRIX");
  const std::array outside{1.01};
  const std::array negative{-1.01};
  const std::array nonfinite{std::numeric_limits<double>::quiet_NaN()};
  for (const auto& row : {outside, negative, nonfinite}) {
    const std::array<Row, 1> rows{row};
    rejected(validate_systemic_coherence_matrix_structure(1, rows),
             "VALUES_ENTRY_OUTSIDE_CLOSED_INTERVAL");
  }
  rejected(validate_systemic_coherence_matrix_structure(0, {}), "VALUES_DECLARED_ORDER_MISMATCH");
  assert((a == std::array{0., -1.} && b == std::array{1., .5}));
  const auto& value = *validated.value_if();
  const auto& descriptor = value.descriptor;
  assert(!descriptor.validate());
  assert(descriptor.feature_id.str() == "TLC-FC-09-VALUES-018");
  assert(descriptor.representation == "CoherenceMatrixValidationResult");
  assert(descriptor.scientific_status == tllib::core::ScientificStatus::external_provider_required);
  assert(descriptor.execution_status == tllib::core::ExecutionStatus::conditionally_executable);
  assert(value.assumption_id == "TLC-EA-TLC-FC-09-VALUES-018-001");
  const std::array<std::string_view, 4> unresolved{
      "UNRES-M", "UNRES-ENDPOINTS", "UNRES-CATEGORIES", "UNRES-OUTPUT"};
  assert(descriptor.unresolved.size() == unresolved.size());
  for (std::size_t i = 0; i < unresolved.size(); ++i) {
    assert(descriptor.unresolved[i].unresolved_id == unresolved[i]);
    assert(descriptor.unresolved[i].status == shared::UnresolvedStatus::preserved_unresolved);
  }
  const auto& sources = descriptor.references.at("source_references").members;
  assert(sources.size() == 2);
  assert(std::get<shared::ScientificReference>(sources[0]).object_id == "TLC-SO-VALUES-047");
  assert(std::get<shared::ScientificReference>(sources[1]).object_id == "TLC-SR-VALUES-046");
  const auto& active = descriptor.references.at("active_ir").members;
  const auto& historical = descriptor.references.at("historical_comparison_only").members;
  assert(active.size() == 2 && historical.size() == 2);
  assert(std::get<shared::ScientificReference>(active[0]).source_path ==
         "registry/ir/TLC-FC-09-VALUES-018/ir.yaml");
  assert(std::get<shared::ScientificReference>(active[1]).source_path ==
         "ir/TLC-FC-09-VALUES-018/active-ir.yaml");
  assert(std::get<shared::ScientificReference>(historical[0]).source_path ==
         "ir/TLC-FC-09-VALUES-018/ir-functional.candidate.json");
  assert(std::get<shared::ScientificReference>(historical[1]).source_path ==
         "ir/TLC-FC-09-VALUES-018/ir-semantic.candidate.json");
  assert(descriptor.references.size() == 3);
  const auto repeated = validate_systemic_coherence_matrix_structure(2, matrix);
  assert(repeated && repeated.value_if()->canonical() == value.canonical());
  static_assert(!std::is_invocable_v<decltype(validate_systemic_coherence_matrix_structure),
                                     std::size_t, std::span<const Row>, bool>);
  for (const auto id : {"VALUES-018-NOMINAL", "VALUES-018-BOUNDARIES",
                        "VALUES-018-ORDER-MISMATCH", "VALUES-018-NON-SQUARE",
                        "VALUES-018-OUTSIDE", "VALUES-018-PRESERVATION",
                        "VALUES-018-UNRESOLVED", "VALUES-018-DETERMINISM",
                        "VALUES-018-NO-CATEGORY"})
    tllib::test::emit_acceptance(id, "m01_values_matrix");
#ifdef TLLIB_M01_VALUES_ACTIVE_IR_VERIFIED
  tllib::test::emit_acceptance("VALUES-018-ACTIVE-AUTHORITY", "m01_values_matrix");
#endif
}
