# M01 / DEV B — numerical information primitive

Partial evidence only; not a conformance receipt.
Base: 75613147b2b073ebc2cd503c51d35a68f2893a60.
Locked specs: 8d45656a9384c437bc972e0414735e2b689617c2.

## #343 / PC16

Preserve the strictly positive natural-log arithmetic kernel and caller-supplied errors. Use log1p for nearby positive operands and the log difference for distant operands. This is a numerical method selection, not a scientific threshold. No normalization, epsilon, clamp, zero convention, scientific interpretation or provider is introduced. The consumer must establish support and its convention.

Extend existing m01_reduction tests: directional analytical oracles, adjacent and extreme positive floats, shape mismatch, empty input, undefined and nonfinite terms, late failure, raw weighted sums. No new CMake target, acceptance marker, public signature or Python binding.

## Local evidence (2026-12-08)

Five original source files were reconstructed from exact connector contents and checked against the baseline Git blob hashes. Original primitive suite passed; extended regression against the original kernel failed at KL adjacent positive operands. The corrected suite passed GCC 14.2 and Clang 17 scalar, reduction and all groups, with C++20, warnings as errors, and FP contraction disabled. GCC ASan+UBSan all passed before the formatting-only adjustment. After formatting, all passed again on both compilers. The published numerical source and test blobs were compared exactly with the tested local blobs.

Reproduce with g++ or clang++: -std=c++20 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -O2 -Iinclude -Isrc tests/m01_numeric_primitives_test.cpp, then run the executable with scalar, reduction, and all.

This supports private arithmetic portions of AF12-T15/16 only. No normative acceptance or design case is claimed received. Full checkout CMake/CTest, catalogue conformance and Python parity remain unverified for this change.

## Reconciliation

EXPANSION-014 locked package 1.0.1 and #231 authorize the sum of four compatible supplied operands, not upstream resistance construction or reproduction threshold. Baseline native implementation and A03/A04 tests exist; registry still says unimplemented. Registry changes remain with orchestrator. Full acceptance not executed here.

The preceding CI format correction touches only the reported C++ and Python formatter violations. GitHub connector cannot provide personal DCO attestation; no sign-off was fabricated. Branch publication is provisional pending authentic DCO and CI. No PR, merge, issue, spec, workflow or reserved conformance file change.

## #359 / THEOREMS-009

Correct the stable error for wrong source position to WRONG_SOURCE_ORDINAL, as required by the pinned contract and A03. Extend the existing native test with exact error checks, no partial result, opaque preservation, repeated construction and structural execution refusal. No theorem proof or scientific evaluation is introduced. Native compilation and execution of this change have not been performed; no new acceptance markers are claimed. The DEV B branch has no automatic push CI under the existing workflow filters.

## #359 / THEOREMS-002, 003, 005, 006

Strengthen existing native structural tests against locked acceptance oracles: exact keyed equation preservation (including equal payloads and reversed order), stable errors and atomic failure, separate CNS families and proof metadata, exact six-entry theorem index with preserved quantifier and proof status, repeatability and forbidden evaluation. No new acceptance markers or scientific execution claims. Compilation and execution pending.

## #359 / THEOREMS-007 and 008

Extend native structural regression for exact context populations, opaque payload and edge preservation, source order of the eight roles, duplicate unresolved rejection, stable errors, repeatability, proof metadata and forbidden evaluation. Compilation and execution pending; no acceptance markers added.

## #344 / PC29 finite examination

Added native finite quantifier examination in qualified_examination.hpp, only on an explicit complete finite population bound to the exact supplied domain reference and a compatible pure callable. Budget exhaustion, decisive witness/counterexample and exhaustive verification are distinct; no attribution of scientific capacity, no wider-domain proof or provider invented. Empty-domain interpretation deferred to the consumer. Tests exercise witness, incomplete search, established absence, universal sample/exhaustive distinction, counterexample, callback failure, incompatible effects/domain, duplicate occurrences, zero budget, and structural refusal. AF12-T10, AF15-T08/T09 candidates; not marked received before execution. New native surface needs parity review by DEV C. Compilation and execution pending.

