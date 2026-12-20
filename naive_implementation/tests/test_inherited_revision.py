from dataclasses import replace
import pytest

from tl_experimental import *


def fixture():
    d = Disciple("D")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    s.add_object(p)
    prior = Principle({"direction": "old"})
    s.register_acquisition(d.id, prior)
    request = PracticeRequest(p, d.id, PracticalFramework(), object_ids=(prior.id,))
    return s, d, prior, request


def test_transformation_is_registered_and_preserved(monkeypatch, tmp_path):
    s, d, prior, request = fixture()
    new = Principle({"direction": "new"})
    discovery = Message("additional content")
    monkeypatch.setattr(OperationRef, "resolve", lambda self: lambda data, config: {
        "tl_used_objects": [prior.id],
        "tl_transformations": [(prior.id, new)],
        "tl_discoveries": [discovery],
    })
    result = realize(s, request, Resources(), Budget())
    assert result.status == "completed"
    assert s.objects_for(d.id) == (prior, discovery, new)
    assert prior.knowledge == {"direction": "old"}
    assert any(e.operation == "object_transformed" and e.subjects ==
               (result.instance_id, d.id, prior.id, new.id) for e in s.history)
    h = Tradition(tmp_path)
    assert h.preserve_productions(s, result) == (discovery.id, new.id)
    h.save()
    h = Tradition.load(tmp_path)
    record = next(row for row in h.object_contributions if row["reference"] == new.id)
    assert record["derived_from"] == prior.id
    assert record["activity"] == result.instance_id
    assert h.dependencies(new.id)["external_unresolved"] == (prior.id,)
    assert not h.integrated


@pytest.mark.parametrize("failure", ["not_used", "other_type", "unknown", "duplicate", "malformed"])
def test_invalid_revision_rejects_complete_batch(monkeypatch, failure):
    s, d, prior, request = fixture()
    new = Principle("new")
    discovery = Message("unrelated")
    used = [prior.id]
    revision = [(prior.id, new)]
    if failure == "not_used":
        used = []
    elif failure == "other_type":
        revision = [(prior.id, Message("wrong type"))]
    elif failure == "unknown":
        revision = [("unknown", new)]
    elif failure == "duplicate":
        revision = [(prior.id, new), (prior.id, new)]
    else:
        revision = ["bad"]
    monkeypatch.setattr(OperationRef, "resolve", lambda self: lambda data, config: {
        "tl_used_objects": used, "tl_transformations": revision,
        "tl_discoveries": [discovery],
    })
    result = realize(s, request, Resources(), Budget())
    assert result.status == "failed"
    assert s.objects_for(d.id) == (prior,)
    assert discovery not in s.objects
    assert not any(e.operation in ("object_discovered", "object_transformed") for e in s.history)


def test_d2_revises_and_enriches_d3(tmp_path):
    from examples.inherited_revision import run
    report = run(tmp_path)
    assert report["winner"] == min(report["validation"], key=report["validation"].get)
    assert report["validation"][report["winner"]] < report["baseline"]
    assert report["winner"] == "quadratic"  # Expected for this fixed-seed synthetic fixture.
    h, s = report["heritage"], report["system"]
    assert set(h.integrated) == set(report["old_refs"] + report["new_refs"])
    revisions = [row for row in h.object_contributions if row["reference"] in report["new_refs"]]
    assert {row["derived_from"] for row in revisions} == {*report["old_refs"], None}
    assert {row["activity"] for row in revisions} == {report["candidates"][report["winner"]].instance_id}
    assert all(row["authors"] == [report["d2"].id] for row in revisions)
    assert len(report["rejected"]) == 6
    assert report["outside"].status == "failed"
    assert report["third"].output["original_training_count"] == 0
    assert report["third"].output["synthetic_training_count"] == 16
    assert set(report["third"].output["tl_used_objects"]) == set(report["new_refs"])
    assert (report["first"].disciple_id, report["d2"].id) in s.filiations
    assert (report["d2"].id, report["d3"].id) in s.filiations
    for ref in report["new_refs"]:
        assert any(e.operation == "content_offered"
                   and e.subjects[1:] == (report["d2"].id, report["d3"].id, ref)
                   for e in s.history)
    assert report["d3_validation_mse"] == pytest.approx(report["validation"][report["winner"]])
    assert h.verify() == {"missing_or_invalid": (), "external_unresolved": ()}
    prior = next(h.object(ref) for ref in report["old_refs"] if isinstance(h.object(ref), Principle))
    revised = next(h.object(ref) for ref in report["new_refs"] if isinstance(h.object(ref), Principle))
    assert prior.knowledge["family"] == "affine"
    assert revised.knowledge["family"] == "quadratic"
    assert revised.knowledge["shape"] == "nonmonotonic"
    assert report["test_mse_d3"] < report["test_mse_inherited"]


def test_corrupted_new_data_cannot_force_revision(tmp_path):
    from examples.inherited_revision import run
    report = run(tmp_path, new_label_shift=1000.0)
    assert report["winner"] is None
    assert report["third"] is None
    assert all(value >= report["baseline"] for value in report["validation"].values())
    assert set(report["heritage"].integrated) == set(report["old_refs"])
    # M -> D1 and D1 -> D2 already exist; no D2 -> D3 link.
    assert len(report["system"].filiations) == 2
    assert not any(actor.name == "D3" for actor in report["system"].actors)
    assert len(report["heritage"].object_contributions) == 11
    assert all(not row["integrated"] for row in report["heritage"].object_contributions
               if row["reference"] not in report["old_refs"])


def test_revision_batch_identity_conflict(monkeypatch):
    s, d, prior, request = fixture()
    new = Principle("new")
    monkeypatch.setattr(OperationRef, "resolve", lambda self: lambda data, config: {
        "tl_used_objects": [prior.id], "tl_transformations": [(prior.id, new)],
        "tl_discoveries": [new],
    })
    result = realize(s, request, Resources(), Budget())
    assert result.status == "failed"
    assert s.objects_for(d.id) == (prior,)


def test_transformation_survives_checkpoint(tmp_path):
    import numpy as np
    from examples.operating_heritage import resources
    from examples.inherited_revision import activity
    d = Disciple("D")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), disciples=[d])
    p = Practice(operations=OperationRef(activity.__module__, activity.__name__))
    s.add_object(p)
    prior = Principle({"kind": "relation_hypothesis", "family": "affine"})
    pairs = Message({"kind": "estimated_pairs", "x": [[-2], [-1]], "y": [4, 1]})
    s.register_acquisition(d.id, prior)
    s.register_acquisition(d.id, pairs)
    data = {"x_new": [[1], [2]], "y_new": [1, 4], "x_eval": [[0]],
            "proposals": np.linspace(-2, 2, 5).reshape(-1, 1)}
    req = PracticeRequest(p, d.id, PracticalFramework(tuple(data)),
                          configuration={"mode": "revise", "family": "quadratic"},
                          object_ids=(prior.id, pairs.id))
    session = Session(tmp_path, s, [Work(req, 1)], resources(**data))
    session.save()
    restored = Session.load(tmp_path, trusted=True)
    restored.run()
    result = next(iter(restored.latest.values()))
    refs = restored.tradition.preserve_productions(restored.system, result)
    restored.save()
    after = Session.load(tmp_path, trusted=True)
    assert len(refs) == 3
    assert {row["derived_from"] for row in after.tradition.object_contributions} == {None, prior.id, pairs.id}
    assert after.totals["runs"] == 1
