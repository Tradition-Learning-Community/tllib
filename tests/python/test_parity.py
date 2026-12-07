"""C++/Python structural parity: same machine-readable manifest and native results."""
import ast
import contextlib
import importlib.metadata
import io
import re
import sys
import json
import os
from pathlib import Path
import subprocess
import tomllib
import unittest

import tllib
from tllib import (
    DomainId, ExecutionStatus, FeatureId, TllibError, ValidationError,
    ProviderRequiredError, ProviderExecutionError, IncompatibleSpecsError,
    CancelledError, IndeterminateOutcomeError,
    parse_execution_status,
)


def python_outcome(case):
    try:
        if case["kind"] == "feature":
            return "OK\t" + str(FeatureId(case["value"]))
        if case["kind"] == "domain":
            return "OK\t" + str(DomainId(case["value"]))
        if case["kind"] == "execution_status":
            return "OK\t" + parse_execution_status(case["value"]).value
        raise AssertionError("Unknown manifest case")
    except TllibError as error:
        assert isinstance(error, ValidationError)
        assert error.category == "validation"
        assert isinstance(error.context, dict)
        return "ERROR\t" + error.code


class IdentityParity(unittest.TestCase):
    def test_manifest_cpp_python(self):
        executable=os.environ.get("TLLIB_PARITY_EXECUTABLE")
        manifest=os.environ.get("TLLIB_PARITY_MANIFEST")
        if not executable or not manifest:
            self.skipTest("CMake sets both paths when running installed parity CTest")
        manifest_data=json.loads(Path(manifest).read_text(encoding="utf-8"))
        # The source checkout provides only the expected lock and product metadata.
        # Both observed provenances must come from the compiled native library.
        root = Path(__file__).resolve().parents[2]
        lock = json.loads((root / "specs.lock.json").read_text(encoding="utf-8"))
        version = tomllib.loads((root / "pyproject.toml").read_text(encoding="utf-8"))["project"]["version"]
        info = tllib.native_build_info()
        self.assertEqual(manifest_data["schema"], "tllib.foundation.parity.v1")
        self.assertEqual(manifest_data["native_snapshot"], lock["commit"])
        self.assertEqual(manifest_data["catalog_sha256"], lock["catalog_sha256"])
        self.assertEqual(info.specs_commit, lock["commit"])
        self.assertEqual(info.catalog_sha256, lock["catalog_sha256"])
        self.assertEqual(info.version, version)
        self.assertEqual(tllib.__version__, version)
        self.assertGreater(info.catalog_feature_count, 0)
        cpp_provenance = subprocess.run(
            [executable, "--provenance"], check=True, text=True, capture_output=True
        ).stdout.rstrip("\n").split("\t")
        self.assertEqual(cpp_provenance, [
            version, lock["commit"], lock["catalog_sha256"], str(info.catalog_feature_count)
        ])
        cases=manifest_data["cases"]
        symbols=manifest_data["symbols"]
        self.assertEqual(set(symbols),{case["kind"] for case in cases})
        for kind,mapping in symbols.items():
            with self.subTest(mapping=kind):
                self.assertTrue(mapping["native"].startswith("tllib::core::"))
                self.assertTrue(mapping["python"].startswith("tllib."))
                self.assertTrue(hasattr(tllib,mapping["python"].split(".")[1]))
                self.assertIn(mapping["kind"],("structural_identity","structural_status"))
        self.assertGreater(len(cases), 10)
        for case in cases:
            with self.subTest(kind=case["kind"], value=case["value"]):
                cpp=subprocess.run([executable,case["kind"],case["value"]],
                                   check=True, text=True,capture_output=True).stdout.strip()
                py=python_outcome(case)
                self.assertEqual(cpp,case["expected"])
                self.assertEqual(py,cpp)

    def test_version_and_diagnostics(self):
        info = tllib.native_build_info()
        self.assertEqual(tllib.get_version(), info.version)
        self.assertEqual(tllib.__version__, info.version)
        release = re.match(r"^(\d+)\.(\d+)\.(\d+)", info.version)
        self.assertIsNotNone(release)
        self.assertEqual(tllib.VERSION, tuple(map(int, release.groups())))
        try:
            installed = importlib.metadata.version("tllib")
        except importlib.metadata.PackageNotFoundError:
            pass  # A CMake build tree does not have distribution metadata.
        else:
            self.assertEqual(installed, info.version)
        stream = io.StringIO()
        with contextlib.redirect_stdout(stream):
            tllib.show_config()
        report = stream.getvalue()
        for value in (info.version, info.specs_commit, info.catalog_sha256,
                      str(info.catalog_feature_count), "not coverage"):
            self.assertIn(value, report)
        for args, expected in (
            (["--version"], info.version + "\n"),
            (["--info"], report),
        ):
            with self.subTest(args=args):
                cli = subprocess.run(
                    [sys.executable, "-m", "tllib", *args],
                    check=True, capture_output=True, text=True,
                )
                self.assertEqual(cli.stdout, expected)
        invalid = subprocess.run(
            [sys.executable, "-m", "tllib", "--unknown"],
            capture_output=True, text=True,
        )
        self.assertEqual(invalid.returncode, 2)

    def test_scientific_scalar_parity(self):
        root = Path(__file__).resolve().parents[2]
        manifest = json.loads((root / "tests/parity/manifest.json").read_text(encoding="utf-8"))
        cli = os.environ.get("TLLIB_PARITY_EXECUTABLE")
        for case in manifest["scientific_cases"]:
            with self.subTest(case=case):
                args = [float("nan") if x == "nan" else x for x in case["args"]]
                if "error" in case:
                    with self.assertRaises(TllibError) as error:
                        getattr(tllib, case["name"])(*args)
                    self.assertEqual(error.exception.code, case["error"])
                    expected = "ERROR\t" + case["error"]
                else:
                    result = getattr(tllib, case["name"])(*args)
                    self.assertEqual(result, case["expect"])
                    self.assertIs(type(result), type(case["expect"]))
                    if isinstance(result, bool):
                        expected = "OK\t" + str(result).lower()
                    elif isinstance(result, float):
                        expected = "OK\t" + format(result, ".17g")
                    else:
                        expected = "OK\t" + result
                if cli:
                    command = [cli, case["name"]] + [
                        "none" if x is None else str(x) for x in case["args"]
                    ]
                    actual = subprocess.check_output(command, text=True).strip()
                    self.assertEqual(actual, expected)

    def test_manifest_public_surface_inventory(self):
        root = Path(__file__).resolve().parents[2]
        data = json.loads((root / "tests/parity/manifest.json").read_text(encoding="utf-8"))
        seen = set()
        for surface in data["surfaces"]:
            self.assertTrue(surface["native"])
            self.assertIn(surface["mode"], {
                "direct_cpp_python", "native_adapter", "non_normative_helper"
            })
            for key in ("owner", "input", "oracle", "conditions", "tests"):
                self.assertTrue(surface[key])
            for name in surface["python"]:
                self.assertNotIn(name, seen)
                seen.add(name)
                self.assertTrue(hasattr(tllib, name))
            for reference in surface["tests"]:
                filename, cls, method = reference.split("::")
                tree = ast.parse((root / "tests/python" / filename).read_text(encoding="utf-8"))
                self.assertTrue(any(
                    isinstance(node, ast.ClassDef) and node.name == cls
                    and any(isinstance(item, ast.FunctionDef) and item.name == method
                            for item in node.body)
                    for node in tree.body
                ), reference)
        self.assertEqual(seen, set(tllib.__all__))

    def test_public_stubs_match_exported_symbols(self):
        stub_path=Path(tllib.__file__).with_name("__init__.pyi")
        self.assertTrue(stub_path.is_file(),"PEP 561 typing must ship in wheel and CMake build")
        self.assertTrue(stub_path.with_name("py.typed").is_file())
        tree=ast.parse(stub_path.read_text(encoding="utf-8"))
        declared=set()
        for node in tree.body:
            if isinstance(node,(ast.ClassDef,ast.FunctionDef)):
                declared.add(node.name)
            elif isinstance(node,ast.AnnAssign) and isinstance(node.target,ast.Name):
                declared.add(node.target.id)
        for name in tllib.__all__:
            with self.subTest(public=name):
                self.assertTrue(hasattr(tllib,name))
                self.assertIn(name,declared)
        self.assertTrue(issubclass(ProviderRequiredError,TllibError))
        self.assertTrue(issubclass(ProviderExecutionError,TllibError))
        self.assertTrue(issubclass(IncompatibleSpecsError,TllibError))
        self.assertTrue(issubclass(CancelledError,TllibError))
        self.assertTrue(issubclass(IndeterminateOutcomeError,TllibError))

    def test_structural_types_are_immutable_hashable(self):
        feature=FeatureId("TLC-FC-00-MASTER-005")
        self.assertEqual(feature,FeatureId(str(feature)))
        self.assertEqual(len({feature,FeatureId(str(feature))}),1)
        with self.assertRaises((AttributeError,TypeError)):
            feature.value="TLC-FC-00-MASTER-006"
        self.assertEqual(str(DomainId("low-data-architecture")),"low-data-architecture")
        self.assertEqual(parse_execution_status("structural_only"),ExecutionStatus.STRUCTURAL_ONLY)
        with self.assertRaises(ValidationError) as error:
            FeatureId("invalid")
        self.assertEqual(error.exception.code,"INVALID_IDENTIFIER")
        self.assertEqual(error.exception.category,"validation")
        self.assertIsNone(error.exception.feature_id)
        self.assertIsNone(error.exception.specs_provenance)
        self.assertEqual(error.exception.context,{})
        with self.assertRaises(AttributeError):
            error.exception.code="SILENTLY_MUTATED"
        with self.assertRaises(AttributeError):
            error.exception.category="silent"
        with self.assertRaises(AttributeError):
            del error.exception.code



if __name__=="__main__":
    unittest.main()
