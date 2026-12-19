from threading import Barrier
from tl_experimental import *
from tl_experimental.guidance import Intervention
from tl_experimental.scheduler import Work, run_works


def test_concurrent_cycles_guidance_and_failure(monkeypatch):
    from tl_experimental import scheduler
    m, a, b, c = Master("M"), Disciple("A"), Disciple("B"), Disciple("C")
    s = TLSystem(Mission("Explore"), Problem("Unknown"), master=m, disciples=[a,b,c])
    s.relate(m.id, [a.id,b.id,c.id])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "informed_mean"))
    bad = Practice(operations=OperationRef("tl_experimental.demo_operations", "fail"))
    s.add_object(p)
    s.add_object(bad)
    r = Resources()
    r.add("observations", [2,4], shared=True)
    frame = PracticalFramework(("observations",))
    barrier = Barrier(2, timeout=5)
    original = scheduler.realize
    seen = set()
    def synchronized(system, instance, resources, budget):
        if instance.disciple_id in (a.id,b.id) and instance.disciple_id not in seen:
            seen.add(instance.disciple_id)
            barrier.wait()
        return original(system, instance, resources, budget)
    monkeypatch.setattr(scheduler, "realize", synchronized)
    def regulate(result, examination):
        if examination == 3:
            return Intervention(contents=(Principle(2),), changes={"configuration":{"offset":1}})
        return Intervention(stop=True)
    reports = run_works(s, [
        Work(PracticeInstance(p,a.id,frame), 3,m,lambda result: result.output,regulate),
        Work(PracticeInstance(p,b.id,frame), 1),
        Work(PracticeInstance(bad,c.id,frame), 1),
    ],r,Budget(),max_workers=2)
    assert [x.output for x in reports[0].results] == [3,6]
    assert reports[1].results[0].output == 3
    assert reports[2].error
    assert p.configuration is None
    assert any(e.operation == "content_offered" for e in s.history)
