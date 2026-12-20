from dataclasses import replace
import pytest

from examples.operating_heritage import run
from tl_experimental import *


def test_three_operating_mechanisms(tmp_path):
    report = run(tmp_path)
    system = report["system"]
    second = report["second"]
    assert report["mse"]["wrong"] > report["mse"]["baseline"]
    assert report["mse"]["guided"] == pytest.approx(report["mse"]["baseline"])
    assert report["mse"]["inherited"] == pytest.approx(report["mse"]["guided"])
    assert second.output["training_count"] == 10
    assert second.output["original_training_count"] == 0
    assert report["unavailable"].status == "failed"
    assert set(second.output["tl_used_objects"]) == set(report["refs"])
    assert set(report["heritage"].integrated) == set(report["refs"])
    assert (report["first"].disciple_id, second.disciple_id) in system.filiations
    for ref in report["refs"]:
        assert any(e.operation == "object_discovered" and e.subjects ==
                   (report["first"].instance_id, report["first"].disciple_id, ref)
                   for e in system.history)
        assert any(e.operation == "object_use_reported" and e.subjects ==
                   (second.instance_id, second.disciple_id, ref) for e in system.history)


def test_transmission_and_no_config_spoofing(monkeypatch):
    m, d = Master("M"), Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), master=m)
    system.recruit(m, (d,))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    system.add_object(p)
    request = PracticeRequest(p, d.id, PracticalFramework())
    obj = Principle({"value": 2})
    transmitted = guide(system, m, request, Intervention(contents=(obj,)))
    def operation(data, config):
        selected = config["tl_associated_contents"][0]
        assert selected is config["tl_contents"][0]
        selected.knowledge["value"] = 5
        return {"tl_used_objects": [selected.id]}
    monkeypatch.setattr(OperationRef, "resolve", lambda self: operation)
    result = realize(system, transmitted, Resources(), Budget())
    assert result.status == "completed"
    assert obj.knowledge == {"value": 2}
    assert transmitted.object_ids == (obj.id,)
    assert any(e.operation == "object_use_reported" and e.subjects[-1] == obj.id
               for e in system.history)
    with pytest.raises(ValueError, match="Reserved"):
        realize(system, replace(request, configuration={"tl_contents": [obj]}),
                Resources(), Budget())
    with pytest.raises(ValueError, match="already started"):
        realize(system, transmitted, Resources(), Budget())
    with pytest.raises(ValueError, match="associated"):
        realize(system, replace(request, object_ids=("unknown",)), Resources(), Budget())
    # Deselecting an offered object does not force its use.
    monkeypatch.setattr(OperationRef, "resolve", lambda self: lambda data, config:
                        {"used": "tl_contents" in config})
    from uuid import uuid4
    result = realize(system, replace(transmitted, id=str(uuid4()), object_ids=()),
                     Resources(), Budget())
    assert result.output == {"used": False}


def test_invalid_use_cannot_register_discoveries(monkeypatch, tmp_path):
    d = Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    system.add_object(p)
    obj = Principle(2)
    monkeypatch.setattr(OperationRef, "resolve", lambda self: lambda data, config:
                        {"tl_used_objects": ["unselected"], "tl_discoveries": [obj]})
    result = realize(system, PracticeRequest(p, d.id, PracticalFramework()), Resources(), Budget())
    assert result.status == "failed"
    assert obj not in system.objects
    with pytest.raises(ValueError, match="completed"):
        Tradition(tmp_path).preserve_discoveries(system, result)


def test_guided_request_survives_checkpoint(tmp_path):
    from examples.operating_heritage import resources
    m, d = Master("M"), Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), master=m)
    system.recruit(m, (d,))
    p = Practice(operations=OperationRef("examples.operating_heritage", "affine_activity"))
    system.add_object(p)
    obj = Principle("decreasing")
    request = guide(system, m, PracticeRequest(p, d.id, PracticalFramework(
        ("x_train", "y_train", "x_eval"))), Intervention(contents=(obj,)))
    session = Session(tmp_path, system, [Work(request, 1)],
                      resources(x_train=[[0], [1]], y_train=[1, 3], x_eval=[[2]]))
    session.save()
    restored = Session.load(tmp_path, trusted=True)
    restored.run()
    result = next(iter(restored.latest.values()))
    assert result.output["tl_used_objects"] == [obj.id]
    assert result.output["predictions"] == pytest.approx([2])
    assert any(e.operation == "object_use_reported" and e.subjects[-1] == obj.id
               for e in restored.system.history)


def test_preservation_is_explicit_and_attributed(tmp_path, monkeypatch):
    d = Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    system.add_object(p)
    first, second = Principle(2), Message([3, 4])
    monkeypatch.setattr(OperationRef, "resolve", lambda self: lambda data, config:
                        {"tl_discoveries": [first, second]})
    request = PracticeRequest(p, d.id, PracticalFramework())
    result = realize(system, request, Resources(), Budget())
    tradition = Tradition(tmp_path)
    assert tradition.preserve_discoveries(system, result) == (first.id, second.id)
    assert tradition.contributions(author=d.id, activity=request.id) == (first.id, second.id)
    assert not tradition.integrated
    with pytest.raises(ValueError, match="already preserved"):
        tradition.preserve_discoveries(system, result)
    with pytest.raises(ValueError, match="completed"):
        tradition.preserve_discoveries(system, replace(result, instance_id="invented"))
