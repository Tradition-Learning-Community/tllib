"""Numerical Dynamics: verified packages, fixed 12-coordinate inputs, independent local operations."""

import os
import argparse
import hashlib
import json
import math
import pathlib
import platform
import random
import statistics
import subprocess
import sys
import tarfile
import tempfile
import time
import zipfile
from datetime import datetime, timezone

for k in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[k] = "1"
import numpy as np  # noqa: E402 (configure native libraries before import)

ROOT = pathlib.Path(__file__).resolve().parent
HEAD = "21c7bc43bff4202765bb16115dcb3ef9653aea76"
COMMIT = "68c783ab6ff263cff7cef04185bb328bc0a732c8"
SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
CATALOG = "97162403570e220861b6583c6d3c851a8e1d7fe387dd9792a0264c27daae4b54"
SDK_SHA = "cd4cb942a7cd726d78f0b8778606cfbef38024a61327ab75c290d1aa8fba6664"
WHEEL_SHA = "165d6b60f8a6718747e41daa855ca6f2cc5e93cb8c52bcbdba2915ae0c94c7a3"


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def unpack(path, target, sha, key, commit):
    assert digest(path) == sha
    target.mkdir()
    zipfile.ZipFile(path).extractall(target)
    m = json.loads((target / "provenance.json").read_text())
    p = target / m[key]
    assert (m["commit"], m["specs_commit"], m["catalog_sha256"]) == (
        commit,
        SNAPSHOT,
        CATALOG,
    ) and digest(p) == m["sha256"]
    return m, p


def make(n):
    rng = np.random.default_rng(42)
    x = rng.uniform(0.05, 1.0, (n, 48))
    x[:, :24] = rng.normal(size=(n, 24))
    x[:, 29:34] /= x[:, 29:34].sum(axis=1)[:, None]
    x[:, 46:48] = rng.integers(1, 1000, (n, 2))
    x[::17, 38] = 0.6
    x[::19, 39] = 0.75
    x[::23, 46] = x[::23, 47]
    return x


def reference(x):
    a, b = x[:, :12], x[:, 12:24]
    rate = x[:, 46] / x[:, 47]
    return np.column_stack(
        (
            np.linalg.norm(a - b, axis=1),
            np.sum(a * b, axis=1) / (np.linalg.norm(a, axis=1) * np.linalg.norm(b, axis=1)),
            np.sum(x[:, 24:29] * x[:, 29:34], axis=1),
            x[:, 34:38].sum(axis=1),
            x[:, 38] > 0.6,
            x[:, 39] > 0.75,
            x[:, 40:43].min(axis=1),
            x[:, 43:46].mean(axis=1),
            rate,
            np.sign(rate - 1),
        )
    )


def pure(x):
    out = []
    for row in x.tolist():
        a, b = row[:12], row[12:24]
        rate = row[46] / row[47]
        out.append(
            (
                math.dist(a, b),
                sum(u * v for u, v in zip(a, b)) / (math.hypot(*a) * math.hypot(*b)),
                sum(u * v for u, v in zip(row[24:29], row[29:34])),
                sum(row[34:38]),
                row[38] > 0.6,
                row[39] > 0.75,
                min(row[40:43]),
                sum(row[43:46]) / 3,
                rate,
                (rate > 1) - (rate < 1),
            )
        )
    return np.asarray(out, dtype="d")


def product(x, t):
    out = np.empty((len(x), 10))
    reg = {"decline": -1, "fragile_stability": 0, "expansion": 1}
    for i, row in enumerate(x):
        a, b = t.cohort_metrics(row[:12], row[12:24])
        rate = t.reproduction_rate(int(row[46]), int(row[47]))
        out[i] = (
            a,
            b,
            t.system_health(*row[24:34]),
            t.resistance_total(*row[34:38]),
            t.assess_fairness_017(row[38]),
            t.evaluate_robustness_034(row[39]),
            t.fidelity_artifact_reference(row[40:43].tolist(), [True] * 3),
            t.fidelity_elder_average(row[43:46].tolist()),
            rate,
            reg[t.reproduction_regime(rate)],
        )
    return out


