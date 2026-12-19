from types import SimpleNamespace
from tl_experimental import *
from tl_experimental import devices
from tl_experimental.scheduler import Work, run_works


def test_device_selection(monkeypatch):
    monkeypatch.setattr(devices, "import_module", lambda name:
        SimpleNamespace(cuda=SimpleNamespace(is_available=lambda: True)))
    assert devices.select_device("torch") == "cuda"
    monkeypatch.setattr(devices, "import_module", lambda name:
        SimpleNamespace(cuda=SimpleNamespace(is_available=lambda: False)))
    assert devices.select_device("torch") == "cpu"
    assert devices.select_device("sklearn") == "cpu"


def test_native_exception_trace():
    d = Disciple("D")
    s = TLSystem(Mission("E"), Problem("P"), disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "fail"))
    s.add_object(p)
    report = run_works(s, [Work(PracticeInstance(p,d.id,PracticalFramework()),1)],
                       Resources(), Budget())[0]
    assert report.error_type == "builtins.ValueError"
    assert "Demonstration failure" in report.traceback
    assert report.results[0].error_type == "builtins.ValueError"
