# TLC experimental notebooks

- [BENCH01 — Architecture native](TLC-BENCH01-Architecture-native-tllib.ipynb) (revision 2): [Open in Colab](https://colab.research.google.com/github/Tradition-Learning-Community/tllib/blob/integration/milestone-00-native-engine/benchmarks/notebooks/TLC-BENCH01-Architecture-native-tllib.ipynb).
- [Companion verified development artifacts (Drive)](https://drive.google.com/file/d/166WAAJHWVyjy2WMTz9tX4YwPBmRv6Ygc/view), SHA-256 `c90b8acf2d14fca11c6be3bcca35b26a7d11684ace7841ecd462c56902e0ed28`. Download into the notebook working directory. No binaries committed to Git.
- CPython 3.12 for the installed tllib wheel; C++ compiler optional for experimental native kernels. Execute on a copy; no published results or scientific coverage inferred.
- The principal comparison is conventional Python/NumPy versus tllib orchestration with the same NumPy resources (BENCH-07). Native kernels outside the wheel are explicitly experimental.
- The notebook pins the tested product commit c4aa83772d5a53b9df2bb3bd4f1e5c673b83f253; it is not part of the production API and does not change the scientific snapshot.

## BENCH02 — Population updates (primary architectural experiment)

[Notebook](TLC-BENCH02.ipynb) · [Raw run 001](results/BENCH02-RUN001.json) · [Engineering lessons](../../docs/v1/PERFORMANCE-GUIDANCE.md).

BENCH01 is retained as exploratory component-level evidence, not a product-wide performance claim. BENCH02 compares equivalent synchronous population updates in pure Python, NumPy and an experimental C++ SDK kernel, then measures the actual installed tllib provider runtime separately. No AI or scientific TL operation is inferred. The notebook expects the Linux CPython 3.13 wheel archive and C++ SDK archive from CI merge commit 43f001767a03913e6b71872a8b4518fdd8a1ea2e, runs 47850044258 and 47850044652; artifact IDs 16074240328 and 16072009099. Obtain them from the GitHub Actions run artifacts or a verified archive; no binaries are committed. Raw results are immutable historical evidence, not a performance threshold.

## BENCH03 — Native residency and interaction granularity

[Notebook](TLC-BENCH03.ipynb) · [Raw run 001](results/BENCH03-RUN001.json) · [Engineering lessons](../../docs/v1/PERFORMANCE-GUIDANCE.md).

A pure Python reference and three variants of the exact same experimental resident C++ population kernel isolate the effect of per-object, per-iteration and per-activity dispatch. The bridge is ctypes, not the future nanobind entity API; synthetic integer updates are not TL scientific operations. Both resident and prepared-input end-to-end timings include a full output snapshot. The recorded call count is execution plus snapshot only, excluding setup and destruction. Run 001: 24 series, 120 raw observations, exact equality checks and native persistence check; no peak memory measurement. The cells were executed directly in Python after a Jupyter kernel communication failure, with reduced cases.

Reproduction: Linux x86-64, CPython 3.13, NumPy, matplotlib, CMake >=3.27 and C++20 compiler. Download the exact CI archives from test merge commit `fa800cf2b0564913f10c0e5e98e8d8f8bca994d0` and name them as follows beside the notebook:

| File | CI run / artifact ID | Outer ZIP SHA-256 |
| --- | --- | --- |
| BENCH03-cp313-wheel.zip | 47857299640 / 16077251569 | a0d729db11df4f30f3177268694253f074cc60ff1545ab3e38693ab6a30be1ec |
| BENCH03-sdk.zip | 47857299116 / 16077200889 | a598a790f085859a57ff3fc550fa9a1c2586ac46951f03f056acb7d7eb5392b7 |

The notebook verifies both outer and inner digests and shared provenance. Do not substitute a later binary under the same name; use a distinct recorded run if requalifying. CI artifacts are time-limited; the notebook and raw evidence are retained here without binaries or embedded outputs.
