# V1 — Official platform qualification and future targets (#260)

**Policy updated 2026-12-07.** Windows x86-64 and Linux x86-64 are priority product targets. Qualification is evidence-based; neither OS nor a local compiler is imposed on Python contributors. A platform is promoted only when an
actual build, test run, CMake external-consumer install and native Python
wheel import have passed on its OS/architecture/interpreter. A GitHub
runner is **evidence for its tested image**, not proof of a minimum compiler
version or all future releases. `tllib` is at pre-1.0 foundation stage,
not a scientific V1 release.

| Level now | Environment | C++ / Python | Evidence and limits |
| --- | --- | --- | --- |
| **Tier 1 foundation** | Linux Ubuntu 24.04 x86-64 | runner GCC C++20, CPython 3.11–3.14 (qualification pending beyond 3.12) | Existing native CTest, external CMake consumer, wheel and provider/buffer/parity tests successful in PR #274–#279; exact toolchain emitted by future CI jobs |
| **Priority target; qualification pending** | Windows x86-64 | VS 2022 MSVC, CPython 3.11–3.14 (qualification pending beyond 3.12) | Native build, relocated consumer, bridge and wheel jobs added in #372; promotion requires successful evidence |
| **Candidate only; NOT qualified** | macOS arm64 | AppleClang, CPython 3.12–3.14 | No native tests/wheel proof |
| **Candidate only; NOT qualified** | Linux aarch64, macOS x86-64 | GCC/Clang or AppleClang | No native tests/wheel proof |
| **Experimental, no support** | musl, Windows arm64, GPU, CPython free-threaded, PyPy, abi3t | To be individually qualified | Unsupported |

No tested minimum C++ compiler version is inferred from an `ubuntu-latest`
image. Target minima GCC 13+, Clang 17+, VS 2022 17.8+, AppleClang 15+
are **design candidates** until native/packaging tests qualify them.

Development and tooling reference: CPython 3.12. User wheels target regular CPython 3.11–3.14 on both priority OSes. Metadata admits that bounded range; each individual wheel must pass its own installation and test suite before distribution. The experimental cp312-abi3 variant is built once per OS under 3.12, audited, and installed unchanged under 3.12, 3.13 and 3.14. It is not a release-performance promise. Future Python versions, free-threading and subinterpreters require separate qualification.

**CI scope:** relevant native/packaging changes run Linux x86-64 and Windows x86-64 CTest, installed consumer and version-specific CPython 3.11–3.14 wheels; ASan/UBSan remain on Linux;
pinned specs validation on tooling changes. The wheel matrix covers both priority OSes and four regular CPython versions; native C++ and development bridge checks are not duplicated for every interpreter. Nightly / release expansion belongs to #243/#11 and
cannot claim results not observed.

**Change control:** New tiers require published compilation, CTest,
consumer install, wheel import, callback/lifetime tests, platform
versions, ABI boundaries and release note via ADR-009/#14. Retiring
support requires a dated deprecation and migration guide.
