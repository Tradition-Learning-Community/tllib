# TLC-BENCH05 — Numerical Dynamics

RUN001: verified installed M01 SDK and ABI3 wheel. Source 21c7bc43bff4202765bb16115dcb3ef9653aea76; CI merge 68c783ab6ff263cff7cef04185bb328bc0a732c8. No product code modified.

Open the HTML offline, or open the executed notebook in Jupyter. The original packages are not bundled. Download the two CI ZIPs using the artifact links in the notebook, save them alongside the sources as M01-linux-sdk.zip and M01-linux-abi3.zip, then set REPRODUCE=True. The scripts write new evidence files and refuse to overwrite a prior run. Requirements: Linux x86-64, compatible glibc/libstdc++, Python ABI3-compatible 3.12–3.14, NumPy, GCC/C++20, Jupyter/Matplotlib for analysis.

The benchmark measures prepared-input paths; arithmetic baselines are not full contract equivalents. Synthetic fixtures are not scientific TL results. See the notebook for limitations and proposed optimizations.
