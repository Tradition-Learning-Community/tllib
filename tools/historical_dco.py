"""DCO evidence for actual PR commits; bounded historical attestations (issue #376)."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess

SCOPES = {
    "M00": (
        "16ca1758a2b29cd91d50fc4fb9241c1fe15891e5",
        "cca5b059af04b713be3fd309e4dbc4c57005563b",
        16,
    ),
    "M01": (
        "cca5b059af04b713be3fd309e4dbc4c57005563b",
        "3c280adaa35c32695eb8dea796ec0d3f0e66ded8",
        133,
    ),
}
HISTORICAL_AUTHOR = "SomafGroup <support@somafgroup.com>"
ATTESTOR = "Gilbert BEMWIZ <bemwizigilbert@gmail.com>"
STATEMENT = (
    "I personally certify each listed contribution under Developer Certificate "
    "of Origin 1.1, for submission under Apache-2.0. I have reviewed the listed "
    "contributions and have the right to submit each under DCO clause (a), (b), "
    "or (c), and acknowledge clause (d). This is not a copyright assignment."
)


def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args], encoding="utf-8").strip()


def identity(root, sha):
    raw = git(
        root, "show", "-s", "--format=%an <%ae>%n%(trailers:key=Signed-off-by,valueonly)", sha
    )
    author, _, trailers = raw.partition("\n")
    return author, [line.strip() for line in trailers.splitlines() if line.strip()]


def historical_manifest(root, milestone):
    base, head, expected = SCOPES[milestone]
    commits = []
    for sha in git(root, "rev-list", f"{base}..{head}").splitlines():
        author, trailers = identity(root, sha)
        if author not in trailers:
            if author != HISTORICAL_AUTHOR:
                raise ValueError(f"Unexpected historical author: {sha}: {author}")
            commits.append(sha)
    if len(commits) != expected:
        raise ValueError(f"Historical count mismatch: {milestone}")
    return {
        "schema": 1,
        "milestone": milestone,
        "base": base,
        "head": head,
        "historical_author": HISTORICAL_AUTHOR,
        "attestor": ATTESTOR,
        "statement": STATEMENT,
        "commits": sorted(commits),
    }


def attested_commits(root, head):
    result = {}
    for milestone in SCOPES:
        path = f"governance/dco/{milestone.lower()}.json"
        exists = subprocess.run(
            ["git", "-C", str(root), "cat-file", "-e", f"{head}:{path}"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            check=False,
        )
        if exists.returncode:
            continue
        raw = git(root, "show", f"{head}:{path}")
        manifest = json.loads(raw)
        if manifest != historical_manifest(root, milestone):
            raise ValueError(f"Unexpected or incomplete historical attestation: {path}")
        introduction = git(
            root, "log", "--diff-filter=A", "--format=%H", head, "--", path
        ).splitlines()
        if len(introduction) != 1:
            raise ValueError(f"Ambiguous attestation provenance: {path}")
        cert = introduction[0]
        author, trailers = identity(root, cert)
        if author != ATTESTOR or author not in trailers:
            raise ValueError(f"Attestation must be introduced by its named signatory: {path}")
        if git(root, "show", f"{cert}:{path}") != raw:
            raise ValueError(f"Attestation changed since certification: {path}")
        for sha in manifest["commits"]:
            if sha in result:
                raise ValueError(f"Duplicate attestation: {sha}")
            result[sha] = {"manifest": path, "attestation_commit": cert, "attestor": ATTESTOR}
    return result


def dco_status(root, base, head):
    for sha in (base, head):
        if not re.fullmatch(r"[0-9a-f]{40}", sha):
            raise ValueError("DCO range requires full commit SHA")
        if git(root, "cat-file", "-t", sha) != "commit":
            raise ValueError("DCO range must contain commit objects")
    attestations = attested_commits(root, head)
    result = []
    for sha in git(root, "rev-list", f"{base}..{head}").splitlines():
        author, trailers = identity(root, sha)
        row = {
            "commit": sha,
            "author": author,
            "trailers": trailers,
            "status": "attestation_required",
        }
        if author in trailers:
            row["status"] = "author_trailer_present"
        elif sha in attestations and author == HISTORICAL_AUTHOR:
            row.update(status="historical_attestation_present", **attestations[sha])
        result.append(row)
    return result


def missing_count(rows):
    return sum(row["status"] == "attestation_required" for row in rows)


def validate_pr_checkout(root, base, head):
    # Coverage remains tied to the tested merge, while DCO uses actual PR commits.
    parents = git(root, "rev-list", "--parents", "-n", "1", "HEAD").split()[1:]
    if parents != [base, head]:
        raise ValueError("Tested merge parents do not match actual PR base/head")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", required=True)
    parser.add_argument("--head", required=True)
    parser.add_argument("--check-pr-checkout", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    if args.check_pr_checkout:
        validate_pr_checkout(root, args.base, args.head)
    rows = dco_status(root, args.base, args.head)
    missing = missing_count(rows)
    for row in rows:
        if row["status"] == "attestation_required":
            print(f"MISSING {row['commit']} {row['author']}")
    print(
        f"DCO: {len(rows)} actual commits; missing={missing}; "
        f"historical={sum(row['status'] == 'historical_attestation_present' for row in rows)}"
    )
    return int(missing != 0)


if __name__ == "__main__":
    raise SystemExit(main())
