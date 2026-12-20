from threading import Event as PauseEvent
from tl_experimental import *


def test_automatic_batches_and_pause():
    m,d = Master("M"),Disciple("D")
    s = TLSystem(Mission("E"),Problem("P"),master=m,disciples=[d])
    s.relate(m.id,d.id)
    message = Message(list(range(10)))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    for obj in (message,p):
        s.add_object(obj)
        s.associate(m.id,obj.id)
    stream = batches(available(s,m,Message)[0],fraction=.5)
    r = Resources()
    r.add("observations",[1,3],shared=True)
    frame = PracticalFramework(("observations",))
    pause = PauseEvent()
    def select(system,instance,report):
        return guide(system,m,instance,Intervention(contents=(next(stream),)))
    def evaluate(result):
        pause.set()
        return result.output
    budget = Budget()
    report = run_works(s,[Work(PracticeInstance(p,d.id,frame),2,m,evaluate,select=select)],
                       r,budget,pause=pause)[0]
    assert len(report.results)==1 and report.remaining_cycles==1
    pause.clear()
    resumed = run_works(s,[Work(report.next_instance,report.remaining_cycles,m,select=select)],
                        r,budget,pause=pause)[0]
    assert len(resumed.results)==1 and budget.runs==2
    assert len([e for e in s.history if e.operation=="content_offered"])==2
    assert [x.content for x in batches(message,size=5)] == [tuple(range(5)),tuple(range(5,10))]
