import json
import shutil
import subprocess
import sys
from threading import Event

import pytest

from examples.continuation import create
from examples.relay_cascade import run as run_cascade
from tl_experimental import (
    Disciple, Master, Mission, OperationRef, PracticalFramework, Practice, PracticeInstance,
    Problem, Resources, Session, TLSystem, Work,
)


def test_resume_model_and_cursor_in_distinct_processes(tmp_path):
    root = tmp_path/"interrupted"
    def command(action):
        return json.loads(subprocess.check_output(
            [sys.executable,"-m","examples.continuation",action,str(root)],text=True))
    initial = command("start")
    assert initial["totals"]["runs"] == 1
    assert initial["pending"][0]["remaining_cycles"] == 2
    assert initial["pending"][0]["reason"] == "budget"
    assert initial["results"][0]["metrics"]["samples_seen"] == 2
    assert initial["solution_present"] is False
    before = (root/"checkpoint.bin").read_bytes()
    assert Session.inspect(root) == initial
    assert (root/"checkpoint.bin").read_bytes() == before

    resumed = command("resume")
    assert resumed["system_id"] == initial["system_id"]
    assert resumed["totals"]["runs"] == resumed["totals"]["completed"] == 3
    assert len(resumed["sessions"]) == 2 and not resumed["pending"]
    assert resumed["totals"]["cpu_seconds"] == pytest.approx(
        sum(s["cost"]["cpu_seconds"] for s in resumed["sessions"]))
    assert [r["metrics"]["samples_seen"] for r in resumed["results"]] == [2,4,6]
    session = Session.load(root,trusted=True)
    assert [e.subjects[1] for e in session.system.history if e.operation == "batch_selected"] == ["0","1","2"]
    assert sum(e.operation == "practice_started" for e in session.system.history) == 3
    actual = next(iter(session.latest.values())).output
    reference = create(tmp_path/"uninterrupted")
    reference.run()
    expected = next(iter(reference.latest.values())).output
    assert actual["model"].t_ == expected["model"].t_ == 7
    assert actual["model"].coef_ == pytest.approx(expected["model"].coef_)
    assert actual["model"].intercept_ == pytest.approx(expected["model"].intercept_)
    assert actual["predictions"] == pytest.approx(expected["predictions"])

    # A solution does not terminate the system; new work is deliberately queued.
    session.set_solution({"prediction":actual["predictions"]},note="candidate from example")
    session.save()
    session = Session.load(root,trusted=True)
    assert session.report()["solution_present"]
    d = next(a for a in session.system.actors if a.name == "D")
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    session.system.add_object(p)
    session.resources.add("observations",[2,4])
    session.queue(Work(PracticeInstance(p,d.id,PracticalFramework(("observations",))),1))
    session.run()
    assert session.report()["totals"]["runs"] == 4
    assert len(session.latest) == 2  # regression model not replaced by another Practice
    assert session.solution["prediction"] == pytest.approx(actual["predictions"])


def test_pause_before_execution_and_integrity(tmp_path):
    root = tmp_path/"paused"
    session = create(root)
    pause = Event()
    pause.set()
    session.run(pause=pause)
    assert session.report()["totals"]["runs"] == 0
    assert session.report()["pending"][0]["reason"] == "paused"
    with pytest.raises(ValueError,match="trusted"):
        Session.load(root)
    restored = Session.load(root,trusted=True)
    restored.run(max_runs=1)
    assert restored.report()["totals"]["runs"] == 1
    path = root/"checkpoint.bin"
    previous = path.read_bytes()
    restored.resources.add("nonserializable",lambda: None)
    with pytest.raises(TypeError,match="serializable"):
        restored.save()
    assert path.read_bytes() == previous  # failed save keeps the previous safe point
    assert Session.load(root,trusted=True).totals["runs"] == 1
    with path.open("ab") as stream:
        stream.write(b"corrupted")
    with pytest.raises(ValueError,match="integrity"):
        Session.inspect(root)
    with pytest.raises(ValueError,match="integrity"):
        Session.load(root,trusted=True)


def test_restore_roles_relations_and_heritage_in_experiment_directory(tmp_path):
    root = tmp_path/"original"
    system,tradition,reports,_ = run_cascade(root)
    session = Session(root,system,tradition=tradition)
    session.save()
    destination = tmp_path/"relocated"
    shutil.move(root,destination)
    restored = Session.load(destination,trusted=True)
    assert restored.system.id == system.id
    assert restored.system.filiations == system.filiations
    assert restored.system.cohorts == system.cohorts
    assert restored.system.generations == system.generations
    assert [m.id for m in restored.system.masters] == [m.id for m in system.masters]
    assert restored.system.is_master(restored.system.masters[-1])
    assert restored.system.relations == system.relations
    assert restored.tradition.value(restored.tradition.integrated[0])["y"] == pytest.approx([7,9,11])



def test_new_recruit_is_pending_at_budget_boundary(tmp_path):
    m,d = Master("M"),Disciple("parent")
    system = TLSystem(Mission("E"),Problem("P"),master=m)
    system.recruit(m,(d,))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    system.add_object(p)
    r = Resources()
    r.add("observations",[2,4])
    root = tmp_path/"recruited"
    session = Session(root,system,(Work(PracticeInstance(p,d.id,PracticalFramework(("observations",))),1),),
                      r,on_completed=OperationRef("examples.continuation","recruit_after_mean"))
    session.run(max_runs=1)
    child = next(a for a in system.actors if a.name == "child")
    assert session.report()["pending"][0]["disciple"] == child.id
    assert system.is_master(d)
    resumed = Session.load(root,trusted=True)
    resumed.run()
    assert resumed.latest[(child.id,p.id)].output == 4
    assert resumed.totals["runs"] == 2
    assert resumed.system.filiations == ((m.id,d.id),(d.id,child.id))
    assert len(resumed.system.actors) == 3
    assert not resumed.pending


