# M01 DEV 2 — independent numerical contribution

Base M00: cca5b059af04b713be3fd309e4dbc4c57005563b.
Scientific snapshot: 8d45656a9384c437bc972e0414735e2b689617c2.
Scope: #343, #119, #90, #140, #157, #162, #170, #231.

The branch supplies private kernels in src/detail/numeric, local consumers in
src/domains/m01_local_numeric.{hpp,cpp}, and targeted CTest groups registered
by cmake/M01Numerics.cmake. It does not require live TL entities, a System,
a second engine, Python to execute native calculations, or an artificial provider.
No other developer branch has been imported.

- PC12: compose_checked consumes the caller's compatibility/effect check, refuses
  before either callable on false/error, then preserves invocation order.
  Bind actual PC09/11 descriptors from #342 at integration; no purity inferred.
- PC13–16: finite float64 arithmetic, guarded division, ordered reductions,
  weighted sum, minimum, mean, norm, dot, Euclidean and cosine; positive-support
  natural-log KL terms only (no invented zero or normalization policy).
  Numeric errors are technical, not scientific thresholds.
- #119: native cohort::cohort_metrics and Python cohort_metrics operate on already
  validated compatible 12-coordinate profiles. Python borrows native contiguous
  float64 buffers using BufferLease and M00 ArrayView; no hidden copy. Connect
  #358 profile and full source provenance at orchestration.
- #90: matrix_structure performs the local ordered shape and closed interval
  checks. Attach the exact VALUES-018 descriptor/trace at integration:
  TLC-SO-VALUES-047, TLC-SR-VALUES-046, UNRES-M, UNRES-ENDPOINTS,
  UNRES-CATEGORIES, UNRES-OUTPUT, TLC-EA-TLC-FC-09-VALUES-018-001.
  The active registry IR and selector govern; historical IRs comparison-only.
  Mode remains conditionally_executable. Zero order uses the existing
  VALUES_DECLARED_ORDER_MISMATCH as an engineering choice. No category.
- #140: system_health native and Python; named ten scalar operands, no normalization.
- #157: artifact_reference, elder_average and both count guards on supplied final
  values; no artifact/council selection, provider science or invented norm.
- #162: reset_continuity native and local denominator guard. The finite-scalar
  strict source predicate is local; replace its comparison with DEV4's
  examination::strictly_greater at orchestration, not a second engine.
- #170: replication_quality on explicitly supplied finite rows, cardinality and
  maximum deviation guards, exact source time factor; no integral or repair.
- #231: resistance_total native and Python, corrected handoff 1.0.1;
  sum four provided compatible components, no reproduction threshold.
  Attach the source-backed operand/descriptor boundary in the shared API.
- #361: reuse add, subtract, multiply, divide_nonzero and reductions privately.
  DEV4 retains the scientific reproduction operation, guard codes and classification.

Qualification scope: local GCC 14.2 C++20 harness compiled the corresponding
numerical sources with M00 result.hpp and array_view.hpp (exact Git blob IDs
68e330b24f420c20ff2b16034082e22f0a364e08 and
75646dcad6dabdff8262e2f5e7b5477b49a29045). Some transferred source files
were reformatted or identifiers renamed; the harness is not a full checkout
of this Git commit. 12/12 CTest groups in Release; 12/12 in ASan/UBSan.
Seven Python tests passed in an isolated CPython module using M00 error
mapping and buffer lease; health direct CLI parity; profile/resistance
independent arithmetic fixtures and errors. Raw logs in [the M01 archive](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M01/evidence/tests/evidence/m01-numerics/); original public files at the [historical product commit](https://github.com/Tradition-Learning-Community/tllib/blob/97a1c437a8532882c2a6e4b2c04d8704418a8b0e/tests/evidence/m01-numerics/).
No full product build, wheel, Windows/MSVC, all 41 acceptance runs or conformity
disposition changes are claimed. Remaining reconciliation: shared representations,
provider evidence, traceable envelopes for conditional operations, common
examination, complete public conditional surfaces, parity and acceptance mapping.
Do not interpret local arithmetic as scientific conformance or live TL activity.
