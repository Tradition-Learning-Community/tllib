"""M01 host boundary tests; fixture callbacks are not scientific oracles."""

import array
import unittest
from dataclasses import replace

import tllib

SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
FID = "TLC-FC-00-MASTER-003"


def register(
    owner, callback, capability="fixture.cap", *, allowed=True, replayability="unspecified"
):
    return tllib.ProviderRegistration(
        capability,
        "1.0.0",
        "provider." + owner.resource_id,
        "input",
        "output",
        "technical fixture",
        callback,
        lambda _: True,
        lambda _: True,
        binding=tllib.ResourceBinding(owner, allowed, replayability=replayability),
    )


def request(owner_id, capability="fixture.cap"):
    return tllib.ProviderRequest(
        FID,
        capability,
        "fixture.op",
        "input",
        b"a\0b",
        SNAPSHOT,
        "corr",
        "1.0.0",
        owner_id,
        "output",
    )


class M01RuntimeTests(unittest.TestCase):
    def test_selection_expiration_and_denial(self):
        calls = []

        def cb(fid, op, payload, corr, specs, metadata):
            calls.append(metadata["resource_id"])
            return "output", payload

        a = tllib.ResourceOwner("a", object())
        b = tllib.ResourceOwner("b", object())
        registry = tllib.ProviderRegistry(
            [register(a, cb), register(b, cb), register(a, cb, "denied", allowed=False)]
        )
        self.assertFalse(registry.has_capability("fixture.cap"))
        self.assertTrue(registry.has_capability("fixture.cap", "a"))
        self.assertEqual(calls, [])
        with self.assertRaises(tllib.TllibError) as cm:
            registry.invoke(request(""))
        self.assertEqual(cm.exception.code, "PROVIDER_REQUIRED")
        result = registry.invoke(request("b"))
        self.assertEqual(
            (result.resource_id, result.provider_id, result.payload), ("b", "provider.b", b"a\0b")
        )
        self.assertEqual(calls, ["b"])
        self.assertFalse(registry.inspect_resource("denied", "a").authorized)
        with self.assertRaises(tllib.TllibError) as cm:
            registry.invoke(request("a", "denied"))
        self.assertEqual(cm.exception.code, "RESOURCE_ACCESS_DENIED")
        del b
        self.assertFalse(registry.inspect_resource("fixture.cap", "b").available)
        with self.assertRaises(tllib.TllibError) as cm:
            registry.invoke(request("b"))
        self.assertEqual(cm.exception.code, "RESOURCE_OWNER_EXPIRED")

    def test_buffer_and_stream_metadata(self):
        values = array.array("d", [1.0, 2.0, 3.0])
        owner = tllib.ResourceOwner("buffer", values)

        def cb(*args):
            self.fail("Inspection must not invoke the callback")

        registry = tllib.ProviderRegistry(
            [register(owner, cb), register(owner, cb, "stream", replayability="non_replayable")]
        )
        info = registry.inspect_resource_buffer("fixture.cap", owner)
        self.assertEqual(info.shape, (3,))
        self.assertTrue(info.zero_copy)
        self.assertEqual(
            registry.inspect_resource("stream", "buffer").replayability, "non_replayable"
        )
        with self.assertRaises(tllib.TllibError) as cm:
            registry.inspect_resource_buffer("stream", owner)
        self.assertEqual(cm.exception.code, "RESOURCE_STREAM_INSPECTION_DENIED")
        reversed_owner = tllib.ResourceOwner("reversed", memoryview(values)[::-1])
        reversed_registry = tllib.ProviderRegistry([register(reversed_owner, cb)])
        with self.assertRaises(tllib.TllibError):
            reversed_registry.inspect_resource_buffer("fixture.cap", reversed_owner)

    def test_opaque_host_and_higher_rank_use_explicit_capabilities(self):
        class OpaqueModel:
            def __init__(self):
                self.calls = 0

            def predict(self, payload):
                self.calls += 1
                return payload[::-1]

            @property
            def weights(self):
                raise AssertionError("Internal model weights are not accessible")

            @property
            def activations(self):
                raise AssertionError("Internal model activations are not accessible")

            def __array__(self, *args, **kwargs):
                raise AssertionError("No implicit materialization")

            def __dlpack__(self, *args, **kwargs):
                raise AssertionError("No implicit device exchange")

        model = OpaqueModel()
        owner = tllib.ResourceOwner("opaque", model)
        values = array.array("i", range(8))
        tensor = memoryview(values).cast("B").cast("i", shape=(2, 2, 2))
        tensor_owner = tllib.ResourceOwner("rank3", tensor)
        independent = tllib.ResourceOwner("independent", object())
        calls = []

        def predict(fid, op, payload, corr, specs, metadata):
            calls.append((fid, metadata["resource_id"]))
            return "output", model.predict(payload)

        def tensor_op(fid, op, payload, corr, specs, metadata):
            self.assertEqual(metadata["resource_id"], "rank3")
            return "output", str(tensor[1, 0, 1]).encode()

        def independent_op(fid, op, payload, corr, specs, metadata):
            return "output", payload

        registry = tllib.ProviderRegistry(
            [
                register(owner, predict, "predict"),
                register(owner, predict, "restricted", allowed=False),
                register(tensor_owner, tensor_op, "tensor.lookup"),
                register(independent, independent_op, "restricted"),
                replace(
                    register(owner, predict, "mutate"),
                    binding=tllib.ResourceBinding(owner, True, True, mode="write"),
                ),
            ]
        )
        self.assertTrue(registry.inspect_resource("predict", "opaque").available)
        self.assertFalse(registry.has_capability("missing", "opaque"))
        with self.assertRaises(tllib.TllibError) as cm:
            registry.invoke(request("opaque", "missing"))
        self.assertEqual(cm.exception.code, "PROVIDER_REQUIRED")
        with self.assertRaises(tllib.TllibError) as cm:
            registry.invoke(request("opaque", "restricted"))
        self.assertEqual(cm.exception.code, "RESOURCE_ACCESS_DENIED")
        with self.assertRaises(tllib.TllibError) as cm:
            registry.invoke(request("opaque", "mutate"))
        self.assertEqual(cm.exception.code, "EXTERNAL_MUTATION_UNSUPPORTED")
        with self.assertRaises(tllib.TllibError) as cm:
            registry.inspect_resource_buffer("predict", owner)
        self.assertEqual(cm.exception.code, "NOT_A_BUFFER")
        with self.assertRaises(tllib.TllibError) as cm:
            registry.inspect_resource_buffer("tensor.lookup", tensor_owner)
        self.assertEqual(cm.exception.code, "INVALID_SHAPE")
        self.assertEqual(model.calls, 0)
        self.assertEqual(calls, [])
        self.assertEqual(registry.invoke(request("independent", "restricted")).payload, b"a\0b")
        self.assertEqual(registry.invoke(request("rank3", "tensor.lookup")).payload, b"5")
        self.assertEqual(list(values), list(range(8)))

        first = request("opaque", "predict")
        second = replace(first, feature_id="TLC-FC-00-MASTER-007")
        self.assertEqual(registry.invoke(first).payload, b"b\0a")
        self.assertEqual(registry.invoke(second).payload, b"b\0a")
        self.assertEqual(calls, [(FID, "opaque"), (second.feature_id, "opaque")])
        self.assertEqual(model.calls, 2)

    def test_wrong_owner_and_alias_registration_are_rejected(self):
        values = array.array("i", [1, 2, 3])
        owner = tllib.ResourceOwner("shared", values)
        conflicting = tllib.ResourceOwner("shared", values)

        def cb(*args):
            self.fail("Inspection or registration must not invoke provider")

        registry = tllib.ProviderRegistry([register(owner, cb)])
        with self.assertRaises(tllib.TllibError) as cm:
            registry.inspect_resource_buffer("fixture.cap", conflicting)
        self.assertEqual(cm.exception.code, "RESOURCE_ACCESS_DENIED")
        with self.assertRaises(tllib.TllibError) as cm:
            tllib.ProviderRegistry([register(owner, cb), register(conflicting, cb, "alias")])
        self.assertEqual(cm.exception.code, "RESOURCE_ALIAS_MISMATCH")
        self.assertEqual(registry.inspect_resource_buffer("fixture.cap", owner).shape, (3,))

    def test_opaque_modes_and_cancellation(self):
        ref = {"source_path": "fixture/source", "object_id": FID, "source_commit": SNAPSHOT}
        req = tllib.OpaqueExaminationRequest(
            FID,
            ("TLC-SO-MASTER-007", "TLC-SO-MASTER-032", "TLC-SO-MASTER-033"),
            ("TLC-SR-MASTER-006", "TLC-SR-MASTER-030"),
            (),
            {"scientific_sources": (ref,)},
            {"semantic_type_id": "fixture.opaque", "payload": b"a\0b", "source_reference": ref},
        )
        owner = tllib.ResourceOwner("evaluator", object())
        calls = []
        stop = tllib.CancellationSource()

        def cb(fid, op, payload, corr, specs, metadata):
            calls.append(metadata)
            self.assertTrue(metadata["reference_bundle"])
            self.assertTrue(metadata["external_symbol"])
            return "output", payload, "unresolved"

        registry = tllib.ProviderRegistry([register(owner, cb)])
        selection = {
            "capability_id": "fixture.cap",
            "resource_id": "evaluator",
            "interface_version": "1.0.0",
            "input_contract": "input",
            "output_contract": "output",
        }
        unresolved = registry.examine_master_opaque(FID, req)
        self.assertEqual(unresolved.evaluation_status, "unresolved")
        self.assertIsNone(unresolved.provider_response)
        self.assertEqual(calls, [])
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(
                FID, replace(req, scientific_object_refs=()), mode="unresolved"
            )
        self.assertEqual(cm.exception.code, "MASTER_REFERENCE_SET_MISMATCH")
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(FID, req, mode="evaluated", selection=selection)
        self.assertEqual(cm.exception.code, "MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE")
        symbol = {"domain": "community", "reference": ref}
        result = registry.examine_master_opaque(
            FID, req, mode="evaluated", selection=selection, symbol=symbol
        )
        self.assertEqual(result.evaluation_status, "unresolved")
        self.assertEqual(result.provider_response.payload, b"a\0b")
        self.assertEqual(len(calls), 1)
        stop.request_stop()
        with self.assertRaises(tllib.TllibError) as cm:
            registry.examine_master_opaque(
                FID, req, mode="evaluated", selection=selection, symbol=symbol, cancellation=stop
            )
        self.assertEqual(cm.exception.code, "CANCELLED")
        self.assertEqual(len(calls), 1)


if __name__ == "__main__":
    unittest.main()
