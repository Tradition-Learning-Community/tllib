# Performance engineering — lessons from M00 experiments

Status: engineering guidance, not a scientific contract or acceptance threshold. Evidence: [BENCH02 RUN001](../../benchmarks/notebooks/results/BENCH02-RUN001.json), Linux CPython 3.13.5, NumPy 2.3.5, five repetitions, tested merge commit `43f001767a03913e6b71872a8b4518fdd8a1ea2e`. BENCH01 remains a complementary exploratory study.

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
