"""Replay BENCH06 with verified installed packages; write a fresh run directory."""

import argparse
import hashlib
import json
import os
import pathlib
import platform
import subprocess
import sys
import tarfile
import zipfile
from datetime import datetime, timezone

P = pathlib.Path
HERE = P(__file__).resolve().parent
HEAD = "21c7bc43bff4202765bb16115dcb3ef9653aea76"
COMMIT = "68c783ab6ff263cff7cef04185bb328bc0a732c8"
SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
CATALOG = "97162403570e220861b6583c6d3c851a8e1d7fe387dd9792a0264c27daae4b54"
SDK_SHA = "cd4cb942a7cd726d78f0b8778606cfbef38024a61327ab75c290d1aa8fba6664"
WHEEL_SHA = "165d6b60f8a6718747e41daa855ca6f2cc5e93cb8c52bcbdba2915ae0c94c7a3"


def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archives", type=P, help="Legacy archive directory")
    parser.add_argument("--sdk-zip", type=P)
    parser.add_argument("--wheel-zip", type=P)
    parser.add_argument("--output", type=P, required=True)
    parser.add_argument("--head", default=HEAD)
    parser.add_argument("--commit", default=COMMIT)
    parser.add_argument("--sdk-sha256", default=SDK_SHA)
    parser.add_argument("--wheel-sha256", default=WHEEL_SHA)
    parser.add_argument("--run-id", default="RUN001-REPLAY")
    parser.add_argument("--endurance-cycles", type=int, default=20)
    args = parser.parse_args()
    if args.archives is not None:
        if args.sdk_zip is not None or args.wheel_zip is not None:
            parser.error("Choose explicit ZIP paths or --archives, not both")
        args.sdk_zip = args.archives / "M01-linux-sdk.zip"
        args.wheel_zip = args.archives / "M01-linux-abi3.zip"
    if args.sdk_zip is None or args.wheel_zip is None or args.endurance_cycles < 1:
        parser.error("Two package ZIPs and positive endurance cycles are required")
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)

    def unpack(path, expected, folder, key):
        if sha(path) != expected:
            raise ValueError(f"Unexpected archive digest: {path}")
        target = output / folder
        target.mkdir()
        with zipfile.ZipFile(path) as z:
            z.extractall(target)
        manifest = json.loads((target / "provenance.json").read_text())
        assert (manifest["commit"], manifest["specs_commit"], manifest["catalog_sha256"]) == (
            args.commit,
            SNAPSHOT,
            CATALOG,
        )
        item = target / manifest[key]
        assert sha(item) == manifest["sha256"]
        return manifest, item

    sm, archive = unpack(args.sdk_zip, args.sdk_sha256, "sdk_zip", "archive")
    wm, wheel = unpack(args.wheel_zip, args.wheel_sha256, "wheel", "wheel")
    sdk = output / "sdk"
    sdk.mkdir()
    with tarfile.open(archive) as t:
        t.extractall(sdk, filter="data")
    install = output / "installed"
    subprocess.run(
        [
            sys.executable,
            "-m",
            "pip",
            "install",
            "--no-deps",
            "--no-index",
            "--target",
            str(install),
            str(wheel),
        ],
        check=True,
    )
    flags = ["-O3", "-std=c++20", "-pthread"]
    metadata = {
        "run_id": args.run_id,
        "date_utc": datetime.now(timezone.utc).isoformat(),
        "source": args.head,
        "ci": args.commit,
        "snapshot": SNAPSHOT,
        "catalog_sha256": CATALOG,
        "sdk": sm,
        "wheel": wm,
        "sdk_zip_sha256": args.sdk_sha256,
        "wheel_zip_sha256": args.wheel_sha256,
        "installed": str(install),
        "python": sys.version,
        "platform": platform.platform(),
        "compiler": subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
        "flags": flags,
        "affinity": sorted(os.sched_getaffinity(0)),
        "endurance_cycles": args.endurance_cycles,
        "source_sha256": {
            name: sha(HERE / name) for name in ("run.py", "reproduce.py", "native.cpp", "probe.cpp")
        },
    }
    provenance = output / "environment.json"
    provenance.write_text(json.dumps(metadata, indent=2) + "\n")
    env = dict(os.environ, PYTHONPATH=str(install))
    subprocess.run(
        [
            sys.executable,
            str(HERE / "run.py"),
            "--output",
            str(output / "results.json"),
            "--provenance",
            str(provenance),
            "--endurance-cycles",
            str(args.endurance_cycles),
        ],
        env=env,
        check=True,
        cwd=output,
    )
    for source, result in [("native.cpp", "native.csv"), ("probe.cpp", "diagnostics.csv")]:
        exe = output / P(source).stem
        subprocess.run(
            [
                "g++",
                *flags,
                "-I" + str(sdk / "include"),
                str(HERE / source),
                str(sdk / "lib/libtllib_native.a"),
                "-o",
                str(exe),
            ],
            check=True,
        )
        with (output / result).open("w") as f:
            subprocess.run([str(exe)], stdout=f, check=True)
    (output / "SHA256SUMS").write_text(
        "".join(
            f"{sha(output / name)}  {name}\n"
            for name in ("environment.json", "results.json", "native.csv", "diagnostics.csv")
        )
    )


if __name__ == "__main__":
    main()
