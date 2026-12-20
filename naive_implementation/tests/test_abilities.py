from types import SimpleNamespace
from tl_experimental import (Capacity, Property, examine_possibility,
    examine_manifestation, propose_competence)


class System:
    def __init__(self,c):
        self.c = c
        self._observations = []
    def objects_for(self,actor,kind):
        return (self.c,)
    def has_completed(self,result):
        return result.status == "completed"
    def record_observation(self,result,observation,**kwargs):
        self._observations.append(dict(actor_id=result.disciple_id,observation=observation))
    def register_acquisition(self,actor,obj,**kwargs):
        return obj


def test_potential_and_manifestation():
    c = Capacity(Property(lambda b,w:b==w))
    s = System(c)
    assert examine_possibility(s,"d",c,2,[1]).conclusion is None
    assert examine_possibility(s,"d",c,2,[1],exhaustive=True).conclusion is False
    assert examine_possibility(s,"d",c,2,[1,2]).conclusion is True
    r = SimpleNamespace(disciple_id="d",instance_id="r",status="completed")
    assert propose_competence(s,r,c,context=2,mastery="m",decide=lambda e,w:True) is None
    assert examine_manifestation(s,r,c,context=2,extract=lambda r:2).conclusion is True
    assert propose_competence(s,r,c,context=2,mastery="m",decide=lambda e,w:False) is None
    candidate = propose_competence(s,r,c,context=2,mastery="m",decide=lambda e,w:True)
    assert candidate.examination[0].capacity_id == c.id


def test_repeated_manifestations():
    from tl_experimental import Manifestation, RepeatedManifestations
    policy = RepeatedManifestations(2)
    a = Manifestation("c","d","a","scope",True)
    b = Manifestation("c","d","b","scope",True)
    other = Manifestation("c","d","b","other",True)
    conflict = Manifestation("c","d","b","scope",False)
    assert not policy((a,a),"scope")
    assert not policy((a,other),"scope")
    assert policy((a,b),"scope")
    assert not policy((a,b,conflict),"scope")
