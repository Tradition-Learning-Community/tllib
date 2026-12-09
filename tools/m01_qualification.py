"""Report M01 individual proofs without promoting incomplete feature support.

Input is the existing pipeline's current-commit coverage report and native JUnit.
The immutable specifications remain the authority for acceptance and design cases.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess

from specs_pipeline import junit_evidence, verify_evidence
from historical_dco import dco_status, missing_count, validate_pr_checkout


def load(path):
    return json.loads(path.read_text(encoding="utf-8"))


def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()


def unique(rows, key):
    result = {row[key]: row for row in rows}
    if len(result) != len(rows):
        raise ValueError(f"Duplicate {key}")
    return result


def qualify(root, specs, coverage_path, junit_path, dco_base=None, dco_head=None):
    scope = load(root / "conformance/m01_scope.json")
    lock = load(root / "specs.lock.json")
    coverage = load(coverage_path)
    head = git(root, "rev-parse", "HEAD")
    snapshot = git(specs, "rev-parse", "HEAD")
    if not (
        snapshot == scope["specs_commit"] == lock["commit"] == coverage["specs_commit"]
        and coverage["catalog_sha256"] == lock["catalog_sha256"]
        and coverage["tllib_commit"] == head
        and coverage["test_results_sha256"] == hashlib.sha256(junit_path.read_bytes()).hexdigest()
        and coverage["gate"] == "passed"
    ):
        raise ValueError("Coverage, JUnit, code or locked specs provenance mismatch")
    obligations = unique(scope["obligations"], "feature_id")
    design = unique(scope["design"], "id")
    if len(obligations) != 102 or len(design) != 44:
        raise ValueError("Unexpected M01 scope")
    catalogue = unique(coverage["features"], "feature_id")
    passed, markers = junit_evidence(junit_path)
    all_cases = {}
    for fid, row in obligations.items():
        source = specs / "handoff/features" / fid / "acceptance.json"
        relative = source.relative_to(specs).as_posix()
        if git(specs, "hash-object", relative) != git(specs, "rev-parse", f"HEAD:{relative}"):
            raise ValueError(f"Modified acceptance source: {relative}")
        cases = unique(load(source)["tests"], "test_id")
        entry = catalogue[fid]
        if entry["execution_status"] != row["execution_status"] or set(cases) != set(
            entry["acceptance_ids"]
        ):
            raise ValueError(f"Source/coverage mismatch: {fid}")
        for tid, case in cases.items():
            if tid in all_cases:
                raise ValueError(f"Duplicate acceptance: {tid}")
            all_cases[tid] = dict(
                feature_id=fid,
                issue=row["issue"],
                source=relative,
                category=case["category"],
                expected=case["expect"],
                status="pending",
            )
        verified, rejected = verify_evidence(
            entry["evidence"],
            set(cases),
            passed,
            markers,
            root,
            lock,
            head,
            verify_git_sources=True,
        )
        if rejected:
            raise ValueError(f"Rejected catalogue evidence: {rejected}")
        for proof in verified:
            all_cases[proof["test_id"]].update(status="verified_catalogue", proof=proof)
    if len(all_cases) != 621:
        raise ValueError("Unexpected acceptance count")
    additional, rejected = verify_evidence(
        scope["case_evidence"],
        set(all_cases),
        passed,
        markers,
        root,
        lock,
        head,
        verify_git_sources=True,
    )
    if rejected:
        raise ValueError(f"Rejected individual case evidence: {rejected}")
    for proof in additional:
        row = all_cases[proof["test_id"]]
        if row["status"] == "pending":
            row.update(status="verified_case_only", proof=proof)
    path = "implementation/verification/EPREUVES.md"
    if git(specs, "hash-object", path) != git(specs, "rev-parse", f"HEAD:{path}"):
        raise ValueError("Modified design source")
    definitions = {}
    for line in (specs / path).read_text(encoding="utf-8").splitlines():
        cells = [cell.strip() for cell in line.split("|")]
        if len(cells) > 4 and cells[1] in design:
            if cells[1] in definitions:
                raise ValueError(f"Duplicate design definition: {cells[1]}")
            definitions[cells[1]] = dict(situation=cells[2], expected=cells[3])
    if set(definitions) != set(design):
        raise ValueError("Design scope differs from locked source")
    design_proofs, rejected = verify_evidence(
        scope["design_evidence"],
        set(design),
        passed,
        markers,
        root,
        lock,
        head,
        verify_git_sources=True,
    )
    if rejected:
        raise ValueError(f"Rejected design evidence: {rejected}")
    by_id = unique(design_proofs, "test_id")
    for key, row in design.items():
        row.update(definitions[key], source=path, status="pending")
        if key in by_id:
            row.update(status="verified", proof=by_id[key])
    if (dco_base is None) != (dco_head is None):
        raise ValueError("DCO PR base and head must be supplied together")
    if dco_base is not None:
        validate_pr_checkout(root, dco_base, dco_head)
    dco = dco_status(root, dco_base or scope["base_commit"], dco_head or head)
    complete_features = sum(
        catalogue[fid]["disposition"] in ("structural", "covered") for fid in obligations
    )
    result = dict(
        schema_version="1.0",
        tllib_commit=head,
        specs_commit=snapshot,
        test_results_sha256=coverage["test_results_sha256"],
        features_total=len(obligations),
        features_qualified=complete_features,
        acceptance_total=len(all_cases),
        acceptance_catalogue_verified=sum(
            x["status"] == "verified_catalogue" for x in all_cases.values()
        ),
        acceptance_case_only_verified=sum(
            x["status"] == "verified_case_only" for x in all_cases.values()
        ),
        design_total=len(design),
        design_verified=len(by_id),
        dco_base=dco_base or scope["base_commit"],
        dco_head=dco_head or head,
        dco_missing=missing_count(dco),
        acceptances=[dict(test_id=key, **value) for key, value in sorted(all_cases.items())],
        design=[value for _, value in sorted(design.items())],
        dco=dco,
    )
    result["scientific_gate"] = (
        "passed"
        if complete_features == 102
        and len(by_id) == 44
        and all(x["status"] != "pending" for x in all_cases.values())
        else "incomplete"
    )
    # Trailer presence is not a human attestation verification or a reception decision.
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--specs", type=Path, required=True)
    parser.add_argument("--coverage", type=Path, required=True)
    parser.add_argument("--test-results", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--require-complete", action="store_true")
    parser.add_argument("--dco-base")
    parser.add_argument("--dco-head")
    args = parser.parse_args()
    result = qualify(
        Path(__file__).resolve().parents[1],
        args.specs.resolve(),
        args.coverage,
        args.test_results,
        args.dco_base,
        args.dco_head,
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(
        f"M01: {result['features_qualified']}/102 features; "
        f"{result['acceptance_catalogue_verified']} catalogue proofs + "
        f"{result['acceptance_case_only_verified']} individual native proofs / 621; "
        f"{result['design_verified']}/44 design; DCO missing={result['dco_missing']}; "
        f"gate={result['scientific_gate']}"
    )
    return int(
        args.require_complete
        and (result["scientific_gate"] != "passed" or result["dco_missing"] != 0)
    )


if __name__ == "__main__":
    raise SystemExit(main())
