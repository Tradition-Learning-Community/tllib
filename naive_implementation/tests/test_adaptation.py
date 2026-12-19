from tl_experimental import *
from tl_experimental.demo_operations import mean


def test_adaptation_and_realization_record(tmp_path):
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"),
                 configuration={"offset": 0}, model={"name": "A"},
                 criterion="mse", algorithm="example")
    q = p.adapt(configuration={"offset": 2}, model={"name": "B"})
    assert q.id != p.id and q.derived_from == p.id
    assert p.model == {"name": "A"} and p.configuration == {"offset": 0}
    q.model["name"] = "C"
    assert p.model["name"] == "A"
    path = tmp_path / "practice.json"
    save_practice(q, path)
    q = load_practice(path)
    assert q.derived_from == p.id and q.criterion == "mse"
    d = Disciple("D")
    s = TLSystem(Mission("E"), Problem("P"), disciples=[d])
    s.add_object(q)
    r = Resources()
    r.add("observations", [2, 4], shared=True)
    b = Budget()
    i = PracticeInstance(q, d.id, PracticalFramework(("observations",)))
    result = realize(s, i, r, b)
    assert result.output == 5
    save_realization(i, result, b, tmp_path / "run.json")
    record = load_realization(tmp_path / "run.json")
    assert record["result"]["output"] == 5
    assert record["instance"]["practice_id"] == q.id
    assert record["budget"]["completed"] == 1
    assert record["budget"]["runs"] == 1
