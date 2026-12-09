import argparse
import array
import hashlib
import json
import os
import platform
import statistics
import time
import concurrent.futures
import resource
import sys
from dataclasses import replace
from pathlib import Path
import tllib

S = "8d45656a9384c437bc972e0414735e2b689617c2"
F = "TLC-FC-00-MASTER-003"
parser = argparse.ArgumentParser()
parser.add_argument("--output", type=Path, required=True)
parser.add_argument("--provenance", type=Path, required=True)
parser.add_argument("--endurance-cycles", type=int, default=20)
args = parser.parse_args()
out = args.output
assert not out.exists() and args.endurance_cycles > 0
provenance = json.loads(args.provenance.read_text())
assert Path(tllib.__file__).resolve().is_relative_to(Path(provenance["installed"]).resolve())
bi = tllib.native_build_info()
assert (bi.specs_commit, bi.catalog_sha256) == (S, provenance["catalog_sha256"])


def request(cap, owner, payload=b"a\0b"):
    return tllib.ProviderRequest(
        F, cap, "fixture.op", "input", payload, S, "corr", "1.0.0", owner, "output"
    )


def reg(owner, cb, cap, allowed=True, concurrent=True, mode="read", replay="unspecified"):
    return tllib.ProviderRegistration(
        cap,
        "1.0.0",
        "provider." + cap,
        "input",
        "output",
        "technical fixture",
        cb,
        lambda x: len(x) > 0,
        lambda x: len(x) > 0,
        concurrent_safe=concurrent,
        binding=tllib.ResourceBinding(
            owner, allowed, mode == "write", mode=mode, replayability=replay
        ),
    )


def fail(fn, code):
    try:
        fn()
    except tllib.TllibError as e:
        assert e.code == code, (code, e.code)
        return e.code
    raise AssertionError(code)


def echo(*args):
    return "output", args[2]


def digest(*args):
    return "output", hashlib.sha256(args[2]).digest()


owner = tllib.ResourceOwner("data", array.array("d", range(1024)), concurrent_reads=True)
model = tllib.ResourceOwner("opaque", object(), concurrent_reads=True)
registry = tllib.ProviderRegistry(
    [
        reg(owner, echo, "echo"),
        reg(model, digest, "hash"),
        reg(owner, echo, "denied", False),
        reg(owner, echo, "mutate", mode="write"),
        reg(owner, echo, "stream", replay="non_replayable"),
    ]
)
ref = {"source_path": "fixture/source", "object_id": F, "source_commit": S}
opaque = tllib.OpaqueExaminationRequest(
    F,
    ("TLC-SO-MASTER-007", "TLC-SO-MASTER-032", "TLC-SO-MASTER-033"),
    ("TLC-SR-MASTER-006", "TLC-SR-MASTER-030"),
    (),
    {"scientific_sources": (ref,)},
    {"semantic_type_id": "fixture.opaque", "payload": b"a\0b", "source_reference": ref},
)


def examiner(*a):
    assert a[5]["reference_bundle"] and a[5]["external_symbol"]
    return "output", a[2], "unresolved"


examreg = tllib.ProviderRegistry([reg(model, examiner, "examine")])
selection = {
    "capability_id": "examine",
    "resource_id": "opaque",
    "interface_version": "1.0.0",
    "input_contract": "input",
    "output_contract": "output",
}
symbol = {"domain": "community", "reference": ref}
checks = []


def check(name, fn, code):
    checks.append({"case": name, "code": fail(fn, code)})


check("missing", lambda: registry.invoke(request("missing", "data")), "PROVIDER_REQUIRED")
check("denied", lambda: registry.invoke(request("denied", "data")), "RESOURCE_ACCESS_DENIED")
check(
    "mutation", lambda: registry.invoke(request("mutate", "data")), "EXTERNAL_MUTATION_UNSUPPORTED"
)
check("empty", lambda: registry.invoke(request("echo", "data", b"")), "INVALID_PROVIDER_INPUT")
check(
    "stream",
    lambda: registry.inspect_resource_buffer("stream", owner),
    "RESOURCE_STREAM_INSPECTION_DENIED",
)
check(
    "wrong contract",
    lambda: registry.invoke(replace(request("echo", "data"), input_contract="wrong")),
    "PROVIDER_INCOMPATIBLE",
)
stop = tllib.CancellationSource()
stop.request_stop()
check(
    "cancel before",
    lambda: registry.invoke(request("echo", "data"), cancellation=stop),
    "CANCELLED",
)
check("deadline", lambda: registry.invoke(request("echo", "data"), timeout_ms=0), "TIMEOUT")
check(
    "missing symbol",
    lambda: examreg.examine_master_opaque(F, opaque, mode="evaluated", selection=selection),
    "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE",
)
check(
    "wrong references",
    lambda: examreg.examine_master_opaque(F, replace(opaque, scientific_object_refs=())),
    "MASTER_REFERENCE_SET_MISMATCH",
)
assert registry.inspect_resource_buffer("echo", owner).zero_copy
assert examreg.examine_master_opaque(F, opaque).provider_response is None
assert (
    examreg.examine_master_opaque(
        F, opaque, mode="evaluated", selection=selection, symbol=symbol
    ).provider_response.payload
    == b"a\0b"
)
checks += [
    {"case": "buffer zero-copy metadata", "code": "PASS"},
    {"case": "opaque unresolved and evaluated", "code": "PASS"},
]
# Explicitly check safe-point behaviour and recovery after exception.
for kind in ["cancel", "throw", "output"]:
    token = tllib.CancellationSource()

    def fault(*a):
        if kind == "cancel":
            token.request_stop()
        if kind == "throw":
            raise RuntimeError("fixture")
        return ("wrong" if kind == "output" else "output"), a[2]

    rr = tllib.ProviderRegistry([reg(owner, fault, "fault")])
    check(
        kind + " during callback",
        lambda: rr.invoke(request("fault", "data"), cancellation=token),
        "INVALID_PROVIDER_OUTPUT" if kind == "output" else "OUTCOME_INDETERMINATE",
    )
