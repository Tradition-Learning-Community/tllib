# M01 — Consolidated performance optimization specification

Status: proposed implementation plan, 2026-12-08. Not implemented. Product baseline 21c7bc43bff4202765bb16115dcb3ef9653aea76; CI merge 68c783ab6ff263cff7cef04185bb328bc0a732c8; specs 8d45656a9384c437bc972e0414735e2b689617c2. Work only on the current PR #373 integration branch, no merge, no main/M00/spec changes. [Executed experiments](../../../../benchmarks/notebooks/README.md). The initial imported results are observations, not scientific criteria or acceptance thresholds.

## Inventory and work packages

| ID | Evidence / cause | Required treatment |
| --- | --- | --- |
| OPT-01 | BENCH06 registry construction 100/1000/4000: 0.113/7.547/142.705 ms; Builder::add scans slots twice | Index resource ID ↔ exact access-gate identity and capability binding mode; preserve error precedence and strong rollback; target O(N log N) construction, not a timing threshold. |
| OPT-02 | BENCH05 eagerly constructs Error strings on success in local numeric and reproduction paths | Lazy typed error factories; preserve complete errors. |
| OPT-03 | 52 ordinary allocations per nine-call path, includes reduction error objects | Instrument and remove unnecessary allocations in private scalar/reduction/vector/information/composition primitives, without changing public Result. |
| OPT-04 | BENCH06 effective=request copies payload; native echo 4 vs 1 allocations | Profile metadata/payload separately; reduce proven redundant copies. Borrowed port requires separate compatibility/ownership review. |
| OPT-05 | BENCH05 explicit signatures 179.50 vs 42.69 ms/10000 paths; Python reparses dicts; C++ allocates shape vector | Remove trivial allocations; assess immutable native signature handles, no cache keyed by mutable dict identity. |
| OPT-06 | Stable arithmetic reference 68.013 ms vs tllib 190.781 ms in separate diagnostic | Preserve stability, finite checks and ordered reductions. Evaluate faster stable norms only with independent extreme-value and error tests. |
| OPT-07 | BENCH05 100000 rows: C++ direct 2.957, NumPy 44.261, tllib C++ 176.269, tllib Python 911.159 ms | Separate bridge cost; evaluate batching only for independent operations with equivalent validation and effects. Baselines do not implement all contracts. |
| OPT-08 | BENCH04 100000 instances + associations: 221.35 MiB/570.86 ms; chunks 1000 yield 153.58 MiB, 10000 yield 439.95 ms | Profile ChangeSet, PMR, revisions and AVL separately; consider private bulk build without changing atomic publication. |
| OPT-09 | 120 cycles, retained views 56.21 vs released 35.98 MiB | Explicit view lifetime; retain all required revisions; cost not demonstrated leak. |
| OPT-10 | Changes per record scale from 1.276 to 3.020 us (1k to 100k) | Retain immutable AVL path sharing; profile duplicate searches and allocations, avoid speculative index replacement. |
| OPT-11 | Shared vs independent resource at 4 threads 6.50 vs 11.99 M calls/s | Profile leases, weak-owner promotion, refcounts, atomics. Preserve access policy, RESOURCE_BUSY, cancellation and ownership. No hidden scheduler. |
| OPT-12 | Canonical serialization of examination metadata in Python bridge | Isolate cost, consider cache only for truly immutable content. |
| OPT-13 | Python conversion and per-call allocations | Profile before optimizing; no normative Python duplicate. |
| OPT-14 | Situation absent from tested wheel | Check #288 and public scope; expose only if required/approved, no premature System. |
| OPT-15 | Noncontiguous/negative strides rejected by relevant Python adapters | Contract limitation; study physical bounds, alignment, stride, owner lifetime; no implicit copy or unsafe view. |
| OPT-16 | Short endurance only; stable RSS over 20 cycles | Extend bounded repeatable endurance tests; do not claim absence of leaks. |
| OPT-17 | Initial measures on one Linux host | Verify Windows/Linux CI, native/Python wheel ABI; comparative performance only under equivalent conditions. |

## Four phases

1. Freeze measured reference and profile. Read original experiment sources, current contracts/ADR, owner issues (#288/#289/#340/#341/#342/#343/#345 etc.), tests and real HEAD. Verify package pairing, data and source hashes. Parameterize runners for future verified packages while preserving historical evidence. Identify safe scope, separate hypotheses and confirmed causes.
2. Implement low-risk fixes in coherent commits: lazy errors and allocation reductions (numeric private headers, m01_local_numeric.cpp, reproduction.cpp), indexed ProviderRegistry::Builder (provider.hpp, access.hpp); safe local changes to representation validation, request transport and state. Preserve alias checks both directions, registration failure consistency, public types, stable error precedence. Targeted tests at each commit, no artificial DCO.
3. Profile and improve state/runtime/numerics/interop: Situation::apply and PersistentIndex, lease contention, payload copies and conversions, stable norms. Preserve atomicity and all historical references, PMR, immutable AVL and shared roots, cancellation and reconciliation, configuration authority. No automatic chunking across observable publications; no fast-math; no speculative API changes, scientific assumptions or hidden copies. Borrowed ports, resident signature handles, batch API or extra state bindings are separate design candidates unless already required and approved. Record blocked candidates rather than weakening contracts. Extend functional/endurance/concurrency tests as appropriate.
4. Qualify integrated candidate: build/install C++20 SDK and actual Python wheel, run all relevant CI on exact source and merge SHA; paired baseline/candidate runs on equivalent host, settings, inputs and workload. Re-run BENCH04/05/06, preserve original code/evidence in Git history, update same permanent notebooks and active results. Publish raw measurements, dispersion, provenance, regression tests and limits. Report remaining reservations; no merge or closure.

## Invariants and acceptance

Keep snapshot and science untouched; qualification at least 102/102 obligations, 621/621 acceptances, 44/44 M01 design, 24/24 HC; 197 reference tests plus new tests, four M00 cumulative design cases separately established. Preserve C++/Python single engine, ABI/support, parity, all negative/edge-case semantics, error fields and ordering, nonfinite/overflow behavior, strict thresholds and extreme magnitude accuracy. Run Linux/Windows native, bridge, sanitizer/TSan, wheel matrix, external consumers and installed wheel tests where applicable. Keep release V1 gate distinct. Use raw results and repeated paired observations, not invented targets. Verify regressions against baseline; revert or document candidates that do not improve safely. Existing DCO/receipt/CI archive reservations remain open. No fabricated sign-offs, no history rewrite or bypass, no new PR/branch unless explicitly authorized after a real blocker. Product source changes and benchmarks kept in coherent commits on #373. Do not declare scientific TL superiority from technical fixtures.