def stress(t):
    result = []

    def check(name, f, expected=None, code=None):
        try:
            v = f()
            passed = code is None and (
                expected is None or np.allclose(v, expected, rtol=2e-14, atol=0)
            )
            result.append(
                dict(case=name, actual=str(v), expected=str(expected), passed=bool(passed))
            )
        except Exception as e:
            result.append(
                dict(
                    case=name,
                    actual=str(e),
                    code=getattr(e, "code", None),
                    expected=code,
                    passed=code is not None and getattr(e, "code", None) == code,
                )
            )

    a = np.arange(1.0, 13.0)
    b = a[::-1].copy()
    z = np.zeros(12)
    for exponent in [-300, -200, -100, 0, 100, 200, 300]:
        aa = a * 10.0**exponent
        bb = b * 10.0**exponent
        expected = (
            math.dist(aa, bb),
            sum(float(u) / math.hypot(*aa) * (float(v) / math.hypot(*bb)) for u, v in zip(aa, bb)),
        )
        check(f"cohort_scale_1e{exponent}", lambda: t.cohort_metrics(aa, bb), expected)
    check("zero_norm", lambda: t.cohort_metrics(a, z), code="ZeroCosineNorm")
    check(
        "strided_view",
        lambda: t.cohort_metrics(np.arange(24.0)[::2], a),
        code="NON_CONTIGUOUS_BUFFER",
    )
    check("negative_stride", lambda: t.cohort_metrics(a[::-1], a), code="NON_CONTIGUOUS_BUFFER")
    check(
        "wrong_count", lambda: t.cohort_metrics(a[:11], a[:11]), code="InvalidTraitCoordinateCount"
    )
    check(
        "missing_health",
        lambda: t.system_health(*([1.0] * 9 + [None])),
        code="HealthMetricOperandRequired",
    )
    check(
        "missing_resistance",
        lambda: t.resistance_total(1.0, 2.0, 3.0, None),
        code="ResistanceOperandUnavailable",
    )
    check("zero_transmitters", lambda: t.reproduction_rate(1, 0), code="ZeroTransmitterPopulation")
    for v in [np.nextafter(0.6, 0), 0.6, np.nextafter(0.6, 1)]:
        check(f"fairness_{v:.17g}", lambda: t.assess_fairness_017(v), v > 0.6)
    for v in [np.nextafter(0.75, 0), 0.75, np.nextafter(0.75, 1)]:
        check(f"robustness_{v:.17g}", lambda: t.evaluate_robustness_034(v), v > 0.75)
    return result


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--sdk-zip", type=pathlib.Path, required=True)
    p.add_argument("--wheel-zip", type=pathlib.Path, required=True)
    p.add_argument("--output", type=pathlib.Path, required=True)
    p.add_argument("--repetitions", type=int, default=5)
    p.add_argument("--head", default=HEAD)
    p.add_argument("--run-id", default="RUN001-REPLAY")
    p.add_argument("--commit", default=COMMIT)
    p.add_argument("--sdk-sha256", default=SDK_SHA)
    p.add_argument("--wheel-sha256", default=WHEEL_SHA)
    a = p.parse_args()
    assert not a.output.exists()
    aff = sorted(os.sched_getaffinity(0))
    os.sched_setaffinity(0, {aff[0]})
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        sm, sdk = unpack(a.sdk_zip, tmp / "sdkzip", a.sdk_sha256, "archive", a.commit)
        wm, wheel = unpack(a.wheel_zip, tmp / "wheelzip", a.wheel_sha256, "wheel", a.commit)
        prefix = tmp / "sdk"
        prefix.mkdir()
        tarfile.open(sdk).extractall(prefix, filter="data")
        installed = tmp / "wheel"
        subprocess.run(
            [
                sys.executable,
                "-m",
                "pip",
                "install",
                "--no-index",
                "--no-deps",
                "--target",
                str(installed),
                str(wheel),
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        sys.path.insert(0, str(installed))
        import tllib as t

        assert pathlib.Path(t.__file__).is_relative_to(installed)
        bi = t.native_build_info()
        assert (bi.specs_commit, bi.catalog_sha256) == (SNAPSHOT, CATALOG)
        flags = ["-std=c++20", "-O3", "-Wall", "-Wextra", "-Werror"]
        binary = tmp / "numeric"
        subprocess.run(
            [
                "g++",
                *flags,
                "-I" + str(prefix / "include"),
                str(ROOT / "numerical_dynamics.cpp"),
                str(prefix / "lib/libtllib_native.a"),
                "-o",
                str(binary),
            ],
            check=True,
        )
        meta = dict(
            benchmark="TLC-BENCH05 Numerical Dynamics",
            run_id=a.run_id,
            date_utc=datetime.now(timezone.utc).isoformat(),
            head=a.head,
            commit=a.commit,
            sdk=sm,
            wheel=wm,
            sdk_zip_sha256=a.sdk_sha256,
            wheel_zip_sha256=a.wheel_sha256,
            source_sha256=digest(ROOT / "numerical_dynamics.cpp"),
            runner_sha256=digest(ROOT / "run.py"),
            python=platform.python_version(),
            numpy=np.__version__,
            platform=platform.platform(),
            compiler=subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
            flags=flags,
            cpu=next(
                line.split(":", 1)[1].strip()
                for line in pathlib.Path("/proc/cpuinfo").read_text().splitlines()
                if line.startswith("model name")
            ),
            pinned_cpu=aff[0],
            seed=42,
            repetitions=a.repetitions,
        )
        raw = []
        stress_results = stress(t)
        print("Stress", sum(v["passed"] for v in stress_results), len(stress_results), flush=True)
        for n in [1000, 10000, 100000]:
            x = make(n)
            ref = reference(x)
            inp = tmp / "in.bin"
            outp = tmp / "out.bin"
            x.tofile(inp)

            def run(mode):
                if mode in ("cpp_direct", "tllib_cpp"):
                    ms = float(
                        subprocess.check_output(
                            [
                                str(binary),
                                str(inp),
                                str(n),
                                "native" if mode == "tllib_cpp" else "direct",
                                str(outp),
                            ]
                        )
                    )
                    out = np.fromfile(outp).reshape(n, 10)
                else:
                    fn = {
                        "python": pure,
                        "numpy": reference,
                        "tllib_python": lambda x: product(x, t),
                    }[mode]
                    start = time.perf_counter()
                    out = fn(x)
                    ms = (time.perf_counter() - start) * 1000
                err = np.abs(out - ref)
                assert np.allclose(out, ref, rtol=2e-13, atol=2e-13) and np.array_equal(
                    out[:, [4, 5, 9]], ref[:, [4, 5, 9]]
                ), (mode, n, err.max())
                return dict(
                    n=n,
                    mode=mode,
                    ms=ms,
                    max_abs_error=float(err.max()),
                    max_error_by_output=err.max(axis=0).tolist(),
                    verified_outputs=int(out.size),
                )

            modes = ["cpp_direct", "tllib_cpp", "python", "numpy", "tllib_python"]
            [run(m) for m in modes]
            order = modes * a.repetitions
            random.Random(42 + n).shuffle(order)
            for m in order:
                raw.append(run(m))
            print(
                n,
                [
                    (
                        m,
                        round(
                            statistics.median(
                                v["ms"] for v in raw if v["n"] == n and v["mode"] == m
                            ),
                            3,
                        ),
                    )
                    for m in modes
                ],
                flush=True,
            )
        # Full matrix inspection vs explicit contiguous materialization; no arithmetic equivalence claimed.
        resource = []
        x = make(100000)
        views = {
            "C": x,
            "F": np.asfortranarray(x),
            "strided": x[:, ::2],
            "negative": x[::-1],
            "readonly": x.view(),
        }
        views["readonly"].flags.writeable = False
        for name, v in views.items():
            try:
                t0 = time.perf_counter()
                info = t.inspect_buffer(v)
                resource.append(
                    dict(
                        layout=name,
                        accepted=True,
                        info=str(info),
                        ms=(time.perf_counter() - t0) * 1000,
                    )
                )
            except Exception as e:
                times = []
                for _ in range(9):
                    start = time.perf_counter()
                    c = np.ascontiguousarray(v)
                    times.append((time.perf_counter() - start) * 1000)
                    assert np.array_equal(v, c)
                    del c
                resource.append(
                    dict(
                        layout=name,
                        accepted=False,
                        code=getattr(e, "code", None),
                        copy_bytes=v.nbytes,
                        copy_ms=times,
                    )
                )
        result = dict(
            meta,
            raw=raw,
            stress=stress_results,
            resources=resource,
            summary=[
                dict(
                    n=n,
                    mode=m,
                    median_ms=statistics.median(
                        v["ms"] for v in raw if v["n"] == n and v["mode"] == m
                    ),
                    min_ms=min(v["ms"] for v in raw if v["n"] == n and v["mode"] == m),
                    max_ms=max(v["ms"] for v in raw if v["n"] == n and v["mode"] == m),
                )
                for n, m in sorted({(v["n"], v["mode"]) for v in raw})
            ],
        )
        a.output.write_text(json.dumps(result, indent=2) + "\n")
        print("Saved", a.output, flush=True)


if __name__ == "__main__":
    main()
