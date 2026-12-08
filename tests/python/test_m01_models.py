"""Native model transport: exact source evidence, refusal, and named-key order."""

import os
import unittest

import tllib

from test_m01_values import ref

SOURCE_COMMIT = "68a4d4c728bab655631543b3e1788d4f0da31e8e"


def trace(domain, fid, source, ir):
    base = f"registry/domain-finalization/{domain}/"
    paths = (
        source,
        f"registry/math-contracts/{fid}/contract.yaml",
        ir,
        f"registry/optimized-ir/{domain}/{fid}/ir.yaml",
        f"registry/algorithms/{domain}/{fid}/algorithm.yaml",
        f"registry/test-plans/{fid}/test-plan.yaml",
        f"registry/oracles/{domain}/{fid}/oracle.yaml",
        base + "feature-status.yaml",
    )
    categories = [[ref(path)] for path in paths]
    if domain == "community":
        categories[2].append(ref(f"ir/{fid}/ir.candidate.json"))
        categories[7] = [
            ref(base + "decision-required.yaml"),
            ref(base + "manifest.yaml"),
        ]
    return dict(categories=categories)


def opaque(reference):
    return dict(
        semantic_type_id="OpaqueInput",
        payload=b"opaque\x00\xff",
        source_reference=reference,
        encoding=None,
    )


def unresolved(identifier, reference):
    return dict(
        unresolved_id=identifier,
        classification="source_unresolved",
        source_reference=reference,
        blocking_scope="scientific_execution",
        status="preserved_unresolved",
    )


def reversed_keys(value):
    if isinstance(value, dict):
        return {k: reversed_keys(v) for k, v in reversed(tuple(value.items()))}
    if isinstance(value, (list, tuple)):
        return [reversed_keys(v) for v in value]
    return value


def emit_acceptance(identifier):
    # Only the configured CTest may emit commit/snapshot/source-bound evidence.
    metadata = os.environ.get("TLLIB_MODEL_PROOF_METADATA")
    if metadata:
        print(f"TLLIB_ACCEPTANCE_V1|{identifier}|m01_python_model_transport|{metadata}")


class ModelTransportTests(unittest.TestCase):
    def test_community_named_key_order(self):
        for n, first, last, objects in (
            (3, 67, 134, (29, 40, 44)),
            (4, 49, 76, (27, 28, 30)),
        ):
            with self.subTest(feature=n):
                fid = f"TLC-FC-02-COMMUNITY-{n:03}"
                t = trace(
                    "community",
                    fid,
                    "maths/02-community/community.md",
                    f"registry/ir/{fid}/ir.yaml",
                )
                reference = t["categories"][0][0]
                reference["line_range"] = dict(start=first, end=last)
                request = dict(
                    specification=dict(
                        feature_id=fid,
                        operation="describe_feature_specification",
                        opaque_values=[opaque(reference)],
                        supplied_source_references=None,
                    ),
                    trace=t,
                    unresolved=[
                        unresolved(f"TLC-UT-COMMUNITY-{i:03}", reference) for i in range(1, 30)
                    ],
                )
                result = tllib.construct_scientific_descriptor(fid, request)
                fields = result.fields
                self.assertEqual(fields["feature_id"], fid)
                self.assertEqual(fields["state"], "completed")
                self.assertEqual(fields["status"], "preserved_unresolved")
                self.assertEqual(
                    fields["source_objects"],
                    tuple(f"TLC-SO-COMMUNITY-{i:03}" for i in objects),
                )
                self.assertEqual(fields["opaque_values"][0]["payload"], b"opaque\x00\xff")
                self.assertEqual(len(fields["unresolved"]), 29)
                permuted = tllib.construct_scientific_descriptor(fid, reversed_keys(request))
                self.assertEqual(fields, permuted.fields)
                self.assertEqual(fields["canonical"], permuted.fields["canonical"])
                wrong = dict(request["specification"], operation="request_scientific_execution")
                with self.assertRaises(tllib.TllibError) as error:
                    tllib.construct_scientific_descriptor(fid, dict(request, specification=wrong))
                self.assertEqual(
                    error.exception.code, "COMMUNITY_ERR_UNSUPPORTED_EXECUTION_REQUEST"
                )
                with self.assertRaises(TypeError):
                    fields["state"] = "evaluated"
                emit_acceptance(f"COMMUNITY-{n:03}-OR-009")

    def test_disciple_blocker(self):
        fid = "TLC-FC-01-DISCIPLE-004"
        source = "maths/01-disciple/disciple.md"
        reference = dict(
            ref(source, "TLC-SO-DISCIPLE-052"),
            section="Équations dynamiques du Disciple",
            subsection=r"Évolution par trajectoire $\mathcal{T}$",
            source_commit=SOURCE_COMMIT,
            line_range=dict(start=152, end=158),
        )
        t = trace("disciple", fid, source, f"ir/{fid}/ir.candidate.json")
        e = dict(
            feature_id=fid,
            references=[reference],
            opaque_inputs=[opaque(reference)],
            unresolved=unresolved(f"local_scientific_blocker:{fid}", reference),
            traceability=t,
        )
        request = dict(evidence=e, execute=False)
        result = tllib.construct_scientific_descriptor(fid, request).fields
        self.assertFalse(result["executable"])
        self.assertEqual(result["representation"], "blocked_structural_descriptor")
        self.assertEqual(result["source_relations"], ("TLC-SR-DISCIPLE-051",))
        self.assertEqual(result["master_dependency_scope"], "symbol_only;blocks_execution_only")
        self.assertEqual(result["opaque_inputs"][0]["payload"], b"opaque\x00\xff")
        self.assertEqual(
            result,
            tllib.construct_scientific_descriptor(fid, reversed_keys(request)).fields,
        )
        with self.assertRaises(tllib.TllibError) as error:
            tllib.construct_scientific_descriptor(fid, dict(request, execute=True))
        self.assertEqual(error.exception.code, "DISCIPLE_UNRESOLVED_SEMANTICS")