## #361 and #343 / native numeric and reproduction regressions

GP022/023/024 already implement the three locked operations and their individual acceptance tests. Strengthened technical count/ratio boundaries, strict classification of calculated rates, source provenance and singularity, absent/nonfinite operand and overflow refusals without changing the source expression or scientific policy. Added direct vector primitive oracles for norm, dot, Euclidean and cosine, including zero, subnormal, maximal finite, incompatible shape, empty and overflow. No new dependency or provider. Native execution pending.

## #295 / dimensions and invariants (10 contracts)

Correct HD-005-MISSING: absent required law now returns FAIL_HUIT_005_MISSING_TRACE, as the authoritative oracle prescribes; duplicate/unknown roles and execution requests remain OPERATION. Extended both dimension tests with all-field preservation, trace and exact unresolved identities, repeatability, reordered semantic keys, missing data and execution refusals. Extended the eight separate invariant cases with exact record and relation preservation, source/provenance, stable error codes, rejection of promotion and evaluation, missing references, exact eleven unresolved IDs and bad attachments. No scientific meaning or executable semantics added. Native execution pending; individual catalogue reception not claimed.

## #295 / claims and domain boundaries (13 contracts); #359 CNS family correction

Strengthened all 13 separate existing boundary tests: compare exact eight shared IDs, stable error provenance, repeatability, refusal for every forbidden operation, independent dependency mutations, and byte-exact cascade source claims from the pinned manuscript paths and line ranges. Correct THEOREMS-005-A04: a claim citing the opposite registered family is a CLAIM_FAMILY_COLLISION, not merely missing provenance. Missing/unknown source retains its distinct error. Native compilation and execution pending.

## Additional native consumer regression / #90 #119 #140 #157 #162 #170 #231

Added all ten independent missing health operands, zero and signed raw weights, independent resistance terms and missing components, late missing fidelity operands, late zero replication denominator, all required reset inputs and adjacent strict thresholds. Existing native interfaces and source formulae are unchanged. EXP030014-A01 marker is emitted only after the actual aggregate assertions succeed. No acceptance claim for source-undefined science. Full consumer CTest pending.

## Executed numeric regression (2026-12-08)

Reconstructed and verified exact Git blob hashes for six native files at 381c98d033382df3b935fcee8c98dae000b0080f, including tests/m01_numeric_primitives_test.cpp (b30ed8af86da962c7f18afe247d826bd51d7b12c), vector.hpp (2cd160d596a5f0b306cad5a95732f02debd4ed57), information.hpp, reduction.hpp, scalar.hpp and core/result.hpp. GCC 14.2 and Clang 17 each passed scalar, reduction and all under C++20 with -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -O2. GCC ASan+UBSan all passed. These are native isolated primitive tests, not whole-repository CTest or CI.

## Explicit compatibility and coverage (#231 #343 #344)

Added the native resistance_total_checked overload by distinct name (no ambiguity in existing bindings): exact four scalar float64 representation signatures, rejection of heterogeneous spaces/units/shapes/types and incomplete signatures before arithmetic with ResistanceOperandUnavailable; the trusted compatible scalar route remains unchanged. This provides a concrete AF12-T14 candidate without inventing conversion or a scientific type. Finite examinations require an explicitly complete domain to conclude exhaustive satisfaction/absence; the default is partial, even when every supplied sample has been visited. Added tests for this distinction and markers emitted only following successful assertions. Full native execution pending. DEV C can assess the new native surface independently.

## Executable acceptance instrumentation (#359 #344)

Added explicit per-ID acceptance emission for the exercised seven theorem groups 002/003/005/006/007/008/009, omitting 007-A08 until its complete preservation status is checked. Emission follows all assertions in the corresponding existing CTest target; no generated proof result or theorem evaluation. AF12-T08 uses a preserved expression descriptor and a separately declared, fixture-only compatible evaluator, observing the same result and scope as the callable on three inputs. The fixture establishes no general equivalence or implicit parser. Native CI execution pending.
