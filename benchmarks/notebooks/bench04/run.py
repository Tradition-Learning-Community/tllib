"""BENCH04: reproduce against verified Linux CI ZIPs, no source checkout."""

import argparse
import hashlib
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
import zipfile
from datetime import datetime, timezone

ROOT = pathlib.Path(__file__).resolve().parent
HEAD = "21c7bc43bff4202765bb16115dcb3ef9653aea76"
COMMIT = "68c783ab6ff263cff7cef04185bb328bc0a732c8"
SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
CATALOG = "97162403570e220861b6583c6d3c851a8e1d7fe387dd9792a0264c27daae4b54"
SDK_SHA = "cd4cb942a7cd726d78f0b8778606cfbef38024a61327ab75c290d1aa8fba6664"
WHEEL_SHA = "165d6b60f8a6718747e41daa855ca6f2cc5e93cb8c52bcbdba2915ae0c94c7a3"


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def unpack(path, target, expected, key, commit):
    assert digest(path) == expected, "ZIP digest mismatch"
    target.mkdir()
    with zipfile.ZipFile(path) as z:
        z.extractall(target)
    m = json.loads((target / "provenance.json").read_text())
    assert (m["commit"], m["specs_commit"], m["catalog_sha256"]) == (commit, SNAPSHOT, CATALOG)
    p = target / m[key]
    assert digest(p) == m["sha256"]
    return m, p


