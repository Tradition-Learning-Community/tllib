"""Installed Python transport for existing native Dynamics carriers."""

import unittest

import tllib
from test_m01_values import ref

PATH = "maths/05-dynamics/dynamics.md"


def entry(obj, rel, role, identity, kind="opaque", classification=None):
    object_id = f"TLC-SO-DYNAMICS-{obj:03}"
    return dict(
        identity=identity,
        role=role,
        source_object=object_id,
        source_relation=f"TLC-SR-DYNAMICS-{rel:03}",
        value=dict(
            semantic_type_id=kind,
            payload=b"x\x00-y",
            source_reference=ref(PATH, object_id),
            encoding="binary",
        ),
        symbol_references=(),
        classification=classification,
    )


def trace(fid):
    base = "registry/domain-finalization/dynamics/"
    contract = f"registry/math-contracts/{fid}/"
    ir = f"ir/{fid}/"
    paths = (
        PATH,
        contract + "contract.yaml",
        ir + "ir.prototype.json",
        f"registry/optimized-ir/dynamics/{fid}/ir.yaml",
        f"registry/algorithms/dynamics/{fid}/algorithm.yaml",
        f"registry/test-plans/{fid}/test-plan.yaml",
        f"registry/oracles/dynamics/{fid}/oracle.yaml",
        base + "decision-required.yaml",
    )
    categories = [[ref(path)] for path in paths]
    categories[7].extend(ref(base + x) for x in ("module-specification.yaml", "patterns.yaml"))
    if fid.endswith("-001"):
        categories[1].extend(
            ref(contract + x)
            for x in (
                "normalized-equations.tex",
                "symbol-table.yaml",
                "issues.yaml",
                "implementation-decisions-required.yaml",
            )
        )
        categories[2].extend(
            ref(ir + x)
            for x in (
                "ir.yaml",
                "nodes.yaml",
                "types.yaml",
                "constraints.yaml",
                "issues.yaml",
                "traceability.yaml",
            )
        )
    return dict(categories=categories)


class DynamicsTransportTests(unittest.TestCase):
    def test_native_factories(self):
        bounds = [
            entry(15, 14, "bound", x, "OpaqueScalar")
            for x in ("SYM-NMIN", "SYM-LAMBDAMIN", "SYM-DELTAMAX", "SYM-MMAX")
        ]
        community = entry(12, 11, "argument", "community", "OpaqueEntityRef")
        master = entry(2, 1, "argument", "master", "OpaqueEntityRef")
        evolution = entry(8, 7, "expression", "8", "OpaqueExpression")
        cases = {
            1: dict(
                community_state=entry(12, 11, "state", "c", "OpaqueCommunityState"),
                bounds=bounds[::-1],
            ),
            2: dict(
                equations=[
                    entry(i, i - 1, "equation", str(i), classification="source-classification")
                    for i in (26, 16, 21, 17, 18, 19, 22, 25)
                ],
                symbols={},
            ),
            3: dict(
                expression=entry(
                    20,
                    19,
                    "expression",
                    "20",
                    "OpaqueStochasticExpression",
                    classification="blocked_locally",
                ),
                symbols={},
            ),
            4: dict(
                external_input=entry(23, 22, "signal", "signal", "OpaqueSignal"),
                kernel=entry(24, 23, "kernel", "kernel", "OpaqueKernel"),
                parameters=[entry(24, 23, "parameter", "M")],
            ),
            5: dict(
                operation=entry(14, 13, "operator", r"I_{\mathcal{M}\to\mathcal{C}}"),
                arguments=[community, master, community],
            ),
            6: dict(components=[entry(2, 1, "component", "TLC-SO-DYNAMICS-002")]),
            7: dict(
                expression=evolution,
                hint=dict(evolution["value"], semantic_type_id="OpaqueTag"),
            ),
        }
        for n, fields in cases.items():
            with self.subTest(feature=n):
                fid = f"TLC-FC-05-DYNAMICS-{n:03}"
                request = dict(fields, trace=trace(fid), execute=False)
                result = tllib.construct_scientific_descriptor(fid, request)
                self.assertEqual(result.fields["feature_id"], fid)
                self.assertTrue(result.fields["unresolved"])
                self.assertTrue(result.fields["canonical"])
                self.assertEqual(
                    result.fields, tllib.construct_scientific_descriptor(fid, request).fields
                )
                if n == 1:
                    self.assertEqual(
                        tuple(x["identity"] for x in result.fields["bounds"]),
                        tuple(x["identity"] for x in bounds),
                    )
                if n == 2:
                    self.assertEqual(
                        result.fields["equations"][0]["source_object"], "TLC-SO-DYNAMICS-026"
                    )
                if n == 3:
                    self.assertEqual(result.fields["expression"]["value"]["payload"], b"x\x00-y")
                if n == 4:
                    self.assertEqual(result.fields["parameters"][0]["identity"], "M")
                if n == 5:
                    self.assertEqual(
                        tuple(x["identity"] for x in result.fields["arguments"]),
                        ("community", "master", "community"),
                    )
                if n == 6:
                    self.assertEqual(len(result.fields["components"]), 1)
                if n == 7:
                    self.assertEqual(result.fields["classification"], "unresolved")
                    self.assertEqual(result.fields["hint"]["payload"], b"x\x00-y")
                with self.assertRaises(tllib.TllibError) as error:
                    tllib.construct_scientific_descriptor(fid, dict(request, execute=True))
                self.assertEqual(error.exception.code, "UNRESOLVED_SCIENTIFIC_SEMANTICS")
