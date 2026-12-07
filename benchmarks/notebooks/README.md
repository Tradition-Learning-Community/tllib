# TLC experimental notebooks

- [BENCH01 — Architecture native](TLC-BENCH01-Architecture-native-tllib.ipynb) (revision 2): [Open in Colab](https://colab.research.google.com/github/Tradition-Learning-Community/tllib/blob/integration/milestone-00-native-engine/benchmarks/notebooks/TLC-BENCH01-Architecture-native-tllib.ipynb).
- [Companion verified development artifacts (Drive)](https://drive.google.com/file/d/166WAAJHWVyjy2WMTz9tX4YwPBmRv6Ygc/view), SHA-256 `c90b8acf2d14fca11c6be3bcca35b26a7d11684ace7841ecd462c56902e0ed28`. Download into the notebook working directory. No binaries committed to Git.
- CPython 3.12 for the installed tllib wheel; C++ compiler optional for experimental native kernels. Execute on a copy; no published results or scientific coverage inferred.
- The principal comparison is conventional Python/NumPy versus tllib orchestration with the same NumPy resources (BENCH-07). Native kernels outside the wheel are explicitly experimental.
- The notebook pins the tested product commit c4aa83772d5a53b9df2bb3bd4f1e5c673b83f253; it is not part of the production API and does not change the scientific snapshot.

## BENCH02 — Population updates (primary architectural experiment)

[Notebook](TLC-BENCH02.ipynb) · [Raw run 001](results/BENCH02-RUN001.json) · [Engineering lessons](../../docs/v1/PERFORMANCE-GUIDANCE.md).

BENCH01 is retained as exploratory component-level evidence, not a product-wide performance claim. BENCH02 compares equivalent synchronous population updates in pure Python, NumPy and an experimental C++ SDK kernel, then measures the actual installed tllib provider runtime separately. No AI or scientific TL operation is inferred. The notebook expects the Linux CPython 3.13 wheel archive and C++ SDK archive from CI merge commit 43f001767a03913e6b71872a8b4518fdd8a1ea2e, runs 47850044258 and 47850044652; artifact IDs 16074240328 and 16072009099. Obtain them from the GitHub Actions run artifacts or a verified archive; no binaries are committed. Raw results are immutable historical evidence, not a performance threshold.
