#pragma once

#include <iostream>
#include <string_view>

namespace tllib::test {
// Emitted only after the assertions for this acceptance have succeeded.
// Metadata comes from the proof target's build, not the decisions document.
inline void emit_acceptance(std::string_view id, std::string_view testcase) {
  std::cout << "TLLIB_ACCEPTANCE_V1|" << id << '|' << testcase << '|' << TLLIB_EVIDENCE_SOURCE
            << '|' << TLLIB_EVIDENCE_COMMIT << '|' << TLLIB_EVIDENCE_SNAPSHOT << '|'
            << TLLIB_EVIDENCE_SOURCE_SHA256 << '\n';
}
} // namespace tllib::test
