import json
from tl_experimental import TLSystem, Mission, Problem, Master, Disciple, Principle
from tl_experimental.visualization import event_views


def test_live_projection(tmp_path):
    m, d = Master("M"), Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), master=m)
    path = tmp_path / "events.jsonl"
    system.observe_to(path)
    system.recruit(m, (d,))
    p = Principle(2)
    system.register_acquisition(d.id, p)
    system.remove_actor(d.id)
    events = [json.loads(line) for line in path.read_text().splitlines()]
    view = event_views(events)
    assert view["filiations"] == [[m.id, d.id]]
    assert p.id in view["objects"]
    assert any(e["operation"] == "acquisition_registered" for e in view["flows"])
    assert not next(a for a in view["participants"] if a["id"] == d.id)["active"]
    assert len(events) == len(system.history)
