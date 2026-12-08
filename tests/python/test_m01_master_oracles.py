"""Independent pinned MASTER oracle bundles; host echo is not scientific evaluation."""

import copy
import json
import unittest
from dataclasses import FrozenInstanceError, replace

import tllib

SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
FIXTURES = json.loads(r"""
[
  {
    "id": "TLC-FC-00-MASTER-003",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-003/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-007",
      "TLC-SO-MASTER-032",
      "TLC-SO-MASTER-033"
    ],
    "relations": [
      "TLC-SR-MASTER-006",
      "TLC-SR-MASTER-030"
    ],
    "unresolved": [],
    "payload": {
      "token": "preserved_without_interpretation"
    },
    "dependency": "community",
    "ids": [
      "MASTER-003-A01",
      "MASTER-003-A02",
      "MASTER-003-A03",
      "MASTER-003-A04",
      "MASTER-003-A05",
      "MASTER-003-A06",
      "MASTER-003-A07",
      "MASTER-003-A08",
      "MASTER-003-A09"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-004",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-004/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-004",
      "TLC-SO-MASTER-006",
      "TLC-SO-MASTER-017",
      "TLC-SO-MASTER-018",
      "TLC-SO-MASTER-019",
      "TLC-SO-MASTER-020",
      "TLC-SO-MASTER-021",
      "TLC-SO-MASTER-034"
    ],
    "relations": [
      "TLC-SR-MASTER-003",
      "TLC-SR-MASTER-005",
      "TLC-SR-MASTER-016",
      "TLC-SR-MASTER-017",
      "TLC-SR-MASTER-018",
      "TLC-SR-MASTER-019",
      "TLC-SR-MASTER-020",
      "TLC-SR-MASTER-031",
      "TLC-SR-MASTER-036",
      "TLC-SR-MASTER-037"
    ],
    "unresolved": [
      "TLC-GU-00319",
      "TLC-GU-00321",
      "TLC-GU-00328",
      "TLC-GU-00329",
      "TLC-GU-00330",
      "TLC-GU-00332",
      "TLC-GU-00339",
      "TLC-RELISS-MASTER-003",
      "TLC-UT-MASTER-002",
      "TLC-UT-MASTER-004",
      "TLC-UT-MASTER-011",
      "TLC-UT-MASTER-012",
      "TLC-UT-MASTER-013",
      "TLC-UT-MASTER-015",
      "TLC-UT-MASTER-022"
    ],
    "payload": {
      "token": "preserved_without_interpretation"
    },
    "dependency": "disciple",
    "ids": [
      "MASTER-004-A01",
      "MASTER-004-A02",
      "MASTER-004-A03",
      "MASTER-004-A04",
      "MASTER-004-A05",
      "MASTER-004-A06",
      "MASTER-004-A07",
      "MASTER-004-A08",
      "MASTER-004-A09"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-007",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-007/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-026",
      "TLC-SO-MASTER-036"
    ],
    "relations": [
      "TLC-SR-MASTER-026",
      "TLC-SR-MASTER-033"
    ],
    "unresolved": [],
    "payload": {
      "trajectory": "opaque"
    },
    "dependency": "",
    "ids": [
      "MASTER-007-A01",
      "MASTER-007-A02",
      "MASTER-007-A03",
      "MASTER-007-A04",
      "MASTER-007-A05",
      "MASTER-007-A06",
      "MASTER-007-A07",
      "MASTER-007-A08"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-008",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-008/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-025",
      "TLC-SO-MASTER-027",
      "TLC-SO-MASTER-028"
    ],
    "relations": [
      "TLC-SR-MASTER-025",
      "TLC-SR-MASTER-027",
      "TLC-SR-MASTER-028"
    ],
    "unresolved": [
      "TLC-GU-00333",
      "TLC-GU-00334",
      "TLC-GU-00335",
      "TLC-UT-MASTER-016",
      "TLC-UT-MASTER-017",
      "TLC-UT-MASTER-018"
    ],
    "payload": {
      "dynamics": "opaque"
    },
    "dependency": "",
    "ids": [
      "MASTER-008-A01",
      "MASTER-008-A02",
      "MASTER-008-A03",
      "MASTER-008-A04",
      "MASTER-008-A05",
      "MASTER-008-A06",
      "MASTER-008-A07",
      "MASTER-008-A08"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-009",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-009/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-031"
    ],
    "relations": [],
    "unresolved": [
      "TLC-GU-00338",
      "TLC-UT-MASTER-021"
    ],
    "payload": {
      "equation_result": "opaque"
    },
    "dependency": "",
    "ids": [
      "MASTER-009-A01",
      "MASTER-009-A02",
      "MASTER-009-A03",
      "MASTER-009-A04",
      "MASTER-009-A05",
      "MASTER-009-A06",
      "MASTER-009-A07",
      "MASTER-009-A08"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-010",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-010/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-022",
      "TLC-SO-MASTER-023",
      "TLC-SO-MASTER-024"
    ],
    "relations": [
      "TLC-SR-MASTER-021",
      "TLC-SR-MASTER-022",
      "TLC-SR-MASTER-023",
      "TLC-SR-MASTER-024",
      "TLC-SR-MASTER-031"
    ],
    "unresolved": [
      "TLC-GU-00331",
      "TLC-GU-00332",
      "TLC-RELISS-MASTER-001",
      "TLC-RELISS-MASTER-003",
      "TLC-UT-MASTER-014",
      "TLC-UT-MASTER-015"
    ],
    "payload": {
      "invariant_checks": "opaque"
    },
    "dependency": "",
    "ids": [
      "MASTER-010-A01",
      "MASTER-010-A02",
      "MASTER-010-A03",
      "MASTER-010-A04",
      "MASTER-010-A05",
      "MASTER-010-A06",
      "MASTER-010-A07",
      "MASTER-010-A08",
      "MASTER-010-A09"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-011",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-011/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-005",
      "TLC-SO-MASTER-011",
      "TLC-SO-MASTER-030"
    ],
    "relations": [
      "TLC-SR-MASTER-004",
      "TLC-SR-MASTER-010",
      "TLC-SR-MASTER-026",
      "TLC-SR-MASTER-029"
    ],
    "unresolved": [
      "TLC-GU-00320",
      "TLC-GU-00324",
      "TLC-GU-00337",
      "TLC-RELISS-MASTER-002",
      "TLC-UT-MASTER-003",
      "TLC-UT-MASTER-007",
      "TLC-UT-MASTER-020"
    ],
    "payload": {
      "metrics": "opaque"
    },
    "dependency": "",
    "ids": [
      "MASTER-011-A01",
      "MASTER-011-A02",
      "MASTER-011-A03",
      "MASTER-011-A04",
      "MASTER-011-A05",
      "MASTER-011-A06",
      "MASTER-011-A07",
      "MASTER-011-A08"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-012",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-012/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-013",
      "TLC-SO-MASTER-014",
      "TLC-SO-MASTER-029"
    ],
    "relations": [
      "TLC-SR-MASTER-012",
      "TLC-SR-MASTER-013",
      "TLC-SR-MASTER-028"
    ],
    "unresolved": [
      "TLC-GU-00321",
      "TLC-GU-00325",
      "TLC-GU-00326",
      "TLC-GU-00328",
      "TLC-GU-00336",
      "TLC-UT-MASTER-004",
      "TLC-UT-MASTER-008",
      "TLC-UT-MASTER-009",
      "TLC-UT-MASTER-011",
      "TLC-UT-MASTER-019"
    ],
    "payload": {
      "operator_result": "opaque"
    },
    "dependency": "community",
    "ids": [
      "MASTER-012-A01",
      "MASTER-012-A02",
      "MASTER-012-A03",
      "MASTER-012-A04",
      "MASTER-012-A05",
      "MASTER-012-A06",
      "MASTER-012-A07",
      "MASTER-012-A08",
      "MASTER-012-A09"
    ]
  },
  {
    "id": "TLC-FC-00-MASTER-014",
    "path": "registry/oracles/master/TLC-FC-00-MASTER-014/oracle.yaml",
    "objects": [
      "TLC-SO-MASTER-003"
    ],
    "relations": [
      "TLC-SR-MASTER-002",
      "TLC-SR-MASTER-029"
    ],
    "unresolved": [
      "TLC-GU-00343",
      "TLC-RELISS-MASTER-002",
      "TLC-UT-MASTER-026"
    ],
    "payload": {
      "relation_result": "opaque"
    },
    "dependency": "disciple",
    "ids": [
      "MASTER-014-A01",
      "MASTER-014-A02",
      "MASTER-014-A03",
      "MASTER-014-A04",
      "MASTER-014-A05",
      "MASTER-014-A06",
      "MASTER-014-A07",
      "MASTER-014-A08",
      "MASTER-014-A09"
    ]
  }
]
""")