assert registry.invoke(request("echo", "data")).payload == b"a\0b"
rows = []


def measure(name, n, fn, expected):
    for rep in range(5):
        t = time.perf_counter_ns()
        v = fn()
        elapsed = time.perf_counter_ns() - t
        assert v == expected, (name, v, expected)
        rows.append(dict(case=name, n=n, rep=rep, ms=elapsed / 1e6))


for size in [32, 4096, 65536]:
    payload = bytes((i % 251 for i in range(size)))
    q = request("hash", "opaque", payload)
    want = hashlib.sha256(payload).digest()
    n = 3000

    def direct():
        count = 0
        for _ in range(n):
            count += digest(None, None, payload)[1] == want
        return count

    def via():
        count = 0
        for _ in range(n):
            count += registry.invoke(q).payload == want
        return count

    measure("direct hash " + str(size), n, direct, n)
    measure("registry hash " + str(size), n, via, n)
# Integrated traffic, fixed deterministic mix, including negative and opaque routes.
n = 3000
p = b"x" * 4096
q = request("hash", "opaque", p)
want = hashlib.sha256(p).digest()
eq = request("echo", "data", p)


def traffic(n=n, p=p, q=q, want=want, eq=eq):
    counts = [0] * 6
    for i in range(n):
        k = i % 10
        if k < 4:
            assert registry.invoke(q).payload == want
            counts[0] += 1
        elif k < 7:
            assert registry.invoke(eq).payload == p
            counts[1] += 1
        elif k == 7:
            assert registry.inspect_resource_buffer("echo", owner).zero_copy
            counts[2] += 1
        elif k == 8:
            assert examreg.examine_master_opaque(F, opaque).provider_response is None
            counts[3] += 1
        else:
            assert (
                examreg.examine_master_opaque(
                    F, opaque, mode="evaluated", selection=selection, symbol=symbol
                ).provider_response.payload
                == b"a\0b"
            )
            counts[4] += 1
        if i % 100 == 0:
            fail(lambda: registry.invoke(request("denied", "data")), "RESOURCE_ACCESS_DENIED")
            counts[5] += 1
    return counts


measure("mixed runtime", n, traffic, [1200, 900, 300, 300, 300, 30])
# Concurrent Python callers; hashing releases GIL for 64 KiB inputs. Every output checked.
p = bytes(65536)
q = request("hash", "opaque", p)
want = hashlib.sha256(p).digest()
n = 2000
for workers in [1, 2, 4]:

    def threaded():
        def work(k):
            count = 0
            for _ in range(k):
                count += registry.invoke(q).payload == want
            return count

        with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
            return sum(pool.map(work, [n // workers] * workers))

    measure("shared hash threads " + str(workers), n, threaded, n)


# Endurance: fixed repeated traffic, report RSS current rather than only high-water mark.
def rss():
    return int(Path("/proc/self/statm").read_text().split()[1]) * os.sysconf("SC_PAGE_SIZE") / 2**20


end = []
for i in range(args.endurance_cycles):
    t = time.perf_counter()
    assert traffic() == [1200, 900, 300, 300, 300, 30]
    end.append({"cycle": i + 1, "ms": (time.perf_counter() - t) * 1000, "rss_mib": rss()})
result = {
    "source": provenance["source"],
    "ci": provenance["ci"],
    "provenance": provenance,
    "endurance_cycles": args.endurance_cycles,
    "snapshot": S,
    "python": sys.version,
    "platform": platform.platform(),
    "module": str(tllib.__file__),
    "affinity": sorted(os.sched_getaffinity(0)),
    "checks": checks,
    "rows": rows,
    "endurance": end,
    "peak_rss_mib": resource.getrusage(resource.RUSAGE_SELF).ru_maxrss / 1024,
}
out.write_text(json.dumps(result, indent=2))
print("checks", len(checks), "observations", len(rows))
for name in dict.fromkeys(r["case"] for r in rows):
    print(name, round(statistics.median(r["ms"] for r in rows if r["case"] == name), 3))
print("endurance", end[0], end[-1])
