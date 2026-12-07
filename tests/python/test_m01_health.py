"""Source arithmetic fixtures for EVALUATION-016, against the native facade."""

import unittest
import tllib


class HealthExpressionTests(unittest.TestCase):
    def test_exact_named_terms(self):
        self.assertEqual(
            tllib.system_health(1.0, 2.0, 3.0, 4.0, 5.0, 2.0, 3.0, 4.0, 5.0, 6.0), 70.0
        )
        for i in range(5):
            weights = [0.0] * 5
            weights[i] = float(i + 1)
            self.assertEqual(
                tllib.system_health(1.0, 2.0, 3.0, 4.0, 5.0, *weights), float((i + 1) ** 2)
            )

    def test_missing_operand(self):
        with self.assertRaises(tllib.ValidationError) as error:
            tllib.system_health(1.0, 2.0, 3.0, 4.0, 5.0, 2.0, 3.0, 4.0, 5.0, None)
        self.assertEqual(error.exception.code, "HealthMetricOperandRequired")
        self.assertEqual(error.exception.feature_id, "TLC-FC-18-EVALUATION-016")

    def test_no_implicit_numeric_conversion(self):
        with self.assertRaises(TypeError):
            tllib.system_health(1, 2.0, 3.0, 4.0, 5.0, 2.0, 3.0, 4.0, 5.0, 6.0)

    def test_cpp_python_parity(self):
        import os
        import subprocess

        executable = os.environ.get("TLLIB_M01_HEALTH_CLI")
        if not executable:
            self.skipTest("native CLI is supplied by the CMake parity test")

        def cpp(case):
            return subprocess.check_output([executable, case], text=True).strip().split("\t")

        nominal = tllib.system_health(1.0, 2.0, 3.0, 4.0, 5.0, 2.0, 3.0, 4.0, 5.0, 6.0)
        self.assertEqual(cpp("nominal"), ["OK", format(nominal, "g")])
        with self.assertRaises(tllib.ValidationError) as error:
            tllib.system_health(1.0, 2.0, 3.0, 4.0, 5.0, 2.0, 3.0, 4.0, 5.0, None)
        self.assertEqual(
            cpp("missing"),
            [
                "ERROR",
                error.exception.code,
                error.exception.feature_id,
                error.exception.specs_provenance,
            ],
        )
