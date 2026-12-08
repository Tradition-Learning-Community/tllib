# M01 — DEV A evidence handoff

Date: 2026-12-08. Branch: `completion/m01-structures`. Base: `75613147b2b073ebc2cd503c51d35a68f2893a60`. Locked tllib-specs: `8d45656a9384c437bc972e0414735e2b689617c2`. This manifest describes the implementation head `8637d22e8586bcd1acdcc2eb02ff79cac54adf45` (its documentation commit is excluded from that identity). It is not a qualification decision.

## Implementation and evidence routing

| Commit | Scope | Native CTest evidence targets |
| --- | --- | --- |
| 1d92d9bda2b7edb219e65203798e04e8e756b75f | #342 ordered declared axes; reject incompatible scientific spaces before composition, including identical shapes | m01_compatibility (AF13-T08); existing m01_selection, m01_products, m01_finite_join, m01_time, m01_precedence |
| 05b9cf84a619b58769ca1e290d281822b520b982 | #360 VALUES-003 non-empty symbol table; negative and preservation tests; existing Python fixture | m01_values_3 |
| 002c77e2e08f69d171caf0ee89c4964eb359ce38 | #360 other symbolic VALUES and VALUES-011 non-empty measure catalogue | m01_values_{1,4,5,6,7,8,9,10,11,12,13} |
| 5c717fa9cc382a6523eb1190523d3fbe63e5d9cc | Attach existing acceptance metadata function to existing native domain, model and boundary targets | No added CTest targets or changed gates |
| 8095bca4dcf410f8b0f8ea780dc8f8a09ce2392a | #296 independent Disciple reference fixtures; Community structural completion distinct from scientific status; ethical invariant template source | m01_disciple_{3,4,5,8}, m01_community_{3,4}, m01_huit_6, m01_invariants_6 |
| ac1350645a55b178715e43b3cfc80ca4fe133c8d | #296 Dynamics structural type guards (003 and 007), undefined state-space/completeness metadata (006), native and Python fixture updates | m01_dynamics_{1,2,3,4,5,6,7} |
| 8637d22e8586bcd1acdcc2eb02ff79cac54adf45 | #296 boundary tests: opaque evidence, exact object order, refused scientific execution | m01_virtues_5, m01_capacities_{5,6}, m01_competencies_{4,5}, m01_generational_{3,4,8,12,13}, m01_expansion_{3,13,15,16} |

The three test sources under tests/m01_structures (domain_test.cpp, model_test.cpp, boundary_test.cpp) carry the exact candidate acceptance identifiers emitted after assertions. In particular, the twelve VALUES cases have 96 identifiers matching the locked acceptance inventory. These are **candidate evidence producers**, not evidence that a test has run. The existing #288 state tests and existing MESSAGE-002 and COHORT-001 qualified decisions were preserved. Do not mark the remaining 41 obligations qualified from this document or from source markers alone.

## Executed locally

The published first lot's three changed files were independently reconstructed and their Git blob SHA-1 verified:

- include/tllib/core/representation.hpp: 5de8ed0817719b565438ae79b843bbbce7e705bf
- include/tllib/core/numeric_representation.hpp: d88aa5b40fd341c6a3daa948d1200e596a2b28af
- tests/m01_structures/composition_temporal_test.cpp: f45f71c618ed1f34e4dfa466cf9831702d3346d5

Using the matching native dependency subset and GCC 14.2.0:

```sh
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -O0 -g -Iinclude tests/m01_structures/composition_temporal_test.cpp -pthread -o /tmp/m01-check
# Repeat with -O2 and with -O1 -g -fsanitize=undefined,address -fno-omit-frame-pointer -no-pie.
# In each configuration:
for t in selection products compatibility finite_join time precedence; do /tmp/m01-check "$t" || exit; done
```

Debug: 6/6; optimized: 6/6; ASan/UBSan: 6/6. These are standalone executions, not a full CMake or authoritative CTest evidence run. No claim of executed domain/model/boundary/Python tests from later commits. Native compiler, release and sanitizer coverage of those lots remains required.

## CI findings and reconciliation constraints

At base, the pinned-specs qualification run 48027902767 (job 147345117262) executed 183/183 native tests successfully, but failed the M01 qualification gate (12/102 obligations, 24/44 design cases, 35 missing DCO attestations). The quality run 48027892238 (job 147345080055) reported formatting differences in bindings/python/native/scientific_records.hpp and tests/python/test_scientific_records.py (DEV C scope). No change to those files here. The completion branch has no push-triggered workflow; the connector reported no runs or commit statuses for the implementation head. Full CI cannot be inferred from local results.

## Remaining work / cross-owner interfaces

- DEV A: execute all native domain/model/boundary targets; complete remaining acceptance cases, especially independent artifact-chain verification, transport metadata order, generational exact source-form comparisons and symbolic conservation beyond currently asserted properties. Verify Values parsing limitations against authoritative contracts; retain unresolved semantics. Do not replace these by self-confirming constants or unsupported execution.
- DEV C: explicitly adapt Python representation signatures to ordered optional axes; verify structural Dynamics carrier and VALUES-003 input changes with the existing Python regression fixtures and bindings; address the two reported formatting failures. No changes to bindings in this branch.
- Orchestrator: reconcile the branch, run authoritative CMake/CTest and Python wheel jobs on a supported CI ref, collect acceptance markers with source/commit/snapshot/hash, reconcile conformance decisions and scope only after successful evidence, and resolve DCO. The GitHub connector cannot supply a personal DCO attestation; commits are intentionally not falsely signed on behalf of another person. No PR, merge, other branch, issue, workflow, specs repo or global conformance decision was modified here.

The authoritative M01 gate remains unchanged. This branch is a published implementation increment, not a completed M01 qualification.
