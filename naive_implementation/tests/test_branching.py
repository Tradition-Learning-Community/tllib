import pytest

from tl_experimental import *


def test_contextual_examination_does_not_override_other_branch(tmp_path):
    m, a, b = Master("M"), Disciple("A"), Disciple("B")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), master=m)
    s.recruit(m, (a, b))
    obj = Principle("candidate")
    s.register_acquisition(a.id, obj)
    h = Tradition(tmp_path)
    ref = h.preserve_object(s, obj, authors=(a.id,), activity="fixture")
    h.examine(s, ref, m, lambda _: {"accepted": True}, scope="left")
    h.examine(s, ref, m, lambda _: {"accepted": False}, scope="right")
    h.integrate(s, ref, scope="left")
    assert h.integrated_in("left") == (ref,)
    assert h.integrated_in("right") == ()
    assert h.integrated_in() == ()
    with pytest.raises(ValueError, match="Accepted"):
        h.integrate(s, ref, scope="right")
    h.save()
    restored = Tradition.load(tmp_path)
    assert restored.integrated == (ref,)
    assert restored.integrated_in("left") == (ref,)
    assert restored.mobilize_object(s, ref, b, mode="internal", scope="left").id == ref
    for scope in ("right", None):
        with pytest.raises(ValueError, match="Integrated"):
            restored.mobilize_object(s, ref, b, mode="internal", scope=scope)
    assert restored.uses[-1]["scope"] == "left"


def test_branches_and_joint_descendant(tmp_path):
    from examples.branching_heritage import run
    report = run(tmp_path)
    h, s = report["heritage"], report["system"]
    assert len(h.integrated) == 4
    assert h.integrated_in() == ()
    for scope, opposite in (("left", "right"), ("right", "left")):
        assert set(h.integrated_in(scope)) == set(report["refs"][scope])
        assert report["examinations"][scope][scope]["accepted"]
        assert not report["examinations"][scope][opposite]["accepted"]
        parent, child = report["parents"][scope], report["children"][scope]
        assert (parent.id, child.id) in s.filiations
        assert (parent.id, report["joint"].id) in s.filiations
        result = report["reports"][child.id].results[0]
        assert result.output["original_training_count"] == 0
        assert result.output["synthetic_training_count"] == 8
        assert set(result.output["tl_used_objects"]) == set(report["refs"][scope])
    joint = report["reports"][report["joint"].id].results[0]
    assert joint.output["original_training_count"] == 0
    assert joint.output["synthetic_training_count"] == 16
    assert set(joint.output["tl_used_objects"]) == set(h.integrated)
    assert report["test_mse"]["joint"] == pytest.approx(
        (report["test_mse"]["left"] + report["test_mse"]["right"]) / 2)
    assert len(report["rejected"]) == 4
    assert report["outside"].status == "failed"
    assert "Uncovered" in report["outside"].error
    assert h.verify() == {"missing_or_invalid": (), "external_unresolved": ()}


def test_child_starts_before_other_parent_finishes(monkeypatch, tmp_path):
    from threading import Barrier, Event
    from examples import branching_heritage as example
    original = example.activity
    parents_started = Barrier(2, timeout=5)
    child_started = Event()
    def gated(data, config):
        scope = config.get("scope")
        if scope in ("left", "right"):
            parents_started.wait()
            if scope == "right" and not child_started.wait(timeout=5):
                raise RuntimeError("Unexpected generation barrier")
        else:
            objects = config.get("tl_associated_contents", ())
            scopes = {obj.knowledge["scope"] if isinstance(obj, Principle)
                      else obj.content["scope"] for obj in objects}
            if scopes == {"left"}:
                child_started.set()
        return original(data, config)
    monkeypatch.setattr(example, "activity", gated)
    report = example.run(tmp_path)
    assert child_started.is_set()
    assert all(r.error is None for r in report["reports"].values())
    events = report["system"].history
    left_child = report["reports"][report["children"]["left"].id].results[0].instance_id
    right_parent = report["reports"][report["parents"]["right"].id].results[0].instance_id
    left_started = next(i for i, e in enumerate(events)
                        if e.operation == "practice_started" and e.subjects[0] == left_child)
    right_finished = next(i for i, e in enumerate(events)
                          if e.operation == "practice_completed" and e.subjects[0] == right_parent)
    assert left_started < right_finished


def test_failed_branch_does_not_stop_other(monkeypatch, tmp_path):
    from examples import branching_heritage as example
    original = example.activity
    def broken(data, config):
        if config.get("scope") == "right":
            raise ValueError("Injected operation failure")
        return original(data, config)
    monkeypatch.setattr(example, "activity", broken)
    report = example.run(tmp_path)
    right = report["reports"][report["parents"]["right"].id]
    assert right.error and "Injected operation failure" in right.error
    assert report["reports"][report["children"]["left"].id].error is None
    assert report["children"]["right"].id not in report["reports"]
    assert report["joint"].id not in report["reports"]
    assert set(report["heritage"].integrated_in("left")) == set(report["refs"]["left"])


def test_scoped_artifacts_and_reporting(tmp_path):
    from tl_experimental.reporting import snapshot, export_report
    m, d = Master("M"), Disciple("D")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), master=m)
    s.recruit(m, (d,))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    s.add_object(p)
    r = Resources()
    r.add("observations", [1, 3])
    result = realize(s, PracticeRequest(p, d.id, PracticalFramework(("observations",))), r, Budget())
    session = Session(tmp_path / "session", s)
    h = session.tradition
    a = h.preserve_value(s, result, {"mean": result.output})
    h.examine(s, a.id, m, lambda _: {"accepted": True}, scope="local")
    h.examine(s, a.id, m, lambda _: {"accepted": False}, scope="other")
    h.integrate(s, a.id, scope="local")
    assert h.value(a.id, scope="local") == {"mean": 2.0}
    for scope in (None, "other"):
        with pytest.raises(ValueError, match="Integrated"):
            h.value(a.id, scope=scope)
    for scope in ("", [], " "):
        with pytest.raises(ValueError, match="Scope"):
            h.integrated_in(scope)
    session.save()
    restored = Session.load(session.root, trusted=True)
    report = snapshot(restored)
    assert report["contributions"][0]["integration_scopes"] == ["local"]
    assert [(row["scope"], row["decision"]["accepted"])
            for row in report["heritage_examinations"]] == [("local", True), ("other", False)]
    root = export_report(report, tmp_path / "export")
    assert (root / "heritage_examinations.csv").exists()


def test_scoped_manifest_rejects_invalid_provenance(tmp_path):
    import json
    from tl_experimental.persistence import _write
    d = Disciple("D")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), disciples=[d])
    obj = Principle("candidate")
    s.register_acquisition(d.id, obj)
    h = Tradition(tmp_path)
    ref = h.preserve_object(s, obj, authors=(d.id,), activity="fixture")
    h.examine(s, ref, d, lambda _: {"accepted": True}, scope="a")
    h.integrate(s, ref, scope="a")
    h.save()
    path = h.root / "manifest.json"
    payload = json.loads(path.read_text())["payload"]
    payload["scoped_integrated"]["a"][ref]["scope"] = "b"
    _write(path, payload)
    with pytest.raises(ValueError, match="provenance"):
        Tradition.load(h.root)
