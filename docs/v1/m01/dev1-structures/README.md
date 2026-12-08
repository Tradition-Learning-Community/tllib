# DEV 1 — M01 — Structures, expressions and models

Branch: `dev/m01-structures`. Tested code: `ca30526f9454333dc94ba9c5c1418432f59d21fa`. Locked specifications: `8d45656a9384c437bc972e0414735e2b689617c2`.

## Delivered native scope

| Issue | Native contribution | Targeted local tests |
|---|---|---|
| #342 | Common compositions, representations, time, expression, operation contracts and validation | selection, products, compatibility, finite_join, time, precedence, numeric, operation, expression |
| #288 | State identity, selections, situations and revisions; reuse the existing persistent index | state_references, state_history, state_atomicity |
| #296 | 29 feature-specific structural constructors/descriptors/guards across the three assigned groups (15 + 5 + 9) | 29 domain cases |
| #358 | Independent twelve-coordinate COHORT-001 profile, no scientific evaluation | cohort_nominal, cohort_count, cohort_preserve |
| #360 | 12 symbolic VALUES constructors, validators and refusal boundaries | 12 domain cases |

No new scientific execution or solver is asserted. All source-level unresolved semantics remain subject to the locked contracts. No main/PR/issue closure or specs change was performed by DEV 1.

## Actual verification

Standalone CMake, GCC 14.2.0, CMake 3.31.6, assertions enabled in both modes. **57/57 Debug and 57/57 Release**, including the existing MESSAGE-002 regression. The source subset and Git blob identities used in these builds are listed in [native-evidence.json](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M01/evidence/docs/v1/m01/dev1-structures/native-evidence.json). Raw CTest JUnit reports: [debug.xml](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M01/evidence/docs/v1/m01/dev1-structures/debug.xml) and [release.xml](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M01/evidence/docs/v1/m01/dev1-structures/release.xml). The reports identify local MESSAGE-002 instrumentation as `UNCOMMITTED_LOCAL_PATCH`; they are not qualified CI acceptance attestations.

From the repository root, reproduce the standalone suite:

```sh
cmake -S tests/m01_structures -B build/dev1-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev1-debug --parallel
ctest --test-dir build/dev1-debug --output-on-failure
cmake -S tests/m01_structures -B build/dev1-release -DCMAKE_BUILD_TYPE=Release
cmake --build build/dev1-release --parallel
ctest --test-dir build/dev1-release --output-on-failure
```

The root CMake also registers the suite against `tllib::tllib`; the complete root build was not executed here because GitHub clone/dependency access was unavailable in the build environment.

## Reception boundaries and remaining work

- The 42 native feature entries in [native-evidence.json](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M01/evidence/docs/v1/m01/dev1-structures/native-evidence.json) map exact feature IDs to source contracts, test code and CTest names. They are **targeted engineering evidence, not a claim of all individual normative acceptance cases passing**. In particular fixtures that reuse internal source constants do not independently prove correspondence to the snapshot. Do not promote `conformance/decisions.json` or mark issues complete on this evidence alone.
- Python surfaces, typed stubs, packaging and per-feature C++/Python parity have not been implemented/verified for this increment; the existing bridge remains unchanged. The local environment lacks nanobind. Integrate with the designated Python contributor and run the installed-wheel and native parity suite.
- Reconcile the common APIs with the actual #340/#119 consumers and other DEV branches; run the complete repository CI, sanitizer and supported compiler/platform checks. No full CI result is asserted.
- Source references and opaque fields must be checked against the exact locked artifacts, including the complete individual acceptance matrix. VALUES-005/007 use deliberately limited structural framing checks, not a scientific grammar or evaluator. The common source record layer is structural transport, not a universal symbolic execution engine. GP003 dependency wording differs between the handoff and mathematical contract; preserve the ambiguity for normative review, do not infer a new dependency. Community completion/status, per-symbol source evidence and all refusal/error cases require acceptance-level review.
- The GitHub connector published the code on the explicitly assigned branch. It does not provide author DCO attestation; all contribution commits remain subject to the repository's DCO process and authorized maintainer review before integration. Do not forge sign-off or bypass the merge gates.

**Handoff disposition: native implementation increment published and locally tested; integrated reception is not complete.**

Original evidence files remain accessible at [the historical product commit](https://github.com/Tradition-Learning-Community/tllib/blob/97a1c437a8532882c2a6e4b2c04d8704418a8b0e/docs/v1/m01/dev1-structures/README.md).