def test_pause_drains_running_work_without_starting_queued_work(tmp_path,monkeypatch):
    from tl_experimental import scheduler
    m,a,b = Master("M"),Disciple("A"),Disciple("B")
    system = TLSystem(Mission("E"),Problem("P"),master=m)
    system.recruit(m,(a,b))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    system.add_object(p)
    r = Resources()
    r.add("observations",[1,3])
    works = [Work(PracticeInstance(p,d.id,PracticalFramework(("observations",))),1) for d in (a,b)]
    root = tmp_path/"cooperative"
    session = Session(root,system,works,r)
    pause = Event()
    original = scheduler.realize
    def pause_after_first(*args):
        result = original(*args)
        pause.set()
        return result
    monkeypatch.setattr(scheduler,"realize",pause_after_first)
    session.run(max_workers=1,pause=pause)
    assert session.totals["runs"] == 1
    assert len(session.pending) == 1 and session.pending[0].stop_reason == "paused"
    restored = Session.load(root,trusted=True)
    restored.run()
    assert restored.totals["runs"] == 2
    assert not restored.pending
    assert sum(e.operation == "practice_started" for e in restored.system.history) == 2


def test_exception_blocks_automatic_continuation(tmp_path, monkeypatch):
    from tl_experimental import session as module
    session = create(tmp_path / "interrupted")
    def interrupt(*args, **kwargs):
        raise KeyboardInterrupt()
    monkeypatch.setattr(module, "run_works", interrupt)
    with pytest.raises(KeyboardInterrupt):
        session.run()
    with pytest.raises(RuntimeError, match="reconciliation"):
        session.run()
    with pytest.raises(RuntimeError, match="unreconciled"):
        session.save()
    assert Session.inspect(session.root)["totals"]["runs"] == 0


def test_concurrent_discovery_identity_conflict(monkeypatch):
    from threading import Barrier
    from tl_experimental import Principle, Budget, run_works
    a, b = Disciple("A"), Disciple("B")
    system = TLSystem(Mission("E"), Problem("P"), disciples=[a, b])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    system.add_object(p)
    obj = Principle(2)
    barrier = Barrier(2)
    def operation(data, config):
        barrier.wait(timeout=5)
        return {"tl_discoveries": [obj]}
    monkeypatch.setattr(OperationRef, "resolve", lambda self: operation)
    works = [Work(PracticeInstance(p, d.id, PracticalFramework()), 1) for d in (a, b)]
    budget = Budget()
    reports = run_works(system, works, Resources(), budget, max_workers=2)
    assert budget.completed == budget.failed == 1
    assert sum(o.id == obj.id for o in system.objects) == 1
    assert sum(bool(system.objects_for(d.id, Principle)) for d in (a, b)) == 1



def test_failed_serialization_does_not_publish_heritage(tmp_path):
    from tl_experimental import Principle
    session = create(tmp_path / "serialization")
    session.run(max_runs=1)
    manifest = session.tradition.root / "manifest.json"
    previous = manifest.read_bytes()
    result = next(iter(session.latest.values()))
    obj = Principle("new candidate")
    session.system.register_acquisition(result.disciple_id, obj, result=result)
    session.tradition.preserve_object(session.system, obj, authors=(result.disciple_id,),
                                      activity=result.instance_id)
    session.resources.add("unserializable", lambda: None)
    with pytest.raises(TypeError, match="serializable"):
        session.save()
    assert manifest.read_bytes() == previous


def test_commit_failure_requires_reconciliation_even_in_original_process(tmp_path, monkeypatch):
    from tl_experimental import session as module
    session = create(tmp_path / "failed_commit")
    write = module._write_checkpoint
    calls = 0

    def fail_second(*args):
        nonlocal calls
        calls += 1
        if calls == 2:
            raise OSError("injected commit failure")
        return write(*args)

    monkeypatch.setattr(module, "_write_checkpoint", fail_second)
    with pytest.raises(OSError, match="injected"):
        session.run(max_runs=1)
    assert session.totals["runs"] == 1
    assert Session.inspect(session.root)["totals"]["runs"] == 0
    with pytest.raises(RuntimeError, match="interrupted"):
        session.save()
    recovered = Session.reconcile(session.root, trusted=True, effects_checked=True,
                                  note="Test adapter has no external side effects")
    recovered.run()
    assert recovered.totals["runs"] == 3


def test_manifest_publication_failure_recovers_committed_checkpoint(tmp_path, monkeypatch):
    from tl_experimental import Principle, Tradition
    session = create(tmp_path / "projection")
    session.run(max_runs=1)
    manifest = session.tradition.root / "manifest.json"
    previous = manifest.read_bytes()
    result = next(iter(session.latest.values()))
    obj = Principle("new candidate")
    session.system.register_acquisition(result.disciple_id, obj, result=result)
    session.tradition.preserve_object(session.system, obj, authors=(result.disciple_id,),
                                      activity=result.instance_id)
    with monkeypatch.context() as patch:
        def fail(*args):
            raise OSError("manifest projection failed")
        patch.setattr(Tradition, "save", fail)
        with pytest.raises(OSError, match="projection"):
            session.save()
    assert manifest.read_bytes() == previous
    with pytest.raises(RuntimeError, match="interrupted"):
        session.save()
    restored = Session.reconcile(session.root, trusted=True, effects_checked=True,
                                  note="Only local projection failed")
    assert restored.tradition.object(obj.id).knowledge == obj.knowledge
    assert Tradition.load(restored.tradition.root).object(obj.id).knowledge == obj.knowledge
    assert not restored.interruption_marker.exists()