def summarize(raw):
    out = []
    for n, m, r, e in sorted({(x["n"], x["mode"], x["retain"], x["epochs"]) for x in raw}):
        a = [x for x in raw if (x["n"], x["mode"], x["retain"], x["epochs"]) == (n, m, r, e)]
        costs = [sum(x["epoch_ms"]) * 1000 / x["writes"] for x in a]

        def med(key):
            return statistics.median(x[key] for x in a)

        out.append(
            dict(
                n=n,
                mode=m,
                retain=r,
                epochs=e,
                writes=a[0]["writes"],
                create_ms=med("create_ms"),
                link_ms=med("link_ms"),
                us_per_change=statistics.median(costs),
                min_us=min(costs),
                max_us=max(costs),
                peak_rss_mib=med("peak_rss_kib") / 1024,
                initial_rss_mib=med("initial_rss_kib") / 1024,
                final_epoch_rss_mib=statistics.median(x["epoch_rss_kib"][-1] for x in a) / 1024,
                verify_ms=med("verify_ms"),
                wall_ms=med("wall_ms"),
            )
        )
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for flag in ("sdk-zip", "wheel-zip", "output"):
        p.add_argument("--" + flag, type=pathlib.Path, required=True)
    p.add_argument("--sdk-sha256", default=SDK_SHA)
    p.add_argument("--wheel-sha256", default=WHEEL_SHA)
    p.add_argument("--head", default=HEAD)
    p.add_argument("--run-id", default="RUN001-REPLAY")
    p.add_argument("--commit", default=COMMIT)
    p.add_argument("--repetitions", type=int, default=5)
    p.add_argument("--quick", action="store_true")
    p.add_argument("--resume", action="store_true")
    p.add_argument("--max-observations", type=int, default=0)
    a = p.parse_args()
    assert a.repetitions > 0 and sys.platform == "linux"
    affinity = sorted(os.sched_getaffinity(0))
    os.sched_setaffinity(0, {affinity[0]})
    with tempfile.TemporaryDirectory(prefix="tl-bench04-") as tmp:
        t = pathlib.Path(tmp)
        sm, sdk = unpack(a.sdk_zip, t / "sdkzip", a.sdk_sha256, "archive", a.commit)
        wm, wheel = unpack(a.wheel_zip, t / "wheelzip", a.wheel_sha256, "wheel", a.commit)
        prefix = t / "sdk"
        prefix.mkdir()
        with tarfile.open(sdk) as z:
            z.extractall(prefix, filter="data")
        installed = t / "wheel"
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
        probe = """import sys,json,math
from array import array
sys.path.insert(0,sys.argv[1])
import tllib
x=tllib.native_build_info()
d,c=tllib.cohort_metrics(array('d',[3.,4.]+[0.]*10),array('d',[4.,3.]+[0.]*10))
assert math.isclose(d,math.sqrt(2),abs_tol=1e-14) and math.isclose(c,.96,abs_tol=1e-14)
print(json.dumps(dict(version=x.version,specs_commit=x.specs_commit,catalog_sha256=x.catalog_sha256,feature_count=x.catalog_feature_count,situation_exported=hasattr(tllib,'Situation'),cohort_probe=[d,c])))"""
        wp = json.loads(
            subprocess.check_output([sys.executable, "-I", "-c", probe, str(installed)])
        )
        assert wp["specs_commit"] == SNAPSHOT and wp["catalog_sha256"] == CATALOG
        binary = t / "population"
        flags = ["-std=c++20", "-O3", "-Wall", "-Wextra", "-Werror", "-pthread"]
        subprocess.run(
            [
                "g++",
                *flags,
                "-I" + str(prefix / "include"),
                str(ROOT / "living_population.cpp"),
                str(prefix / "lib/libtllib_native.a"),
                "-o",
                str(binary),
            ],
            check=True,
        )
        cases = [
            (n, m, r, 12)
            for n in ([1000] if a.quick else [1000, 10000, 100000])
            for m in ("batch", "event")
            for r in ("retain", "release")
        ]
        if not a.quick:
            cases += [(10000, m, r, 120) for m in ("batch", "event") for r in ("retain", "release")]

        def run(case):
            n, m, r, e = case
            start = time.perf_counter()
            x = json.loads(
                subprocess.check_output([str(binary), str(n), m, r, str(e)], timeout=180)
            )
            x["wall_ms"] = (time.perf_counter() - start) * 1000
            assert x["checks"] == "passed" and min(x["epoch_rss_kib"]) > 0 and x["peak_rss_kib"] > 0
            return x

        order = cases * a.repetitions
        random.Random(42).shuffle(order)
        meta = dict(
            schema_version=1,
            benchmark="TLC-BENCH04 Living Population",
            run_id=a.run_id,
            date_utc=datetime.now(timezone.utc).isoformat(),
            head=a.head,
            commit=a.commit,
            sdk=sm,
            wheel=wm,
            sdk_zip_sha256=a.sdk_sha256,
            wheel_zip_sha256=a.wheel_sha256,
            source_sha256=digest(ROOT / "living_population.cpp"),
            runner_sha256=digest(ROOT / "run.py"),
            platform=platform.platform(),
            python=platform.python_version(),
            compiler=subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
            flags=flags,
            cpu=next(
                line.split(":", 1)[1].strip()
                for line in pathlib.Path("/proc/cpuinfo").read_text().splitlines()
                if line.startswith("model name")
            ),
            available_cpus=affinity,
            pinned_cpu=affinity[0],
            repetitions=a.repetitions,
            seed=42,
            wheel_probe=wp,
            order=[list(x) for x in order],
            cpu_quota=pathlib.Path("/sys/fs/cgroup/cpu.max").read_text().strip()
            if pathlib.Path("/sys/fs/cgroup/cpu.max").exists()
            else None,
            memory_limit=pathlib.Path("/sys/fs/cgroup/memory.max").read_text().strip()
            if pathlib.Path("/sys/fs/cgroup/memory.max").exists()
            else None,
        )
        raw = []
        if a.resume:
            old = json.loads(a.output.read_text())
            meta["date_utc"] = old["date_utc"]
            assert all(old[k] == v for k, v in meta.items()), "Resume provenance mismatch"
            raw = old["raw"]
            for case, x in zip(order, raw):
                assert (x["n"], x["mode"], x["retain"], x["epochs"]) == (
                    case[0],
                    case[1],
                    case[2] == "retain",
                    case[3],
                )
        else:
            assert not a.output.exists(), "Refusing to overwrite an existing run"
        end = min(len(order), len(raw) + a.max_observations) if a.max_observations else len(order)
        warmed = set()
        for i, case in enumerate(order[len(raw) : end], len(raw) + 1):
            if case not in warmed:
                run(case)
                warmed.add(case)
            raw.append(run(case))
            result = dict(meta, raw=raw, summary=summarize(raw), complete=len(raw) == len(order))
            part = a.output.with_suffix(".partial")
            part.write_text(json.dumps(result, indent=2) + "\n")
            part.replace(a.output)
            if i % 5 == 0 or i == end:
                print(f"{i}/{len(order)} observations passed", flush=True)
        if len(raw) == len(order):
            for row in summarize(raw):
                print(json.dumps(row), flush=True)


if __name__ == "__main__":
    main()
