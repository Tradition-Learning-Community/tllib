"""Private cross-adapter integration. Run only through tllib_python_native_consumer."""

import ctypes
from dataclasses import replace
import gc
import threading
import unittest
import weakref

from tllib import CancellationSource, ProviderRegistry, TllibError, _native
from test_provider_bridge import REQUEST, registration

FIXTURE = replace(REQUEST, feature_id="TLC-FC-99-FIXTURE-001")


class NativeConsumerIntegration(unittest.TestCase):
    def expect_error(self, caught, code):
        self.assertEqual(caught.exception.code, code)
        self.assertEqual(caught.exception.feature_id, FIXTURE.feature_id)
        self.assertEqual(caught.exception.specs_provenance, FIXTURE.specs_fingerprint)

    def test_owner_retains_callback_for_cpp_created_thread(self):
        calls = []
        destroyed = []

        class Callback:
            def __call__(self, *args):
                calls.append((args, threading.get_ident()))
                return "test.output", b"out\x00"

            def __del__(self):
                destroyed.append(1)

        callback = Callback()
        weak = weakref.ref(callback)
        registry = ProviderRegistry([registration(callback)])
        source = CancellationSource()
        handle = registry._handle
        del callback, registry
        gc.collect()
        self.assertIsNotNone(weak())
        self.assertTrue(_native.registry_has_capability(handle, "test.cap"))
        caller = threading.get_ident()
        self.assertEqual(_native._test_dispatch_provider(handle, source._source), b"out\x00")
        self.assertEqual(len(calls), 1)
        self.assertEqual(
            calls[0][0],
            (
                FIXTURE.feature_id,
                FIXTURE.operation_id,
                FIXTURE.payload,
                FIXTURE.correlation_id,
                FIXTURE.specs_fingerprint,
            ),
        )
        self.assertNotEqual(calls[0][1], caller)
        self.assertTrue(source.request_stop())
        self.assertTrue(source.stop_requested())
        with self.assertRaises(TllibError) as cancelled:
            _native._test_dispatch_provider(handle, source._source)
        self.expect_error(cancelled, "CANCELLED")
        self.assertEqual(len(calls), 1)
        self.assertEqual(destroyed, [])
        del handle
        gc.collect()
        self.assertIsNone(weak())
        self.assertEqual(destroyed, [1])

    def test_cross_adapter_busy_and_stop_during_native_callback(self):
        entered, proceed = threading.Event(), threading.Event()
        calls = []
        outcomes = []
        source = CancellationSource()

        def callback(*args):
            calls.append(args)
            entered.set()
            if not proceed.wait(10):
                raise RuntimeError("test callback timed out")
            return "test.output", b"out\x00"

        registry = ProviderRegistry([registration(callback)])

        def run_native():
            try:
                outcomes.append(_native._test_dispatch_provider(registry._handle, source._source))
            except TllibError as err:
                outcomes.append(err)

        thread = threading.Thread(target=run_native, daemon=True)
        thread.start()
        try:
            self.assertTrue(entered.wait(5), "native worker did not reach Python callback")
            # The legacy CPython path must see the very same busy provider slot.
            with self.assertRaises(TllibError) as busy:
                registry.invoke(FIXTURE)
            self.expect_error(busy, "PROVIDER_BUSY")
            self.assertTrue(source.request_stop())
            self.assertTrue(source.stop_requested())
        finally:
            proceed.set()
            thread.join(10)
        self.assertFalse(thread.is_alive(), "native callback/GIL deadlock")
        self.assertEqual(len(outcomes), 1)
        self.assertIsInstance(outcomes[0], TllibError)
        self.assertEqual(outcomes[0].code, "OUTCOME_INDETERMINATE")
        self.assertEqual(outcomes[0].feature_id, FIXTURE.feature_id)
        self.assertEqual(outcomes[0].specs_provenance, FIXTURE.specs_fingerprint)
        self.assertEqual(outcomes[0].context["retry"], "reconciliation_required")
        self.assertEqual(len(calls), 1)
        with self.assertRaises(TllibError) as cancelled:
            registry.invoke(FIXTURE, cancellation=source)
        self.expect_error(cancelled, "CANCELLED")
        self.assertEqual(len(calls), 1)

    def test_missing_wrong_version_and_callback_failure(self):
        source = CancellationSource()
        for registry, code in [
            (ProviderRegistry([]), "PROVIDER_REQUIRED"),
            (ProviderRegistry([registration(interface_version="2.0.0")]), "PROVIDER_INCOMPATIBLE"),
        ]:
            with self.subTest(code=code), self.assertRaises(TllibError) as err:
                _native._test_dispatch_provider(registry._handle, source._source)
            self.expect_error(err, code)

        calls = []

        def failing(*args):
            calls.append(args)
            raise RuntimeError("fixture secret")

        registry = ProviderRegistry([registration(failing)])
        with self.assertRaises(TllibError) as err:
            _native._test_dispatch_provider(registry._handle, source._source)
        self.expect_error(err, "OUTCOME_INDETERMINATE")
        self.assertNotIn("fixture secret", str(err.exception))
        self.assertEqual(err.exception.context["retry"], "reconciliation_required")
        self.assertEqual(len(calls), 1)

    def test_invalid_and_foreign_named_capsules_are_refused(self):
        registry = ProviderRegistry([registration()])
        source = CancellationSource()
        # Only a test fixture: a correctly named capsule without the module
        # cookie must fail before its unrelated pointer is ever dereferenced.
        capsule_new = ctypes.pythonapi.PyCapsule_New
        capsule_new.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_void_p]
        capsule_new.restype = ctypes.py_object
        unrelated = ctypes.c_int(0)
        address = ctypes.addressof(unrelated)
        foreign_registry = capsule_new(address, b"tllib.native.ProviderRegistry.v1", None)
        foreign_source = capsule_new(address, b"tllib.native.CancellationSource.v1", None)
        for bad in [object(), source._source, foreign_registry]:
            with self.subTest(handle="registry"), self.assertRaises(TypeError):
                _native._test_dispatch_provider(bad, source._source)
        for bad in [object(), registry._handle, foreign_source]:
            with self.subTest(handle="source"), self.assertRaises(TypeError):
                _native._test_dispatch_provider(registry._handle, bad)
        response = _native._test_dispatch_provider(registry._handle, source._source)
        self.assertEqual(response, b"out\x00")


if __name__ == "__main__":
    unittest.main()
