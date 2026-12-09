"""Local arithmetic adapters on caller-validated operands, not live TL entities."""

from array import array
import math
import unittest
import tllib


class LocalProfileResistanceTests(unittest.TestCase):
    def test_profile_metrics(self):
        a = array("d", [3.0, 4.0] + [0.0] * 10)
        b = array("d", [4.0, 3.0] + [0.0] * 10)
        d, c = tllib.cohort_metrics(a, b)
        self.assertAlmostEqual(d, math.sqrt(2.0), places=14)
        self.assertAlmostEqual(c, 24.0 / 25.0, places=14)
        self.assertEqual(tllib.cohort_metrics(b, a)[0], d)
        self.assertEqual(list(a), [3.0, 4.0] + [0.0] * 10)

    def test_profile_errors(self):
        a = array("d", [1.0] * 12)
        for b, code in (
            (array("d", [0.0] * 12), "ZeroCosineNorm"),
            (array("d", [1.0] * 11), "InvalidTraitCoordinateCount"),
            (array("f", [1.0] * 12), "UNSUPPORTED_DTYPE"),
            (memoryview(array("d", [1.0] * 24))[::2], "NON_CONTIGUOUS_BUFFER"),
        ):
            with self.subTest(code=code), self.assertRaises(tllib.ValidationError) as err:
                tllib.cohort_metrics(a, b)
            self.assertEqual(err.exception.code, code)

    def test_explicit_representation(self):
        a = array("d", [3.0, 4.0] + [0.0] * 10)
        b = array("d", [4.0, 3.0] + [0.0] * 10)
        sig = dict(
            space=dict(space="S", basis="B", domain="D", unit="U", convention="C"),
            shape=(12,),
            scalar_type="float64",
        )
        actual = tllib.cohort_metrics(a, b, left_representation=sig, right_representation=sig)
        self.assertEqual(actual, tllib.cohort_metrics(a, b))
        self.assertAlmostEqual(actual[0], math.sqrt(2.0), places=14)
        self.assertAlmostEqual(actual[1], 24.0 / 25.0, places=14)
        self.assertEqual(
            tllib.cohort_metrics(a, a, left_representation=sig, right_representation=sig),
            (0.0, 1.0),
        )
        incompatible = dict(sig, space=dict(sig["space"], basis="other"))
        with self.assertRaises(tllib.ValidationError) as err:
            tllib.cohort_metrics(
                a,
                array("d", [0.0] * 12),
                left_representation=sig,
                right_representation=incompatible,
            )
        self.assertEqual(err.exception.code, "INVALID_DOMAIN")
        with self.assertRaises(tllib.ValidationError) as err:
            tllib.cohort_metrics(
                a, array("d", [0.0] * 12), left_representation=sig, right_representation=sig
            )
        self.assertEqual(err.exception.code, "ZeroCosineNorm")
        with self.assertRaises(TypeError):
            tllib.cohort_metrics(a, b, left_representation=sig)

    def test_resistance(self):
        self.assertEqual(tllib.resistance_total(1.0, 2.0, 3.0, 4.0), 10.0)
        with self.assertRaises(tllib.ValidationError) as err:
            tllib.resistance_total(1.0, 2.0, 3.0, None)
        self.assertEqual(err.exception.code, "ResistanceOperandUnavailable")
        with self.assertRaises(TypeError):
            tllib.resistance_total(1, 2.0, 3.0, 4.0)

    def test_resistance_checked(self):
        signature = dict(
            space=dict(space="R", basis="B", domain="D", unit="U", convention="C"),
            shape=(),
            scalar_type="float64",
        )
        signatures = [signature] * 4
        self.assertEqual(
            tllib.resistance_total(1.0, 2.0, 3.0, 4.0, representations=signatures), 10.0
        )
        signatures[2] = dict(signature, space=dict(signature["space"], unit="different"))
        with self.assertRaises(tllib.ValidationError) as err:
            tllib.resistance_total(1.0, 2.0, 3.0, 4.0, representations=signatures)
        self.assertEqual(err.exception.code, "ResistanceOperandUnavailable")

    def test_fidelity_and_guards(self):
        self.assertEqual(tllib.fidelity_artifact_reference([3.0, 1.0, 2.0], [True] * 3), 1.0)
        self.assertEqual(tllib.fidelity_elder_average([2.0, 4.0]), 3.0)
        self.assertTrue(tllib.fidelity_artifact_count_guard(1))
        self.assertTrue(tllib.fidelity_elder_count_guard(2))
        self.assertTrue(tllib.continuity_denominator_guard(2.0))
        cases = (
            (lambda: tllib.fidelity_artifact_reference([], []), "EmptyValidatedArtifactSet"),
            (
                lambda: tllib.fidelity_artifact_reference([1.0], [False]),
                "ProjectionProviderUnavailable",
            ),
            (lambda: tllib.fidelity_artifact_reference([None], [True]), "NormProviderUnavailable"),
            (lambda: tllib.fidelity_elder_average([]), "EmptyElderCouncil"),
            (lambda: tllib.fidelity_elder_average([None]), "ElderDistanceProviderUnavailable"),
            (lambda: tllib.fidelity_artifact_count_guard(0), "EmptyValidatedArtifactSet"),
            (lambda: tllib.fidelity_elder_count_guard(0), "EmptyElderCouncil"),
            (lambda: tllib.continuity_denominator_guard(-0.0), "ResetContinuityDenominatorZero"),
        )
        for operation, code in cases:
            with self.subTest(code=code), self.assertRaises(tllib.TllibError) as err:
                operation()
            self.assertEqual(err.exception.code, code)
        with self.assertRaises(TypeError):
            tllib.fidelity_artifact_reference([1.0], [])
        with self.assertRaises(TypeError):
            tllib.fidelity_elder_average([1.0], 0.01)