def reference(fixture, identifier):
    return {"source_path": fixture["path"], "object_id": identifier, "source_commit": SNAPSHOT}


class MasterOracleTests(unittest.TestCase):
    def test_pinned_bundles(self):
        self.assertEqual(tllib.native_build_info().specs_commit, SNAPSHOT)
        for fixture in FIXTURES:
            with self.subTest(feature=fixture["id"]):
                self.check_bundle(fixture)

    def check_bundle(self, fixture):
        fid = fixture["id"]
        dep = fixture["dependency"]
        ref = reference(fixture, fid)
        payload = json.dumps(fixture["payload"], separators=(",", ":")).encode()
        req = tllib.OpaqueExaminationRequest(
            fid,
            tuple(fixture["objects"]),
            tuple(fixture["relations"]),
            tuple(
                {
                    "unresolved_id": item,
                    "classification": "fixture",
                    "source_reference": reference(fixture, item),
                    "blocking_scope": "fixture",
                    "status": "preserved_unresolved",
                }
                for item in fixture["unresolved"]
            ),
            {"scientific_sources": (ref,)},
            {"semantic_type_id": "fixture.opaque", "payload": payload, "source_reference": ref},
        )
        before = copy.deepcopy(req)
        owner = tllib.ResourceOwner("echo", object())
        calls = []
        reported_status = "unresolved"

        def echo(feature, operation, data, correlation, specs, metadata):
            calls.append((feature, data, specs, metadata))
            return "output", data, reported_status

        registry = tllib.ProviderRegistry(
            [
                tllib.ProviderRegistration(
                    "fixture.echo",
                    "1.0.0",
                    "echo.provider",
                    "input",
                    "output",
                    "technical echo",
                    echo,
                    lambda _: True,
                    lambda _: True,
                    binding=tllib.ResourceBinding(owner, True),
                )
            ]
        )
        selection = {
            "capability_id": "fixture.echo",
            "resource_id": "echo",
            "interface_version": "1.0.0",
            "input_contract": "input",
            "output_contract": "output",
        }
        symbol = {"domain": dep, "reference": ref} if dep else None
        result = registry.examine_master_opaque(fid, req, selection=selection)
        self.assertEqual(calls, [])
        self.assertEqual(result.feature_id, fid)
        self.assertEqual(result.representation, "opaque_evaluation_result")
        self.assertEqual(result.scientific_object_refs, tuple(fixture["objects"]))
        self.assertEqual(result.relation_refs, tuple(fixture["relations"]))
        self.assertEqual(result.unresolved_refs, tuple(fixture["unresolved"]))
        self.assertEqual(result.dependencies, (dep,) if dep else ())
        self.assertEqual(result.evaluation_status, "unresolved")
        self.assertEqual(result.package_status, "finalized")
        self.assertEqual(result.execution_status, "conditionally_executable")
        self.assertEqual(
            result.scientific_status,
            "preserved_unresolved" if fixture["unresolved"] else "external_provider_required",
        )
        self.assertIsNone(result.provider_response)
        self.assertIsNone(result.external_symbol)
        self.assertTrue(result.provenance)
        with self.assertRaises(FrozenInstanceError):
            result.evaluation_status = "changed"

        if req.unresolved_refs:
            removed = next(
                (item for item in req.unresolved_refs if "RELISS" in item["unresolved_id"]),
                req.unresolved_refs[-1],
            )
            bad = replace(
                req, unresolved_refs=tuple(item for item in req.unresolved_refs if item != removed)
            )
            with self.assertRaises(tllib.TllibError) as cm:
                registry.examine_master_opaque(fid, bad)
            self.assertEqual(cm.exception.code, "MASTER_UNRESOLVED_SET_MISMATCH")
        bad = replace(req, relation_refs=req.relation_refs + ("unapproved",))
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(fid, bad)
        self.assertEqual(cm.exception.code, "MASTER_REFERENCE_SET_MISMATCH")
        if dep:
            with self.assertRaises(tllib.TllibError) as cm:
                registry.examine_master_opaque(fid, req, mode="evaluated", selection=selection)
            self.assertEqual(cm.exception.code, "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE")
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(fid, req, mode="evaluated", symbol=symbol)
        self.assertEqual(cm.exception.code, "MASTER_OPAQUE_PROVIDER_REQUIRED")
        self.assertEqual(calls, [])
        evaluated = registry.examine_master_opaque(
            fid, req, mode="evaluated", selection=selection, symbol=symbol
        )
        repeated = registry.examine_master_opaque(
            fid, req, mode="evaluated", selection=selection, symbol=symbol
        )
        self.assertEqual(evaluated, repeated)
        self.assertEqual(evaluated.descriptor, result.descriptor)
        self.assertEqual(evaluated.provenance, result.provenance)
        self.assertEqual(evaluated.provider_response.payload, payload)
        self.assertEqual(evaluated.provider_response.provider_id, "echo.provider")
        self.assertEqual(evaluated.provider_response.resource_id, "echo")
        self.assertEqual(evaluated.evaluation_status, "unresolved")
        self.assertEqual(len(calls), 2)
        for feature, data, specs, metadata in calls:
            self.assertEqual((feature, data, specs), (fid, payload, SNAPSHOT))
            self.assertEqual(metadata["reference_bundle"], result.descriptor)
            self.assertEqual(metadata["dependency_domain"], dep)
            self.assertEqual(bool(metadata["external_symbol"]), bool(dep))
        reported_status = "unsupported-status"
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(
                fid, req, mode="evaluated", selection=selection, symbol=symbol
            )
        self.assertEqual(cm.exception.code, "MASTER_PRESERVATION_VIOLATION")
        reported_status = "evaluated"
        reported = registry.examine_master_opaque(
            fid, req, mode="evaluated", selection=selection, symbol=symbol
        )
        self.assertEqual(reported.evaluation_status, "evaluated")
        self.assertEqual(reported.provider_response.evaluation_status, "evaluated")
        self.assertEqual(reported.provider_response.payload, payload)
        self.assertEqual(reported.descriptor, result.descriptor)
        self.assertEqual(reported.scientific_status, result.scientific_status)
        self.assertEqual(req, before)

        calls_before_expiration = len(calls)
        del owner
        self.assertFalse(registry.inspect_resource("fixture.echo", "echo").available)
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(
                fid, req, mode="evaluated", selection=selection, symbol=symbol
            )
        self.assertEqual(cm.exception.code, "MASTER_OPAQUE_PROVIDER_FAILURE")
        retained = registry.examine_master_opaque(fid, req, selection=selection)
        self.assertEqual(retained, result)
        self.assertEqual(len(calls), calls_before_expiration)
        self.assertEqual(req, before)
