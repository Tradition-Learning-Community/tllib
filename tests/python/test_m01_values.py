"""Installed Python transport for the existing native symbolic Values consumers."""

import unittest

import tllib

SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
PATH = "maths/09-values/values.md"


def ref(path, object_id=None):
    return dict(
        source_path=path,
        object_id=object_id,
        section=None,
        subsection=None,
        source_commit=SNAPSHOT,
        line_range=None,
    )


def entry(obj, rel, role, identity=None, payload=b"\x00opaque\xff", symbols=()):
    object_id = f"TLC-SO-VALUES-{obj:03}"
    return dict(
        identity=identity or role,
        role=role,
        source_object=object_id,
        source_relation=f"TLC-SR-VALUES-{rel:03}",
        value=dict(
            semantic_type_id="opaque",
            payload=payload,
            source_reference=ref(PATH, object_id),
            encoding=None,
        ),
        symbol_references=symbols,
        classification="source-local-blocker",
    )


def trace(fid):
    base = "registry/domain-finalization/values/"
    paths = (
        PATH,
        f"registry/math-contracts/{fid}/contract.yaml",
        f"registry/ir/{fid}/ir.yaml",
        f"registry/optimized-ir/values/{fid}/ir.yaml",
        f"registry/algorithms/values/{fid}/algorithm.yaml",
        f"registry/test-plans/{fid}/test-plan.yaml",
        f"registry/oracles/values/{fid}/oracle.yaml",
        base + "feature-status.yaml",
    )
    categories = [[ref(path)] for path in paths]
    categories[-1].extend(
        ref(base + name)
        for name in ("module-specification.yaml", "patterns.yaml", "decision-required.yaml")
    )
    return dict(categories=categories)


class ValuesTransportTests(unittest.TestCase):
    def test_native_factories(self):
        principle = entry(41, 40, "claim")
        partial = entry(51, 50, "claim")
        tuple_symbols = ("s", "d", "c", "t", "e")
        cases = {
            1: dict(statements=[entry(38, 37, "axiom", "a")]),
            3: dict(
                equations=[
                    entry(93, 92, "short_term", symbols=("lambda",)),
                    entry(95, 94, "context_orientation"),
                    entry(96, 95, "context_hierarchy"),
                    entry(99, 98, "group_impact"),
                ],
                symbols={"lambda": entry(93, 92, "short_term")["value"]},
            ),
            4: dict(
                equations=[
                    entry(94, 93, "consolidation"),
                    entry(98, 97, "motivation"),
                    entry(101, 100, "collective_feedback"),
                ]
            ),
            5: dict(expression=entry(102, 101, "expression", payload=b"x = y")),
            6: dict(
                equations=[entry(97, 96, "decision"), entry(100, 99, "collective")],
                symbols={},
            ),
            7: dict(
                expression=entry(
                    61,
                    60,
                    "domain_expression",
                    payload=b"U = {(s,d,c,t,e) | predicates}",
                    symbols=tuple_symbols,
                ),
                tuple_symbols=tuple_symbols,
                predicates=[entry(61, 60, role) for role in tuple_symbols],
            ),
            8: dict(before=principle["value"], after=principle["value"], claim=principle),
            9: dict(perturbation=partial["value"], radius=partial["value"], claim=partial),
            10: dict(
                claims=[
                    entry(3, 2, role)
                    for role in ("integration", "context", "motivation", "hierarchy", "invariance")
                ]
            ),
            11: dict(declarations=[entry(17, 16, "measure")]),
            12: dict(
                spaces=[entry(37, 36, "space", "b"), entry(37, 36, "space", "a")],
                edges=[entry(37, 36, "association", "edge", symbols=("b", "a"))],
            ),
            13: dict(
                descriptors=[
                    entry(9, 8, "professional"),
                    entry(43, 42, "decision_weight"),
                    entry(46, 45, "transmission_system"),
                    entry(73, 72, "numeric"),
                ]
            ),
        }
        for n, fields in cases.items():
            with self.subTest(feature=n):
                fid = f"TLC-FC-09-VALUES-{n:03}"
                request = dict(fields, trace=trace(fid), execute=False)
                result = tllib.construct_scientific_descriptor(fid, request)
                self.assertEqual(result.feature_id, fid)
                self.assertEqual(result.fields["feature_id"], fid)
                self.assertTrue(result.fields["unresolved"])
                self.assertEqual(result.fields["provenance"]["categories"][0][0], ref(PATH))
                self.assertTrue(result.fields["canonical"])
                self.assertEqual(
                    result.fields, tllib.construct_scientific_descriptor(fid, request).fields
                )
                with self.assertRaises(TypeError):
                    result.fields["feature_id"] = "other"
                if n == 1:
                    self.assertEqual(
                        result.fields["entries"][0]["value"]["payload"], b"\x00opaque\xff"
                    )
                if n == 3:
                    with self.assertRaises(tllib.TllibError) as error:
                        tllib.construct_scientific_descriptor(fid, dict(request, symbols={}))
                    self.assertEqual(error.exception.code, "VALUES_UNBOUND_SYMBOL")
                if n == 10:
                    self.assertEqual(result.fields["entries"][0]["role"], "invariance")
                if n == 12:
                    self.assertEqual(
                        tuple(x["identity"] for x in result.fields["entries"]), ("b", "a", "edge")
                    )
                with self.assertRaises(tllib.TllibError) as error:
                    tllib.construct_scientific_descriptor(fid, dict(request, execute=True))
                self.assertEqual(error.exception.code, "UNRESOLVED_SCIENTIFIC_SEMANTICS")

    def test_matrix_validation(self):
        matrix = [[0.0, -1.0], [1.0, 0.5]]
        out = tllib.validate_systemic_coherence_matrix_structure(2, matrix)
        self.assertEqual(out.feature_id, "TLC-FC-09-VALUES-018")
        self.assertTrue(out.fields["accepted"])
        self.assertNotIn("scientific_category", out.fields)
        self.assertEqual(out.fields["assumption_id"], "TLC-EA-TLC-FC-09-VALUES-018-001")
        self.assertEqual(
            tuple(item["unresolved_id"] for item in out.fields["unresolved"]),
            ("UNRES-M", "UNRES-ENDPOINTS", "UNRES-CATEGORIES", "UNRES-OUTPUT"),
        )
        self.assertEqual(matrix, [[0.0, -1.0], [1.0, 0.5]])
        self.assertEqual(
            out.fields, tllib.validate_systemic_coherence_matrix_structure(2, matrix).fields
        )
        for order, rows, code in (
            (3, matrix, "VALUES_DECLARED_ORDER_MISMATCH"),
            (2, [[0.0, 0.0], [0.0]], "VALUES_NON_SQUARE_MATRIX"),
            (1, [[1.01]], "VALUES_ENTRY_OUTSIDE_CLOSED_INTERVAL"),
        ):
            with self.subTest(code=code), self.assertRaises(tllib.TllibError) as err:
                tllib.validate_systemic_coherence_matrix_structure(order, rows)
            self.assertEqual(err.exception.code, code)
        with self.assertRaises(tllib.TllibError) as err:
            tllib.construct_scientific_descriptor(
                out.feature_id, dict(declared_order=2, matrix=matrix, execute=True)
            )
        self.assertEqual(err.exception.code, "UNRESOLVED_SCIENTIFIC_SEMANTICS")
