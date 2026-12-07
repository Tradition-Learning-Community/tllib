"""Technical measurements on an installed milestone-00 wheel; no TL science."""

import argparse
import array
import gc
import json
import os
import platform
import statistics
import subprocess
import sys
import time


def distribution(raw):
    return {"raw": raw, "median": statistics.median(raw), "min": min(raw), "max": max(raw)}


def measure(fn, iterations, repeats=9, warmup=1000):
    for _ in range(min(warmup, iterations)):
        fn()
    raw = []
    for _ in range(repeats):
        start = time.perf_counter_ns()
        for _ in range(iterations):
            fn()
        raw.append((time.perf_counter_ns() - start) / iterations)
    return {
        "unit": "ns/op",
        "iterations": iterations,
        "warmup": min(warmup, iterations),
        **distribution(raw),
    }


def import_cost(statement, repeats=9):
    # A fresh interpreter per sample; process startup is outside the timed region.
    code = f"import time; t=time.perf_counter_ns(); {statement}; print(time.perf_counter_ns()-t)"
    subprocess.check_output([sys.executable, "-I", "-c", code], text=True)
    raw = []
    for _ in range(repeats):
        raw.append(int(subprocess.check_output([sys.executable, "-I", "-c", code], text=True)))
    return {"unit": "ns/import", "iterations": 1, "warmup_processes": 1, **distribution(raw)}


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--commit", required=True, help="SHA from tested wheel provenance.json")
    p.add_argument("--snapshot", required=True)
    p.add_argument("--catalog-sha256", required=True)
    args = p.parse_args()
    if sys.version_info[:2] != (3, 12) or platform.python_implementation() != "CPython":
        raise SystemExit("CPython 3.12 required by this wheel")
    import tllib
    from tllib import _native

    info = tllib.native_build_info()
    assert info.specs_commit == args.snapshot and info.catalog_sha256 == args.catalog_sha256
    assert info.version == tllib.__version__ == _native.native_version()
    buf = array.array("d", [1.25]) * 131072
    assert buf.itemsize == 8
    copied = array.array("d", buf)
    assert copied == buf and copied.buffer_info()[0] != buf.buffer_info()[0]
    observed = tllib.inspect_buffer(buf)
    assert observed.zero_copy and observed.nbytes == 1048576

    def callback(feature, operation, payload, correlation, specs):
        return "test.output", b"out\x00"

    req = tllib.ProviderRequest(
        feature_id="TLC-FC-00-MASTER-005",
        capability_id="test.cap",
        operation_id="test.operation",
        input_contract="test.input",
        payload=b"in\x00",
        specs_fingerprint=info.specs_commit,
        correlation_id="trace-1",
        interface_version="1.0.0",
    )
    entry = tllib.ProviderRegistration(
        capability_id="test.cap",
        interface_version="1.0.0",
        provider_id="test.provider",
        input_contract="test.input",
        output_contract="test.output",
        provenance="technical measurement only",
        callback=callback,
        validate_input=lambda v: v == b"in\x00",
        validate_output=lambda v: v == b"out\x00",
    )
    registry = tllib.ProviderRegistry([entry])

    def direct_callback():
        return callback(
            req.feature_id,
            req.operation_id,
            req.payload,
            req.correlation_id,
            req.specs_fingerprint,
        )

    assert registry.invoke(req).payload == direct_callback()[1]
    bad = tllib.ProviderRequest(**{**vars(req), "payload": b"bad"})
    try:
        registry.invoke(bad)
    except tllib.TllibError:
        pass
    else:
        raise AssertionError("invalid payload not rejected")
    gc.collect()
    results = {
        "import_tllib": import_cost("import tllib"),
        "python_empty_call": measure(lambda: None, 100000),
        "native_version_private": measure(_native.native_version, 100000),
        "native_build_info_public": measure(tllib.native_build_info, 100000),
        "python_callback_only": measure(direct_callback, 100000),
        "provider_bridge_roundtrip": measure(lambda: registry.invoke(req), 10000),
        "buffer_inspection_1MiB": measure(lambda: tllib.inspect_buffer(buf), 10000),
        "explicit_array_copy_1MiB": measure(lambda: array.array("d", buf), 1000),
    }
    scope = "technical; bridge includes conversion, validation and callback; "
    scope += "copy includes allocation"
    print(
        json.dumps(
            {
                "commit_from_manifest": args.commit,
                "snapshot": info.specs_commit,
                "catalog_sha256": info.catalog_sha256,
                "version": info.version,
                "python": sys.version,
                "platform": platform.platform(),
                "processor": platform.processor(),
                "cpu_count": os.cpu_count(),
                "module": tllib.__file__,
                "dtype": "float64",
                "bytes": 1048576,
                "threads": 1,
                "gc_enabled": gc.isenabled(),
                "repetitions": 9,
                "scope": scope,
                "results": results,
            },
            indent=2,
        )
    )


if __name__ == "__main__":
    main()
