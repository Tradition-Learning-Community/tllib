# Performance engineering — lessons from M00 experiments

Status: engineering guidance, not a scientific contract or acceptance threshold. Evidence: [BENCH02 RUN001](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/benchmarks/notebooks/bench02/results/BENCH02-RUN001.json), Linux CPython 3.13.5, NumPy 2.3.5, five repetitions, tested merge commit `43f001767a03913e6b71872a8b4518fdd8a1ea2e`. BENCH01 remains a complementary exploratory study.

## Measured evidence

100,000 objects, 50 synchronous iterations (5 million updates): pure Python 1280.573 ms; NumPy 48.426 ms; experimental C++ kernel using the SDK 10.995 ms (116.47x and 4.40x respectively). The kernel is not a public product operator. Direct invocation of the same bytes provider 10.347 ms; actual tllib runtime 11.658 ms (12.7% additional median time). End-to-end bytes case: direct 12.083 ms and runtime 11.580 ms; this small reversal does not establish a runtime speed advantage. Separate measurement cases are not interchangeable. Single host; no peak memory result or scientific performance claim.

## Design guidance

- Prefer a coarse-grained native operation over repeated Python/C++ transitions where the scientific contract, ordering, cancellation, evaluation and regulation boundaries permit. Never skip required checks or observable effects merely to batch work.
- Keep data resident in suitable buffers across repeated transformations; reuse allocated storage, avoid unnecessary materialization and serialization, and preserve ownership/lifetime/aliasing guarantees. Copy explicitly when required.
- Fuse compatible computational steps only when results, precision and scientific semantics are preserved. Verify equivalence before timing.
- Reuse established numerical and graph libraries for operations they already optimize. Do not introduce redundant kernels merely to demonstrate native speed.
- Measure the complete operation including conversions, dispatch and outputs; separately isolate kernel and runtime overhead. Include conventional optimized baselines, vary problem size and invocation granularity, retain raw measurements and negative results. No arbitrary acceptance speedup from a single host.
- Treat future bulk APIs as design candidates requiring contract review and tests; do not invent scientific operators or make experimental kernels public by default.

These findings inform implementation of the runtime, resources, numeric and state zones. They do not change tllib-specs, its pinned snapshot, or scientific feature coverage.

## BENCH03 — Native residency and interaction granularity

Evidence: [BENCH03 RUN001](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/benchmarks/notebooks/bench03/results/BENCH03-RUN001.json), test merge `fa800cf2b0564913f10c0e5e98e8d8f8bca994d0`, Linux CPython 3.13.5, five repetitions. Synthetic population of 10,000 objects, 20,000 links and 10 iterations. Identical integer update kernel for B/B2/C; exact output equivalence checked. The wheel and SDK were verified, but the population implementation and ctypes bridge are experimental, not public tllib entity APIs.

| Variant | Resident median (ms) | Prepared-input E2E median (ms) | Execution + snapshot native calls |
| --- | ---: | ---: | ---: |
| A Pure Python | 15.864146 | 15.388276 | 0 |
| B Native state, Python per object | 32.228575 | 31.867265 | 100011 |
| B2 Native state, Python per iteration | 0.112069 | 0.147122 | 11 |
| C Native state and activity orchestration | 0.110517 | 0.140742 | 2 |

C is 143.54x faster than A and 291.62x faster than B in resident mode; prepared-input E2E gain vs A is 109.34x. B is slower than A despite using C++. B2 and C have similar medians and overlapping observed ranges: no evidence that maximal batching is necessary. These ratios include ctypes boundary costs, Python loops and compiler optimization opportunities; they are not predicted nanobind speedups. E2E includes setup and teardown, not conversion of the prepared inputs. Output representations differ (list versus ndarray) but values agree. Single host, no peak memory measurement. No scientific coverage or general product speed guarantee.

### Implementation rules for upcoming milestones

- Keep canonical internal TL identities, associations, revisions and state in the native engine. Python wrappers should reference native ownership safely; never maintain a second authoritative state. External resources may retain their own data and ownership through explicit ports.
- Execute native-to-native interactions directly in C++; Python is a configuration, control and observation surface, not a mandatory dispatcher between Maître, Disciple and Communauté. A Python provider is invoked only where the actual resource/contract requires it.
- Provide both individual manipulation and meaningful coarse-grained operations as contracts allow. Do not force a whole system lifetime into one call, impose synchronous cohorts or generations, or suppress scientific observations, evaluation, regulation, cancellation or required effects to reduce transitions.
- Reuse the existing native Situation/ChangeSet publication boundary for technical state changes where appropriate; scientific qualification and read dependencies remain the caller's responsibility. Do not equate a technical batch commit with a scientific TL activity.
- For new public entity bindings, test identity/lifetime, persistence across commands, native interaction without Python callbacks when none are required, equivalent individual/grouped results under the same admissible conditions, and required intermediate effects. Measure actual nanobind dispatch, full data transfer and memory before claiming product gains. These are design/test requirements, not assertions of already implemented scientific features.

## Low-level engineering follow-through

- The provider and feature dispatch paths transfer validated successful responses by move. Feature output validation now checks cancellation/deadline after the external safe point, without publishing false success.
- The internal state index and per-instance revision history use immutable AVL path copying. Tests exercise sorted and shuffled insertions, replacement, sharing, old snapshots, historical resolution and concurrent atomic publication. This improves update complexity without a claim about measured memory or speed; historical lookup is logarithmic rather than vector indexing.
- A publication-local PMR scratch arena handles duplicate-key detection; it never owns long-lived records. The atomic shared snapshot removes the writer mutex from readers, not necessarily every internal synchronization. Writers retain their serial publication guarantee.
- Use checked element access for nonzero origins and strided buffers; keep borrowed views within their owner's lifetime. Future retained Python references require explicit ownership/identity and lifetime tests. Python buffer export validates shape, byte length and direct storage, but does not yet provide a durable native tensor owner.
- Optional Release IPO: `cmake -S . -B build/ipo -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DTLLIB_ENABLE_IPO=ON`. CI qualifies native Linux IPO separately; default SDK/wheels remain portable and unchanged. An IPO SDK is toolchain-specific and not the default distribution.
- Optional Linux native ThreadSanitizer: configure with `-DTLLIB_ENABLE_TSAN=ON -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON`, build and run CTest. The native-core workflow runs native TSan on relevant pull requests and exposes a manual thread_sanitizer input. ASan/UBSan remain mandatory. No claim of TSan qualification until a run passes.
- Prefer contiguous layouts and auto-vectorizable kernels where actual numerical operators warrant them. No global fast-math, host-only march flags, mandatory ISA, or hidden thread pool. Explicit executor remains caller-owned. SIMD specialization, broader parallel execution and PGO require representative workloads and numerical/concurrency correctness tests; no speculative kernel or training workload is installed in M00.

Historical evidence is also reachable at the public source commit [97a1c437a853](https://github.com/Tradition-Learning-Community/tllib/blob/97a1c437a8532882c2a6e4b2c04d8704418a8b0e/benchmarks/notebooks/README.md); the living experimental catalogue is maintained in the private archive, not as a product dependency.
