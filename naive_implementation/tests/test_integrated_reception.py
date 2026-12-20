import json
import pytest
from tl_experimental import (
    Master, Disciple, Principle, Practice, Mission, Problem, TLSystem,
    OperationRef, PracticalFramework, PracticeRequest, Work, Resources, Session,
)
from tl_experimental.reporting import snapshot, export_report


def test_integrated_reception(tmp_path):
    m, d = Master("M"), Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), master=m)
    system.recruit(m, (d,))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    system.add_object(p)
    resources = Resources()
    resources.add("observations", [1, 3], shared=True)
    request = PracticeRequest(p, d.id, PracticalFramework(("observations",)))
    session = Session(tmp_path / "session", system, [Work(request, 2)], resources)
    session.run(max_runs=1)
    assert session.pending
    session = Session.load(session.root, trusted=True)
    session.run(max_runs=1)
    assert session.totals["runs"] == 2
    assert not session.pending
    system = session.system
    m, d = system.actors
    obj = Principle(2)
    result = next(iter(session.latest.values()))
    system.register_acquisition(d.id, obj, result=result)
    ref = session.tradition.preserve_object(system, obj, authors=(d.id,), activity=result.instance_id)
    session.tradition.examine(system, ref, m, lambda item: {"accepted": True})
    session.tradition.integrate(system, ref)
    successor = Disciple("Successor")
    system.recruit(m, (successor,))
    session.tradition.mobilize_object(system, ref, successor, mode="internal")
    session.save()
    restored = Session.load(session.root, trusted=True)
    report = snapshot(restored)
    assert report["contributions"][0]["integrated"]
    assert report["heritage_uses"][0]["actor"] == successor.id
    assert len(report["results"]) == 2
    root = export_report(report, tmp_path / "report")
    assert json.loads((root / "report.json").read_text()) == report


def test_interrupted_checkpoint_blocks_replay(tmp_path):
    session = Session(tmp_path / "session", TLSystem(Mission("E"), Problem("P")))
    session.save()
    session.interruption_marker.write_text("interrupted")
    restored = Session.load(session.root, trusted=True)
    with pytest.raises(RuntimeError, match="reconciliation"):
        restored.run()
    with pytest.raises(RuntimeError, match="interrupted"):
        restored.save()
    with pytest.raises(ValueError, match="review"):
        Session.reconcile(session.root, trusted=True, note="checked")
    recovered = Session.reconcile(session.root, trusted=True, effects_checked=True,
                                  note="No external effects found")
    assert not recovered.interruption_marker.exists()
    assert recovered.run() == []
    assert any(e.operation == "session_reconciled" for e in recovered.system.history)
