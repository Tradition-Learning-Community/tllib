from threading import Event
from dataclasses import replace

import pytest

from examples.relay_cascade import run
from tl_experimental import (
    Budget, Disciple, Master, Mission, OperationRef, PracticalFramework,
    Practice, PracticeInstance, Problem, Resources, TLSystem, realize,
)


def test_membership_and_historical_links():
    m,n = Master("M"),Master("N")
    a,b,c = Disciple("A"),Disciple("B"),Disciple("C")
    s = TLSystem(Mission("E"),Problem("P"),master=m)
    s.add_actor(n)
    s.recruit(m,(a,b))
    s.recruit(n,(b,c))
    assert len(s.actors) == 5
    assert s.filiations == ((m.id,a.id),(m.id,b.id),(n.id,b.id),(n.id,c.id))
    assert not s.generations and not s.cohorts
    s.set_cohort("one",(a.id,b.id))
    s.set_cohort("two",(b.id,c.id))
    s.set_generation("proposed",(a.id,b.id,c.id))
    with pytest.raises(ValueError,match="Disciples"):
        s.set_cohort("invalid",(m.id,))
    with pytest.raises(ValueError,match="identity"):
        s.recruit(m,(Disciple("conflicting",id=b.id),))
    s.remove_actor(b.id)
    assert s.cohorts == {"one":(a.id,),"two":(c.id,)}
    assert s.generations["proposed"] == (a.id,b.id,c.id)
    assert s.descendants(m.id) == (a.id,b.id)
    assert s.descendants(n.id) == (b.id,c.id)
    assert all(b.id not in r.target_ids for r in s.relations)


def test_explicit_relay_decision_and_identity():
    m,n = Master("M"),Master("N")
    d,c = Disciple("D"),Disciple("C")
    s = TLSystem(Mission("E"),Problem("P"),master=m)
    s.add_actor(n)
    s.recruit(m,(d,))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    s.add_object(p)
    r = Resources()
    r.add("observations",[1,3])
    frame = PracticalFramework(("observations",))
    result = realize(s,PracticeInstance(p,d.id,frame),r,Budget())
    approve = lambda result: {"accepted":True,"origin_agrees":True}
    with pytest.raises(ValueError,match="formation"):
        s.promote_experimentally(d,n,result,aspirants=(c,),policy=approve)
    with pytest.raises(ValueError,match="aspirant"):
        s.promote_experimentally(d,m,result,aspirants=(),policy=approve)
    with pytest.raises(ValueError,match="activity"):
        s.promote_experimentally(d,m,replace(result,instance_id="unrecorded"),
                                 aspirants=(c,),policy=approve)
    denied = s.promote_experimentally(d,m,result,aspirants=(c,),
                                      policy=lambda _:{"accepted":True,"origin_agrees":False})
    assert denied is None and not s.is_master(d)
    with pytest.raises(ValueError,match="Master role"):
        s.recruit(d,(c,))
    relay = s.promote_experimentally(d,m,result,aspirants=(c,),policy=approve)
    assert relay is d
    assert s.masters == (m,n,d)
    assert c not in s.actors and not s.generations and not s.cohorts
    assert realize(s,PracticeInstance(p,d.id,frame),r,Budget()).status == "completed"


def test_cascade_reuses_heritage_while_peer_is_still_running(tmp_path,monkeypatch):
    from tl_experimental import scheduler

    original = scheduler.realize
    peer_started, successor_started = Event(),Event()
    def local_realize(system,instance,resources,budget):
        actor = next(a for a in system.actors if a.id == instance.disciple_id)
        if actor.name == "D2":
            peer_started.set()
            assert successor_started.wait(5), "a generation barrier blocked recruitment"
        elif actor.name == "D1" and not system.is_master(actor):
            assert peer_started.wait(5)
        elif actor.name == "D3":
            successor_started.set()
        return original(system,instance,resources,budget)
    monkeypatch.setattr(scheduler,"realize",local_realize)
    s,h,reports,combined = run(tmp_path)
    a,b,c = [report.disciple_id for report in reports]
    assert [len(report.results) for report in reports] == [2,1,1]
    assert reports[2].results[0].output["predictions"] == pytest.approx([13,15])
    assert reports[0].results[0].practice_id == reports[2].results[0].practice_id
    assert combined.tolist() == pytest.approx([-1])
    origin,relay = s.masters
    assert relay.id == a
    assert s.filiations == ((origin.id,a),(origin.id,b),(a,c))
    assert s.descendants(origin.id) == (a,b,c)
    assert s.generations == {"initial candidates":(a,b),"later candidates":(c,)}
    assert len(h.integrated) == 1
    assert any(event.operation == "cohort_collaborated" for event in s.history)
    assert any(event.operation == "content_offered" and event.subjects[1:3] == (a,c)
               for event in s.history)
    s.remove_actor(a)
    assert s.filiations == ((origin.id,a),(origin.id,b),(a,c))
    assert s.cohorts["initial work"] == (b,)
    assert h.value(h.integrated[0])["y"] == pytest.approx([7,9,11])


def test_several_relays_and_cascade_without_fixed_generation_levels():
    m = Master("M")
    a,b,c,d,e = (Disciple(name) for name in "ABCDE")
    s = TLSystem(Mission("E"),Problem("P"),master=m)
    s.recruit(m,(a,b))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    s.add_object(p)
    r = Resources()
    r.add("observations",[2,4])
    frame = PracticalFramework(("observations",))
    budget = Budget()
    # Multiple independent relay decisions, with no automatic generation assignment.
    policy = lambda result: {"accepted":result.output == 3,"origin_agrees":True}
    for origin, candidate, aspirant in ((m,a,c),(m,b,d),(a,c,e)):
        result = realize(s,PracticeInstance(p,candidate.id,frame),r,budget)
        relay = s.promote_experimentally(candidate,origin,result,aspirants=(aspirant,),
                                         policy=policy)
        assert relay is candidate
        s.recruit(relay,(aspirant,))
    assert s.descendants(a.id) == (c.id,e.id)
    assert s.descendants(b.id) == (d.id,)
    assert not s.generations
    # An explicit contextual grouping can cross branches and depths.
    s.set_generation("candidate group",(c.id,d.id,e.id))
    assert s.generations["candidate group"] == (c.id,d.id,e.id)
    assert len({actor.id for actor in s.actors}) == 6
