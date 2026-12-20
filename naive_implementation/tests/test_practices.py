import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
import pytest
from tl_experimental import Mission, Problem, TLSystem, Disciple, Practice
from tl_experimental.execution import OperationRef, PracticalFramework, PracticeInstance, realize
from tl_experimental.resources import Resources, Budget
from tl_experimental.persistence import save_practice, load_practice, save_journal


def setup(name="D"):
    d = Disciple(name)
    s = TLSystem(Mission("Explore"), Problem("Unknown"), disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    s.add_object(p)
    r = Resources()
    r.add("observations", [2, 4], shared=True)
    return s, d, p, r


def test_cross_process_reuse(tmp_path):
    s, d, p, r = setup()
    result = realize(s, PracticeInstance(p, d.id, PracticalFramework(("observations",))), r, Budget())
    assert result.output == 3 and result.status == "completed"
    path = tmp_path / "practice.json"
    save_practice(p, path)
    code = """
import sys
from tl_experimental import *
from tl_experimental.execution import *
from tl_experimental.resources import *
from tl_experimental.persistence import *
p = load_practice(sys.argv[1])
d = Disciple('new')
s = TLSystem(Mission('Explore'), Problem('Unknown'), disciples=[d])
s.add_object(p)
r = Resources()
r.add('observations', [6, 8], shared=True)
result = realize(s, PracticeInstance(p, d.id, PracticalFramework(('observations',))), r, Budget())
assert result.status == 'completed' and result.output == 7
print(p.id, d.id)
"""
    out = subprocess.check_output([sys.executable, "-c", code, str(path)], text=True).split()
    assert out[0] == p.id and out[1] != d.id
    save_journal(s, tmp_path / "journal.json")
    assert json.loads((tmp_path / "journal.json").read_text())["payload"]["events"][-1]["operation"] == "practice_completed"


def test_resource_isolation():
    r = Resources()
    original = {"x": [1]}
    r.add("shared", original, shared=True)
    r.add("private", original)
    original["x"].append(2)
    with pytest.raises(TypeError):
        r.access("shared")["x"] = ()
    private = r.access("private")
    private["x"].append(3)
    assert r.access("private") == {"x": [1]}
    assert r.access("shared")["x"] == (1,)


def test_budget_atomic_reservation():
    b = Budget(max_runs=3)
    def attempt(_):
        try:
            b.reserve()
            return True
        except RuntimeError:
            return False
    with ThreadPoolExecutor(max_workers=8) as pool:
        assert sum(pool.map(attempt, range(30))) == 3
    assert b.runs == 3


def test_integrity_and_unsupported_values(tmp_path):
    _, _, p, _ = setup()
    path = tmp_path / "p.json"
    save_practice(p, path)
    with pytest.raises(TypeError):
        save_practice(Practice(operations=lambda: None), path)
    assert load_practice(path).id == p.id
    doc = json.loads(path.read_text())
    doc["payload"]["schema"] = 2
    path.write_text(json.dumps(doc))
    with pytest.raises(ValueError):
        load_practice(path)


def test_failure_and_missing_dependency():
    s, d, _, r = setup()
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "fail"))
    s.add_object(p)
    b = Budget()
    result = realize(s, PracticeInstance(p, d.id, PracticalFramework()), r, b)
    assert result.status == "failed" and b.runs == 1
    p2 = Practice(operations=OperationRef("missing_tl_module", "run"))
    s.add_object(p2)
    with pytest.raises(ModuleNotFoundError):
        realize(s, PracticeInstance(p2, d.id, PracticalFramework()), r, b)
    assert b.runs == 1


def test_local_revision_lineage():
    from tl_experimental import (Practice, PracticeRequest, PracticalFramework,
        Disciple, Master, Mission, Problem, TLSystem, revise_request,
        practice_lineage, DecisionSequence)
    d = Disciple("D")
    s = TLSystem(Mission("E","P"),Problem("unknown"),master=Master("M"),disciples=[d])
    p = Practice(configuration={"rate":1},criterion="old")
    s.add_object(p)
    r = PracticeRequest(p,d.id,PracticalFramework())
    q = revise_request(s,r,changes={"criterion":"new"},configuration={"rate":2})
    assert q.practice.criterion == "new"
    assert p.criterion == "old"
    assert practice_lineage(s,q.practice) == (p.id,q.practice.id)
    z = revise_request(s,q,configuration={"rate":3})
    assert z.practice is q.practice and z.id != q.id
    seq = DecisionSequence((lambda s,r,a,e: revise_request(s,r,configuration={"rate":4}),
                            lambda s,r,a,e: r))
    assert seq(s,z,None,None).configuration["rate"] == 4


def test_native_component_references(tmp_path):
    from tl_experimental import ComponentFactory, ComponentResource
    from tl_experimental.execution import resolve_component
    s,d,p,r = setup()
    factory = ComponentFactory(OperationRef("builtins","dict"),kwargs={"alpha":2})
    assert resolve_component(factory,r) == {"alpha":2}
    assert resolve_component(factory,r) is not resolve_component(factory,r)
    assert resolve_component(ComponentResource("observations"),r) == (2,4)
    p = p.adapt(model=factory,methods=ComponentResource("observations"))
    path = tmp_path / "native.json"
    save_practice(p,path)
    restored = load_practice(path)
    assert restored.model == factory
    assert restored.methods == p.methods
