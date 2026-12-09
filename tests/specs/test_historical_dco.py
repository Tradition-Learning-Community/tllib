"""Negative and positive tests for historical DCO transition."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import historical_dco as dco


class HistoricalDcoTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.git("init", "-q")
        self.git("config", "commit.gpgsign", "false")
        self.git("config", "user.name", "Gilbert BEMWIZ")
        self.git("config", "user.email", "bemwizigilbert@gmail.com")
        self.base = self.commit("base", True)
        self.git("config", "user.name", "SomafGroup")
        self.git("config", "user.email", "support@somafgroup.com")
        self.old = self.commit("historic", False)
        self.git("config", "user.name", "Gilbert BEMWIZ")
        self.git("config", "user.email", "bemwizigilbert@gmail.com")
        self.scope = patch.object(dco, "SCOPES", {"M00": (self.base, self.old, 1)})
        self.scope.start()
        self.addCleanup(self.scope.stop)

    def git(self, *args):
        return subprocess.check_output(
            ["git", "-C", str(self.root), *args], encoding="utf-8"
        ).strip()

    def commit(self, message, sign):
        self.git("commit", "--quiet", "--allow-empty", *(["-s"] if sign else []), "-m", message)
        return self.git("rev-parse", "HEAD")

    def certify(self, edit=None, sign=True):
        manifest = dco.historical_manifest(self.root, "M00")
        if edit:
            edit(manifest)
        path = self.root / "governance/dco/m00.json"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(manifest), encoding="utf-8")
        self.git("add", "governance")
        return self.commit("certification", sign)

    def test_no_manifest(self):
        self.assertEqual(dco.missing_count(dco.dco_status(self.root, self.base, self.old)), 1)

    def test_valid_and_new_unsigned(self):
        signed = self.certify()
        rows = dco.dco_status(self.root, self.base, signed)
        self.assertEqual(dco.missing_count(rows), 0)
        self.assertIn("historical_attestation_present", [row["status"] for row in rows])
        self.assertEqual(
            dco.missing_count(dco.dco_status(self.root, self.base, self.commit("new", False))), 1
        )

    def test_omitted_sha(self):
        with self.assertRaises(ValueError):
            dco.dco_status(self.root, self.base, self.certify(lambda m: m["commits"].clear()))

    def test_added_sha(self):
        with self.assertRaises(ValueError):
            dco.dco_status(
                self.root, self.base, self.certify(lambda m: m["commits"].append(self.base))
            )

    def test_wrong_historical_author(self):
        with self.assertRaises(ValueError):
            dco.dco_status(
                self.root, self.base, self.certify(lambda m: m.update(historical_author="other"))
            )

    def test_unsigned_attestor(self):
        with self.assertRaises(ValueError):
            dco.dco_status(self.root, self.base, self.certify(sign=False))

    def test_wrong_attestor(self):
        self.git("config", "user.name", "Other")
        with self.assertRaises(ValueError):
            dco.dco_status(self.root, self.base, self.certify())

    def test_changed_attestation(self):
        self.certify()
        path = self.root / "governance/dco/m00.json"
        path.write_text(json.dumps(json.loads(path.read_text()), indent=2), encoding="utf-8")
        self.git("add", "governance")
        with self.assertRaises(ValueError):
            dco.dco_status(self.root, self.base, self.commit("changed", True))

    def test_synthetic_merge(self):
        head = self.certify()
        self.git("checkout", "--quiet", "--detach", self.base)
        self.git("merge", "--quiet", "--no-ff", "-m", "synthetic", head)
        dco.validate_pr_checkout(self.root, self.base, head)
        self.assertEqual(dco.missing_count(dco.dco_status(self.root, self.base, head)), 0)
        with self.assertRaises(ValueError):
            dco.validate_pr_checkout(self.root, self.old, head)


if __name__ == "__main__":
    unittest.main()
