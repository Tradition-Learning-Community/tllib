# TLC experimental notebooks

- [BENCH01 — Architecture native](TLC-BENCH01-Architecture-native-tllib.ipynb) (revision 2): [Open in Colab](https://colab.research.google.com/github/Tradition-Learning-Community/tllib/blob/integration/milestone-00-native-engine/benchmarks/notebooks/TLC-BENCH01-Architecture-native-tllib.ipynb).
- [Companion verified development artifacts (Drive)](https://drive.google.com/file/d/166WAAJHWVyjy2WMTz9tX4YwPBmRv6Ygc/view), SHA-256 `c90b8acf2d14fca11c6be3bcca35b26a7d11684ace7841ecd462c56902e0ed28`. Download into the notebook working directory. No binaries committed to Git.
- CPython 3.12 for the installed tllib wheel; C++ compiler optional for experimental native kernels. Execute on a copy; no published results or scientific coverage inferred.
- The principal comparison is conventional Python/NumPy versus tllib orchestration with the same NumPy resources (BENCH-07). Native kernels outside the wheel are explicitly experimental.
- The notebook pins the tested product commit c4aa83772d5a53b9df2bb3bd4f1e5c673b83f253; it is not part of the production API and does not change the scientific snapshot.
