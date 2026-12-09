"""Verify actual workflow path filters against representative PR changes."""

from __future__ import annotations

import fnmatch
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2]
WORKFLOWS = ROOT / ".github/workflows"


def triggered_by(path: str) -> list[str]:
    matched = []
    for workflow in sorted(WORKFLOWS.glob("*.yml")):
        source = workflow.read_text(encoding="utf-8").split("permissions:", 1)[0]
        patterns = re.findall(r"^\s+- '([^']+)'\s*$", source, flags=re.MULTILINE)
        if any(fnmatch.fnmatch(path, pattern) for pattern in patterns):
            matched.append(workflow.name)
    return matched


class WorkflowScopeTests(unittest.TestCase):
    def test_documentation_change_skips_all_compilation(self) -> None:
        self.assertEqual(triggered_by("docs/v1/new-note.md"), [])

    def test_core_triggers_native_wheel_and_quality(self) -> None:
        self.assertEqual(
            triggered_by("include/tllib/core/result.hpp"),
            ["native-core.yml", "pinned-specs.yml", "python-wheel.yml", "quality.yml"],
        )

    def test_compiled_native_source_triggers_consumers(self) -> None:
        self.assertEqual(
            triggered_by("src/providers/invocation.cpp"),
            ["native-core.yml", "pinned-specs.yml", "python-wheel.yml", "quality.yml"],
        )

    def test_python_triggers_native_bridge_conformance_wheel_and_quality(self) -> None:
        for path in (
            "bindings/python/tllib/__init__.py",
            "bindings/python/native/scientific_records.hpp",
            "tests/python/test_scientific_records.py",
        ):
            with self.subTest(path=path):
                self.assertEqual(
                    triggered_by(path),
                    ["native-core.yml", "pinned-specs.yml", "python-wheel.yml", "quality.yml"],
                )

    def test_specs_pipeline_checks_conformance_and_quality(self) -> None:
        self.assertEqual(
            triggered_by("tools/specs_pipeline.py"),
            ["pinned-specs.yml", "quality.yml"],
        )
        self.assertEqual(triggered_by("generated/specs/feature_index.json"), ["pinned-specs.yml"])

    def test_m01_qualification_changes_trigger_conformance(self) -> None:
        self.assertIn("pinned-specs.yml", triggered_by("tools/m01_qualification.py"))
        source = (WORKFLOWS / "pinned-specs.yml").read_text(encoding="utf-8")
        gate = source.split("name: Enforce M01 reception on the integration pull request", 1)[1]
        gate = gate.split("name: Publish machine-readable", 1)[0]
        self.assertIn("github.event_name == 'pull_request'", gate)
        self.assertIn("steps.scope.outputs.m01 == 'true'", gate)
        self.assertIn("conformance/m01_scope.json", source)
        self.assertNotIn("github.head_ref", source)
        self.assertNotIn("GITHUB_HEAD_REF", source)
        self.assertIn("--require-complete", gate)

    def test_new_native_acceptance_tests_trigger_conformance(self) -> None:
        for path in ("tests/new_numeric_test.cpp", "tests/numeric/test_case.cpp", "tests/numeric/helper.hpp"):
            with self.subTest(path=path):
                self.assertIn("native-core.yml", triggered_by(path))
                self.assertIn("pinned-specs.yml", triggered_by(path))

    def test_snapshot_and_parity_changes_retest_installations(self) -> None:
        self.assertEqual(
            triggered_by("specs.lock.json"),
            ["native-core.yml", "pinned-specs.yml", "python-wheel.yml"],
        )
        self.assertIn("python-wheel.yml", triggered_by("tests/parity/manifest.json"))
        self.assertIn("python-wheel.yml", triggered_by("tests/python/test_new_feature.py"))

    def test_measurement_changes_build_both_packages(self) -> None:
        for path in (
            "benchmarks/milestone00/native_bench.cpp",
            "benchmarks/milestone00/python_bench.py",
            ".github/workflows/milestone-native-measurements.yml",
        ):
            with self.subTest(path=path):
                workflows = triggered_by(path)
                self.assertIn("milestone-native-measurements.yml", workflows)
                self.assertIn("native-core.yml", workflows)
                self.assertIn("python-wheel.yml", workflows)
        self.assertIn("quality.yml", triggered_by("benchmarks/milestone00/python_bench.py"))

    def test_editing_workflow_triggers_its_own_check(self) -> None:
        for name in (
            "binder-spike.yml",
            "milestone-native-measurements.yml",
            "native-core.yml",
            "pinned-specs.yml",
            "python-wheel.yml",
            "quality.yml",
        ):
            with self.subTest(workflow=name):
                self.assertIn(name, triggered_by(f".github/workflows/{name}"))


if __name__ == "__main__":
    unittest.main()
