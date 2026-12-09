#include "acceptance_evidence.hpp"
#include <cassert>
#include <cmath>
#include <limits>
#include <string_view>
#include <tllib/domains/fairness/contextual_threshold.hpp>
#include <tllib/domains/generational_propagation/reproduction.hpp>
#include <tllib/domains/robustness/health_threshold.hpp>
#include <tllib/generated/feature_metadata.hpp>
#include <type_traits>

using tllib::domains::fairness::assess_fairness_017;
using tllib::domains::robustness::evaluate_robustness_034;
using namespace tllib::domains::generational_propagation;

template <class T> const T& value(const tllib::core::Result<T>& result) {
  assert(result && result.value_if());
  return *result.value_if();
}

int main(int argc, char** argv) {
  if (argc != 2)
    return 1;
  const std::string_view test = argv[1];
  if (test == "FAIR-017-A01") {
    assert(value(assess_fairness_017(0.61)));
    tllib::test::emit_acceptance("FAIR-017-A01", "DEV4-FAIR-017-A01");
  } else if (test == "FAIR-017-A02") {
    assert(!value(assess_fairness_017(0.6)));
    assert(!value(assess_fairness_017(std::nextafter(0.6, 0.0))));
    assert(value(assess_fairness_017(std::nextafter(0.6, 1.0))));
    tllib::test::emit_acceptance("FAIR-017-A02", "DEV4-FAIR-017-A02");
    tllib::test::emit_acceptance("AF15-T41", "DEV4-FAIR-017-A02");
  } else if (test == "ROB034-A01") {
    assert(value(evaluate_robustness_034(0.7500001)));
    tllib::test::emit_acceptance("ROB034-A01", "DEV4-ROB034-A01");
  } else if (test == "ROB034-A02") {
    assert(!value(evaluate_robustness_034(0.75)));
    assert(!value(evaluate_robustness_034(std::nextafter(0.75, 0.0))));
    assert(value(evaluate_robustness_034(std::nextafter(0.75, 1.0))));
    tllib::test::emit_acceptance("ROB034-A02", "DEV4-ROB034-A02");
  } else if (test == "ROB034-A03-interface") {
    static_assert(!std::is_invocable_v<decltype(evaluate_robustness_034), double, double>);
    static_assert(!std::is_invocable_v<decltype(assess_fairness_017), double, double>);
    assert(!value(evaluate_robustness_034(0.7)));
    assert(value(assess_fairness_017(0.7)));
    tllib::test::emit_acceptance("ROB034-A03", "DEV4-ROB034-A03-interface");
  } else if (test == "unordered") {
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto fairness = assess_fairness_017(nan);
    const auto robustness = evaluate_robustness_034(nan);
    assert(!fairness && fairness.error_if()->feature_id == "TLC-FC-21-FAIRNESS-017");
    assert(!robustness && robustness.error_if()->feature_id == "TLC-FC-20-ROBUSTNESS-034");
    assert(fairness.error_if()->provenance == tllib::generated::specs_commit);
    assert(robustness.error_if()->provenance == tllib::generated::specs_commit);
    assert(!reproduction_regime(nan));
  } else if (test == "GP022-A01") {
    const auto failed = reproduction_rate(4, 0);
    assert(!failed && !failed.value_if());
    assert(failed.error_if()->stable_code == "ZeroTransmitterPopulation");
    assert(value(reproduction_rate(0, 4)) == 0.0);
    assert(value(reproduction_rate(3, 4)) == 0.75);
    constexpr std::uint64_t precise = 1ULL << 53;
    assert(!reproduction_rate(precise + 1, precise));
    assert(value(reproduction_rate(precise * 2, precise)) == 2.0);
    const auto unrepresentable = reproduction_rate(precise, precise + 1);
    assert(!unrepresentable && !unrepresentable.value_if());
    assert(unrepresentable.error_if()->code == tllib::core::ErrorCode::out_of_range);
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    assert(!reproduction_rate(maximum, 1));
    assert(!reproduction_rate(1, maximum));
    const auto large = std::uint64_t{1} << 63;
    assert(value(reproduction_rate(large, large)) == 1.0);
    assert(value(reproduction_rate(large, 1)) == static_cast<double>(large));
    assert(value(reproduction_rate(1, large)) == std::ldexp(1.0, -63));
    const auto both_zero = reproduction_rate(0, 0);
    assert(!both_zero && both_zero.error_if()->stable_code == "ZeroTransmitterPopulation");
    assert(failed.error_if()->feature_id == "TLC-FC-29-GENERATIONAL-PROPAGATION-022");
    assert(failed.error_if()->provenance == tllib::generated::specs_commit);
    tllib::test::emit_acceptance("GP022-A01", "DEV4-GP022-A01");
  } else if (test == "GP023-A01") {
    assert(value(reproduction_regime(std::nextafter(1.0, 0.0))) == ReproductionRegime::decline);
    assert(value(reproduction_regime(1.0)) == ReproductionRegime::fragile_stability);
    assert(value(reproduction_regime(std::nextafter(1.0, 2.0))) == ReproductionRegime::expansion);
    assert(value(reproduction_regime(value(reproduction_rate(2, 4)))) ==
           ReproductionRegime::decline);
    assert(value(reproduction_regime(value(reproduction_rate(4, 4)))) ==
           ReproductionRegime::fragile_stability);
    assert(value(reproduction_regime(value(reproduction_rate(5, 4)))) ==
           ReproductionRegime::expansion);
    tllib::test::emit_acceptance("GP023-A01", "DEV4-GP023-A01");
  } else if (test == "GP024-A01") {
    assert(value(critical_reproduction_threshold(4.0, 2.0, 3.0)) == 7.0);
    assert(value(critical_reproduction_threshold(0.0, 2.0, 3.0)) == 1.0);
    assert(value(critical_reproduction_threshold(4.0, 2.0, 0.0)) == 1.0);
    assert(value(critical_reproduction_threshold(0.5, 4.0, 2.0)) == 1.25);
    assert(value(critical_reproduction_threshold(1e-200, 1e-200, 2.0)) == 3.0);
    tllib::test::emit_acceptance("GP024-A01", "DEV4-GP024-A01");
  } else if (test == "GP024-refusals") {
    for (const auto& result : {critical_reproduction_threshold({}, 2.0, 3.0),
                               critical_reproduction_threshold(4.0, {}, 3.0),
                               critical_reproduction_threshold(4.0, 2.0, {})}) {
      assert(!result && !result.value_if());
      assert(result.error_if()->stable_code == "CriticalThresholdProviderUnavailable");
    }
    for (const double zero : {0.0, -0.0}) {
      const auto result = critical_reproduction_threshold(4.0, zero, 3.0);
      assert(!result && !result.value_if());
      assert(result.error_if()->stable_code == "ZeroExpectedReproduction");
      assert(result.error_if()->feature_id == "TLC-FC-29-GENERATIONAL-PROPAGATION-024");
      assert(result.error_if()->provenance == tllib::generated::specs_commit);
    }
    const auto max = std::numeric_limits<double>::max();
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto inf = std::numeric_limits<double>::infinity();
    for (const auto& result : {critical_reproduction_threshold(nan, 2.0, 3.0),
                               critical_reproduction_threshold(4.0, inf, 3.0),
                               critical_reproduction_threshold(4.0, 2.0, inf)}) {
      assert(!result && !result.value_if());
      assert(result.error_if()->code == tllib::core::ErrorCode::invalid_domain);
    }
    for (const auto& result : {critical_reproduction_threshold(max, 0.5, 1.0),
                               critical_reproduction_threshold(max, 1.0, 2.0)}) {
      assert(!result && !result.value_if());
      assert(result.error_if()->code == tllib::core::ErrorCode::out_of_range);
    }
  } else {
    return 1;
  }
  return 0;
}
