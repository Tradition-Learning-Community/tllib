#include <cassert>
#include <cmath>
#include <compare>
#include <cstdint>
#include <limits>
#include <string_view>
#include <tllib/domains/examination.hpp>

using tllib::core::ExecutionStatus;
using namespace tllib::examination;

int main(int argc, char** argv) {
  if (argc != 2)
    return 1;
  const std::string_view test = argv[1];
  if (test == "mode_inspect") {
    for (const auto status : {ExecutionStatus::structural_only, ExecutionStatus::unsupported,
                              ExecutionStatus::executable, ExecutionStatus::conditionally_executable}) {
      const auto result = check_mode(status, Mode::inspect);
      assert(result && *result.value_if() == Mode::inspect);
    }
  } else if (test == "mode_forbidden") {
    for (const auto status : {ExecutionStatus::structural_only, ExecutionStatus::unsupported}) {
      const auto result = check_mode(status, Mode::evaluate);
      assert(!result && !result.value_if());
      assert(result.error_if()->stable_code == "EXAMINATION_EXECUTION_FORBIDDEN");
    }
  } else if (test == "mode_requested") {
    for (const auto status : {ExecutionStatus::executable, ExecutionStatus::conditionally_executable}) {
      const auto result = check_mode(status, Mode::evaluate);
      assert(result && *result.value_if() == Mode::evaluate);
    }
  } else if (test == "mode_invalid") {
    assert(!check_mode(static_cast<ExecutionStatus>(99), Mode::inspect));
    assert(!check_mode(ExecutionStatus::executable, static_cast<Mode>(99)));
  } else if (test == "strict_order") {
    const double value = 2.0;
    const double below = std::nextafter(value, 0.0);
    const double above = std::nextafter(value, 3.0);
    assert(compare_strict(below, value) == std::partial_ordering::less);
    assert(compare_strict(value, value) == std::partial_ordering::equivalent);
    assert(compare_strict(above, value) == std::partial_ordering::greater);
    assert(!*strictly_greater(below, value).value_if());
    assert(!*strictly_greater(value, value).value_if());
    assert(*strictly_greater(above, value).value_if());
  } else if (test == "unordered") {
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    assert(compare_strict(nan, 1.0) == std::partial_ordering::unordered);
    assert(compare_strict(1.0, nan) == std::partial_ordering::unordered);
    const auto result = strictly_greater(nan, 1.0);
    assert(!result && !result.value_if());
    assert(result.error_if()->stable_code == "EXAMINATION_UNORDERED_VALUES");
  } else if (test == "integral_exact") {
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    assert(compare_strict(maximum - 1, maximum) == std::partial_ordering::less);
    assert(compare_strict(maximum, maximum) == std::partial_ordering::equivalent);
    assert(compare_strict(maximum, maximum - 1) == std::partial_ordering::greater);
  } else {
    return 1;
  }
  return 0;
}
