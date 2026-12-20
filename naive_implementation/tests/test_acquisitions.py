from dataclasses import replace
from tl_experimental import *


def test_successive_acquisitions_and_observations(monkeypatch):
    d = Disciple("D")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    s.add_object(p)
    first = Principle(2)
    second = Principle(4)
    def operation(data, config):
        selected = config.get("tl_associated_contents", ())
        if not selected:
            return {"tl_discoveries": [first]}
        return {"value": selected[0].knowledge, "tl_used_objects": [selected[0].id]}
    monkeypatch.setattr(OperationRef, "resolve", lambda self: operation)
    def decide(system, request, result, observation):
        if not request.object_ids:
            system.transform_acquisition(d.id, first.id, second, result=result)
            return replace(request, object_ids=(second.id,))
        return None
    report = run_works(s, [Work(PracticeRequest(p, d.id, PracticalFramework()), 2,
                                evaluate=lambda result: {"observed": True}, decide=decide)],
                       Resources(), Budget(), max_workers=1)[0]
    assert report.error is None
    assert report.results[-1].output["value"] == 4
    assert s.objects_for(d.id, Principle) == (first, second)
    assert len(s.observations) == 2
    copy = s.observations[0]
    copy["observation"]["observed"] = False
    assert s.observations[0]["observation"]["observed"] is True
    assert any(e.operation == "object_use_reported" for e in s.history)
