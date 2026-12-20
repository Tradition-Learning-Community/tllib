import pickle
from threading import RLock
from types import SimpleNamespace
import pytest
from tl_experimental import OrientationActivity, DevelopingDecision


def describe(result, examination):
    return examination


def compare(a,b):
    return (a>b)-(a<b)


class System:
    def __init__(self):
        self._lock = RLock()
        self._observations = []
        self.values = []
    def has_completed(self,result):
        return True
    def record_observation(self,result,observation):
        self._observations.append(dict(actor_id=result.disciple_id,observation=observation))
    def objects_for(self,actor,kind):
        return self.values
    def register_acquisition(self,actor,obj,**kwargs):
        self.values.append(obj)
        return obj
    def transform_acquisition(self,actor,previous,obj,**kwargs):
        return self.register_acquisition(actor,obj)


def test_activity_development():
    pytest.importorskip("sklearn")
    system = System()
    policy = pickle.loads(pickle.dumps(OrientationActivity(("x",),"c",describe,compare,1,10)))
    a = SimpleNamespace(instance_id="a",disciple_id="d")
    b = SimpleNamespace(instance_id="b",disciple_id="d")
    c = SimpleNamespace(instance_id="c",disciple_id="d")
    assert policy.observe(system,a,((1,),(1,))) is None
    v = policy.observe(system,b,((2,),(2,)))
    assert v.orientation.preference((2,),(1,)) == 1
    wrapper = DevelopingDecision(policy,lambda system,request,result,exam: request)
    assert wrapper(system,"next",c,((3,),(3,))) == "next"
    assert len(system.values)==2
    assert len(system._observations)==3
    with pytest.raises(ValueError):
        policy.observe(system,c,((3,),(3,)))
