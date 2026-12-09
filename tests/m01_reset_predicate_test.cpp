#include "acceptance_evidence.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <tllib/domains/drift_and_correction/continuity.hpp>
using namespace tllib::domains::drift_and_correction;
void check(bool ok, std::string_view label) {
  if (!ok) {
    std::cerr << label << '\n';
    std::exit(1);
  }
}
int main() {
  auto a = reset_continuity({1., 4., 0.5, true});
  check(a && a.value_if()->C_cont == 0.75 && a.value_if()->admissible, "DRI015-A01");
  auto b = reset_continuity({1., 0., 0.5, true});
  check(!b && b.error_if()->stable_code == "ResetContinuityDenominatorZero" && !b.value_if(),
        "DRI015-A02");
  auto c = reset_continuity({2., 4., 0.5, true});
  check(c && c.value_if()->C_cont == 0.5 && !c.value_if()->admissible, "DRI015-A03");
  auto d = reset_continuity({1., 4., 0.5, false});
  check(d && !d.value_if()->admissible, "vitality false");
  auto e = reset_continuity({1., 4., 0.5, std::nullopt});
  check(!e && e.error_if()->stable_code == "ResetContinuityProviderUnavailable",
        "missing final provider quantity");
  for (const ContinuityInputs missing : {ContinuityInputs{std::nullopt, 4., 0.5, true},
                                         ContinuityInputs{1., std::nullopt, 0.5, true},
                                         ContinuityInputs{1., 4., std::nullopt, true}}) {
    auto result = reset_continuity(missing);
    check(!result && !result.value_if() &&
              result.error_if()->stable_code == "ResetContinuityProviderUnavailable",
          "each required operand");
  }
  const auto lower = reset_continuity({1., 4., std::nextafter(0.75, 0.), true});
  const auto upper = reset_continuity({1., 4., std::nextafter(0.75, 1.), true});
  check(lower && lower.value_if()->admissible, "strict nextafter lower");
  check(upper && !upper.value_if()->admissible, "strict nextafter upper");
  const auto signed_zero = reset_continuity({1., -0., 0.5, true});
  check(!signed_zero && !signed_zero.value_if() &&
            signed_zero.error_if()->stable_code == "ResetContinuityDenominatorZero",
        "signed zero denominator");
  tllib::test::emit_acceptance("DRI015-A01", "m01_reset_predicate");
  tllib::test::emit_acceptance("DRI015-A02", "m01_reset_predicate");
  tllib::test::emit_acceptance("DRI015-A03", "m01_reset_predicate");
  tllib::test::emit_acceptance("AF16-T31", "m01_reset_predicate");
}
