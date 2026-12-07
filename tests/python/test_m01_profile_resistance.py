"""Local arithmetic adapters on caller-validated operands, not live TL entities."""
from array import array
import math
import unittest
import tllib


class LocalProfileResistanceTests(unittest.TestCase):
    def test_profile_metrics(self):
        a = array("d", [3., 4.] + [0.] * 10)
        b = array("d", [4., 3.] + [0.] * 10)
        d, c = tllib.cohort_metrics(a, b)
        self.assertAlmostEqual(d, math.sqrt(2.), places=14)
        self.assertAlmostEqual(c, 24. / 25., places=14)
        self.assertEqual(tllib.cohort_metrics(b, a)[0], d)
        self.assertEqual(list(a), [3., 4.] + [0.] * 10)

    def test_profile_errors(self):
        a = array("d", [1.] * 12)
        for b, code in ((array("d", [0.] * 12), "ZeroCosineNorm"),
                        (array("d", [1.] * 11), "InvalidTraitCoordinateCount"),
                        (array("f", [1.] * 12), "UNSUPPORTED_DTYPE"),
                        (memoryview(array("d", [1.] * 24))[::2], "NON_CONTIGUOUS_BUFFER")):
            with self.subTest(code=code), self.assertRaises(tllib.ValidationError) as err:
                tllib.cohort_metrics(a, b)
            self.assertEqual(err.exception.code, code)

    def test_resistance(self):
        self.assertEqual(tllib.resistance_total(1., 2., 3., 4.), 10.)
        with self.assertRaises(tllib.ValidationError) as err:
            tllib.resistance_total(1., 2., 3., None)
        self.assertEqual(err.exception.code, "ResistanceOperandUnavailable")
        with self.assertRaises(TypeError):
            tllib.resistance_total(1, 2., 3., 4.)
