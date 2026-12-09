"""Supplementary diagnostics, independently reproduced with pinned installed packages."""

import argparse
import csv
import json
import os
import pathlib
import platform
import random
import statistics
import subprocess
import sys
import tarfile
import tempfile
import time
from datetime import datetime, timezone
from run import (
    CATALOG,
    COMMIT,
    HEAD,
    ROOT,
    SDK_SHA,
    SNAPSHOT,
    WHEEL_SHA,
    digest,
    make,
    np,
    product,
    reference,
    unpack,
)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--sdk-zip", type=pathlib.Path, required=True)
    p.add_argument("--wheel-zip", type=pathlib.Path, required=True)
    p.add_argument("--output", type=pathlib.Path, required=True)
    p.add_argument("--head", default=HEAD)
    p.add_argument("--commit", default=COMMIT)
    p.add_argument("--sdk-sha256", default=SDK_SHA)
    p.add_argument("--wheel-sha256", default=WHEEL_SHA)
    p.add_argument("--run-id", default="RUN001-REPLAY")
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
        b = t.native_build_info()
        assert (b.specs_commit, b.catalog_sha256) == (SNAPSHOT, CATALOG)
        flags = ["-std=c++20", "-O3", "-Wall", "-Wextra", "-Wno-return-type"]
        binary = tmp / "stable"
        subprocess.run(
            [
                "g++",
                *flags,
                "-I" + str(prefix / "include"),
                str(ROOT / "robust_reference.cpp"),
                str(prefix / "lib/libtllib_native.a"),
                "-o",
                str(binary),
            ],
            check=True,
        )
        x = make(100000)
        inp = tmp / "input.bin"
        x.tofile(inp)
        stable = [
            dict(mode=row[0], ms=float(row[1]), max_abs_error=float(row[2]))
            for row in csv.reader(
                subprocess.check_output([str(binary), str(inp), "100000"], text=True).splitlines()
            )
        ]
        # Check and time the public explicit compatibility path, not just the unchecked signature path.
        sig = dict(
            space=dict(
                space="fixture.S",
                basis="fixture.B",
                domain="fixture.D",
                unit="fixture.U",
                convention="fixture.C",
            ),
            shape=(12,),
            scalar_type="float64",
        )
        rsig = dict(sig, shape=())
        wrong = dict(sig, space=dict(sig["space"], basis="fixture.other"))
        wrong_r = dict(rsig, space=dict(rsig["space"], unit="fixture.other"))
        failures = []
        for name, op, code in [
            (
                "cohort_basis",
                lambda: t.cohort_metrics(
                    x[0, :12], x[0, 12:24], left_representation=sig, right_representation=wrong
                ),
                "INVALID_DOMAIN",
            ),
            (
                "resistance_unit",
                lambda: t.resistance_total(
                    *x[0, 34:38], representations=[rsig, rsig, wrong_r, rsig]
                ),
                "ResistanceOperandUnavailable",
            ),
            (
                "artifact_projection",
                lambda: t.fidelity_artifact_reference([1.0], [False]),
                "ProjectionProviderUnavailable",
            ),
            (
                "artifact_norm",
                lambda: t.fidelity_artifact_reference([None], [True]),
                "NormProviderUnavailable",
            ),
            (
                "elder_missing",
                lambda: t.fidelity_elder_average([None]),
                "ElderDistanceProviderUnavailable",
            ),
            ("elder_empty", lambda: t.fidelity_elder_average([]), "EmptyElderCouncil"),
            (
                "continuity_zero",
                lambda: t.continuity_denominator_guard(-0.0),
                "ResetContinuityDenominatorZero",
            ),
        ]:
            try:
                op()
                actual = None
            except Exception as e:
                actual = getattr(e, "code", None)
            failures.append(dict(case=name, expected=code, actual=actual, passed=actual == code))
        assert all(v["passed"] for v in failures), failures
        sub = x[:10000]
        ref = reference(sub)
        raw = []

        def run(checked):
            out = np.empty((len(sub), 3))
            start = time.perf_counter()
            for i, row in enumerate(sub):
                if checked:
                    d, c = t.cohort_metrics(
                        row[:12], row[12:24], left_representation=sig, right_representation=sig
                    )
                    r = t.resistance_total(*row[34:38], representations=[rsig] * 4)
                else:
                    d, c = t.cohort_metrics(row[:12], row[12:24])
                    r = t.resistance_total(*row[34:38])
                out[i] = d, c, r
            ms = (time.perf_counter() - start) * 1000
            assert np.allclose(out, ref[:, [0, 1, 3]], rtol=2e-13, atol=2e-13)
            return ms

        run(True)
        run(False)
        order = [True, False] * 5
        random.Random(42).shuffle(order)
        for checked in order:
            raw.append(dict(checked=checked, ms=run(checked)))
        # Evolving synthetic numerical resource; no inferred relation between the nine operations.
        rng = np.random.default_rng(72)
        base = make(1500)
        direction = rng.normal(size=(len(base), 12))
        epochs = []
        start = time.perf_counter()
        for cycle in range(40):
            theta = 2 * np.pi * cycle / 39
            y = base.copy()
            y[:, 12:24] = np.cos(theta) * base[:, :12] + np.sin(theta) * direction * 0.6
            y[:, 38] = 0.6 + 0.25 * np.sin(theta + np.arange(len(y)) * 0.003)
            y[:, 39] = 0.75 + 0.2 * np.cos(theta + np.arange(len(y)) * 0.004)
            y[:, 46] = np.maximum(
                1, np.rint(y[:, 47] * (1 + 0.45 * np.sin(theta + np.arange(len(y)) * 0.005)))
            )
            out = product(y, t)
            expected = reference(y)
            assert np.allclose(out, expected, rtol=2e-13, atol=2e-13) and np.array_equal(
                out[:, [4, 5, 9]], expected[:, [4, 5, 9]]
            )
            epochs.append(
                dict(
                    cycle=cycle,
                    n=len(y),
                    distance_median=float(np.median(out[:, 0])),
                    cosine_median=float(np.median(out[:, 1])),
                    cosine_q10=float(np.quantile(out[:, 1], 0.1)),
                    cosine_q90=float(np.quantile(out[:, 1], 0.9)),
                    fairness_true_fraction=float(out[:, 4].mean()),
                    robustness_true_fraction=float(out[:, 5].mean()),
                    regimes=[int(np.sum(out[:, 9] == k)) for k in (-1, 0, 1)],
                    max_abs_error=float(np.max(np.abs(out - expected))),
                )
            )
        meta = dict(
            run_id=a.run_id,
            date_utc=datetime.now(timezone.utc).isoformat(),
            head=a.head,
            commit=a.commit,
            specs_commit=SNAPSHOT,
            sdk=sm,
            wheel=wm,
            sdk_zip_sha256=a.sdk_sha256,
            wheel_zip_sha256=a.wheel_sha256,
            platform=platform.platform(),
            pinned_cpu=aff[0],
            python=platform.python_version(),
            numpy=np.__version__,
            compiler=subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
            flags=flags,
            source_sha256={
                name: digest(ROOT / name)
                for name in (
                    "extended_probe.py",
                    "robust_reference.cpp",
                    "numerical_dynamics.cpp",
                    "run.py",
                )
            },
            stable_reference=stable,
            signature_timing=raw,
            negative_checks=failures,
            epochs=epochs,
            epochs_total_ms=(time.perf_counter() - start) * 1000,
        )
        a.output.write_text(json.dumps(meta, indent=2) + "\n")
        print(
            "stable",
            [
                (m, statistics.median(v["ms"] for v in stable if v["mode"] == m))
                for m in sorted({v["mode"] for v in stable})
            ],
        )
        print(
            "signatures",
            [
                (c, statistics.median(v["ms"] for v in raw if v["checked"] == c))
                for c in (False, True)
            ],
        )
        print("negative", len(failures), "epochs", len(epochs), "verified")


if __name__ == "__main__":
    main()
