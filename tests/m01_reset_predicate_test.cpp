#include "acceptance_evidence.hpp"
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
  tllib::test::emit_acceptance("DRI015-A01", "m01_reset_predicate");
  tllib::test::emit_acceptance("DRI015-A02", "m01_reset_predicate");
  tllib::test::emit_acceptance("DRI015-A03", "m01_reset_predicate");
  tllib::test::emit_acceptance("AF16-T31", "m01_reset_predicate");
}
