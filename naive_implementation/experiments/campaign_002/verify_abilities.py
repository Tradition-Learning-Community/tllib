"""Synthetic integration probe; no Fashion-MNIST training or final test."""
from tl_experimental import (Mission, Problem, Master, Disciple, TLSystem,
    Practice, PracticeRequest, PracticalFramework, OperationRef, Resources,
    Budget, Work, run_works, Capacity, Competence)
from experiments.campaign_002.abilities import ability_decision, validation_examination


def activity(data, config):
    return {"predictions":[0,1,1,0], "shifted":[0,1,0,0]}


def evaluate(result):
    return validation_examination([0,1,1,0], result.output["predictions"],
                                  [result.output["shifted"]])


def verify():
    m,d = Master("M"),Disciple("D")
    system = TLSystem(Mission("Classification"),Problem("Unknown relation"),
                      master=m,disciples=[d])
    p = Practice(operations=OperationRef("experiments.campaign_002.verify_abilities","activity"))
    system.add_object(p)
    policy = ability_decision(context="synthetic-validation-v1",
        accuracy_threshold=.9,robustness_threshold=.7,minimum=2)
    work = Work(PracticeRequest(p,d.id,PracticalFramework(())),cycles=3,
                evaluate=evaluate,decide=policy)
    report = run_works(system,[work],Resources(),Budget(),max_workers=1)[0]
    assert report.error is None, report.error
    assert len(report.results)==3
    assert len(system.objects_for(d.id,Capacity))==2
    assert len(system.objects_for(d.id,Competence))==2
    assert all(len(c.examination)==2 for c in system.objects_for(d.id,Competence))
    print("Synthetic ability integration passed")


if __name__ == "__main__":
    verify()
