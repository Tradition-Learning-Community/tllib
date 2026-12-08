# DEV C — M01 evidence and integration handoff

Branch: `completion/m01-interop`. Common base:
`75613147b2b073ebc2cd503c51d35a68f2893a60`.
Start of this intervention: `e237a0507eea46091f7cfe00c764f4d303501c9f`.
Last code commit before this manifest: `c88596260cec0e3adb8bd11732a86eca3970a636`.
Locked specs: `8d45656a9384c437bc972e0414735e2b689617c2`.

## Published work

| Commit | Scope |
| --- | --- |
| 9d6dc46 | Exact CI Ruff corrections (both Python files); native resolver initializer formatting candidate |
| e9a71cf | Native shared host resource coordination and revision visibility |
| bbac39b | Structured refusal of moved-from aligned view leases and regression |
| 399fa57 | Python opaque model, rank-three host capability, missing/denied ports, alias identity tests |
| 6beacad | Reject invalid MASTER provider status; preserve allowed status without scientific qualification |
| 0991636 | Native independent oracle fixtures, exact handoff operation names, echo/embedded NUL/empty payload |
| c885962 | Expired evaluator refusal and preservation; wrong dependency and missing provenance cases |

Earlier a254d88 and e237a05 retained. No PR, merge, changes to specifications,
global conformance decisions, scope, CMake or workflows. DCO attestations
remain pending; no invented sign-off.

## Real verification

- Nine oracle bundles and 77 acceptance identities compared with the nine
  pinned oracle.yaml, contract.json and acceptance.json files: exact ordered
  objects, relations, unresolved IDs, dependencies, payload fixtures and IDs
  agree. All nine optimized IRs explicitly specify evaluated/unresolved.
  Independent native fixture tests now exercise these bundles rather than
  constructing expected inputs from the product tables.
- Previous PR #374 workflows on test merge 2307f264: native #224 and Python
  wheel #154 passed; quality #132 failed Ruff formatting. The two inherited
  format defects are also visible in integration quality run 48027892238.
  These are historical results, not results for the current HEAD.
- Local isolated C++20 resource access tests: GCC 14.2, strict warnings,
  seven cases passed, including concurrency and moved-from selection.
  Command used: g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -pthread
  -I/tmp/dev-c-native/include /tmp/dev-c-native/tests/resource_access_test.cpp
  -o /tmp/dev-c-native/resource_access_test_final; executable returned 0.
  Recovered source files were checked against Git object IDs; the modified
  test and header bytes match the remote blobs respectively
  `9a6a195223aab16f7a83f12c804aef0d5d469efe` and
  `81f633e2e8ac1a450bef101b4d8c79b942cd0989`.
  Earlier isolated ASan/UBSan and 50 concurrency repetitions passed.
- Rank-three stdlib memoryview fixture indexing checked locally under
  Python 3.13; this is not wheel execution.
- New MASTER CTest and Python consumer tests are **not executed** in this
  environment. CPython 3.12 wheel, clean external consumers, full CTest/JUnit
  and exact formatter gate remain to run on the integrated revision.
  No current branch push or workflow_dispatch run was found. Connector has
  no dispatch operation; workflows are owned by the orchestrator.
  The C++ initializer formatting candidate has not been checked by clang-format 18.

## Acceptance and design scope

77 MASTER IDs matched to pinned sources; no new normative acceptance
markers emitted, no new qualification of the 77 claimed. Existing AF13-T16
marker is retained. The independent tests are technical fixtures, not a
scientific evaluator or authoritative live symbol resolver. Source integrity
and individual CTest evidence still need the orchestrator's locked-spec gate.

| Design case | Evidence/limit |
| --- | --- |
| AF11-T19 | Opaque descriptor survives evaluator expiry; actual shared external reference resolution remains to receive |
| AF12-T31 | Native strided view and aligned lease tests; higher rank explicit host case added |
| AF13-T05 | Native expired owner tested, MASTER expiry cases added |
| AF13-T06 | Missing/incompatible capability and no callback cases added |
| AF13-T14 | Opaque model callback without internal observation added |
| AF13-T18 | Two technical feature requests reuse one capability in Python test |
| AF13-T27 | Explicit rank-three host operation added; no GPU/device exchange qualified |
| AF13-T29 | Native shared gate across writer/readers tested; external mutation reconciliation not delivered |
| AF13-T30 | Native incompatible reads/writes rejected and independent accesses tested |
| AF14-T41 | Technical restriction and independent resource test; no fairness conclusion inferred |
| AF16-T03 | Shared host-owned revision visibility tested; scientific revision attribution not demonstrated |
| AF16-T23 | Opaque model with inaccessible internals added; no schemes inferred |

None of these twelve design cases is marked fully received by this manifest.

## Integration requirements

- #288/#344: supply authoritative read-only Community/Disciple symbol
  resolution tied to the exact required identity and revision. Current
  SuppliedReadOnlySymbol is caller-attested, not a live scientific resolution.
- #351: external mutation remains refused; do not bypass reconciliation.
- #342/#345: retain qualified CPU 1D/2D boundary; use explicit host port for
  higher rank/device or refuse; no implicit copies, no GPU support claim.
- Run the existing native, Python wheel (CPython 3.12), quality and pinned
  specs workflows on the integration revision. Record actual acceptance-level
  evidence and DCO attestations without weakening the gates.

## Follow-up — individual proofs and twelve design scenarios

The previous statement that no new individual acceptance markers had been emitted
is superseded by this follow-up. Code HEAD before this index: `459a05b26a63f8f68ffb871d2673aabb4a0889cf`.

| Commit | Scope |
| --- | --- |
| f81fad5 | 68 individual behavioral markers linked to native assertion groups, with stronger envelope/identity/error checks |
| 75bd43d | Nine source-integrity markers in a separate CTest using the exact pinned checkout before and after the native exercise |
| 354218a | Twelve named design markers in native resource tests, including actual two-feature reuse, opaque host, strided/rank-three boundary and resource-level alias coordination |
| 459a05b | Explicit PC11 domain checks, two independent read capabilities observe the same host revision; source package and IR integrity strengthened |

[dev-c-proof-index.json](dev-c-proof-index.json) contains the **77/77** individual
acceptance associations and **12/12** assigned design associations, with exact
testcase names, artifact paths and pending execution status. Nine source-integrity
cases use `tests/master_source_integrity.cmake`, registered only if the existing
`TLLIB_HC_SPECS_DIR` is supplied. The remaining 68 use native C++ oracle tests.
No results are marked passed in the index. The earlier AF13-T07, AF13-T09 and
AF13-T16 markers are retained and already belong to global reception scope.

Design cases exercise the available technical contracts; they are not substitutes
for scientific attribution, living-symbol authority or external-effect
reconciliation. AF11-T19 uses shared read-only documentary resolution and
AF13-T29/AF16-T03 use local host-owned writes protected by the declared gates.
No external mutating provider has been enabled.

Only the DEV C test registration block in CMakeLists.txt was extended. No global
decisions/scope, workflow, other branch, specification, PR or issue was modified.
Actual new native/wheel/formatter runs remain required; source mappings and marker
presence have been checked through the GitHub connector. No current-commit CI
result is claimed. DCO remains pending.
