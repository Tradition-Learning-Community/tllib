"""One local promotion, recruitment and inheritance without a generation barrier."""
from tempfile import TemporaryDirectory
from pathlib import Path

import numpy as np

from tl_experimental import (
    Budget, Disciple, Master, Message, Mission, OperationRef, PracticalFramework,
    Practice, PracticeInstance, Problem, Resources, TLSystem, Tradition, Work,
    Intervention, guide, run_works,
)


def run(root):
    m, a, b, c = Master("M0"), Disciple("D1"), Disciple("D2"), Disciple("D3")
    system = TLSystem(Mission("Estimate a response"), Problem("Unknown relation"),master=m)
    system.recruit(m,(a,b))
    system.set_cohort("initial work",(a.id,b.id))
    system.relate(a.id,b.id,context="peer work")
    system.set_generation("initial candidates",(a.id,b.id))
    p = Practice(operations=OperationRef("tl_experimental.learning","fit_predict"),
                 model=OperationRef("sklearn.linear_model","LinearRegression"),
                 criterion=OperationRef("sklearn.metrics","mean_squared_error"))
    system.add_object(p)
    frame = PracticalFramework(("x_train","y_train","x_eval","y_eval"))
    resources = Resources()
    for name,value in {"x_train":[[0],[1],[2]],"y_train":[1,3,5],
                       "x_eval":[[-1]],"y_eval":[-1]}.items():
        resources.add(name,value)
    tradition = Tradition(Path(root)/"heritage")

    def continue_from(system, result, report):
        # This policy is declared once; other participants keep their own rhythm.
        if result.disciple_id != a.id or system.is_master(a):
            return ()
        proposals = [[3],[4],[5]]
        pairs = {"x":proposals, "y":result.output["model"].predict(proposals).tolist()}
        artifact = tradition.preserve_value(system,result,pairs,dependencies=("x_train","y_train"),
                                            purpose="Estimated regression pairs")
        def examine(item):
            data = tradition.value(item.id,integrated_only=False)
            return {"accepted": bool(np.isfinite(data["y"]).all() and
                                     len(data["x"]) == len(data["y"]))}
        if not tradition.examine(system,artifact.id,m,examine)["decision"]["accepted"]:
            return ()
        tradition.integrate(system,artifact.id)
        tradition.save()
        # Explicit illustrative criterion on independent labelled evaluation input.
        # It is not the scientific mastery or community-validation mechanism.
        relay = system.promote_experimentally(
            a,m,result,aspirants=(c,),
            policy=lambda r: {"accepted":r.output["score"] < 1e-8,
                              "origin_agrees":True,"reason":"demonstration regression criterion"}
        )
        if relay is None:
            return ()
        system.recruit(relay,(c,))
        system.set_generation("later candidates",(c.id,))
        restored = Tradition.load(tradition.root)
        content = restored.value(artifact.id)
        new_resources = Resources()
        for name,value in {"x_train":content["x"],"y_train":content["y"],
                           "x_eval":[[6],[7]],"y_eval":[13,15]}.items():
            new_resources.add(name,value)
        # Same registered Practice and normal resource access; no special TL learner.
        instance = guide(system,relay,PracticeInstance(p,c.id,frame),
                         Intervention(contents=(Message(content,source=artifact.id),)))
        return (Work(instance,1,master=relay,resources=new_resources),)

    reports = run_works(system,[
        Work(PracticeInstance(p,a.id,frame),2,master=m),
        Work(PracticeInstance(p,b.id,frame),1,master=m),
    ],resources,Budget(),max_workers=2,on_completed=continue_from)
    if any(report.error is not None for report in reports):
        raise RuntimeError([report.error for report in reports])
    # Actual ordinary collaborative calculation on two compatible predictions.
    combined = system.collaborate("initial work",(reports[0].results[0],reports[1].results[0]),
                                  lambda rs: np.mean([r.output["predictions"] for r in rs],axis=0))
    return system,tradition,reports,combined


if __name__ == "__main__":
    with TemporaryDirectory(prefix="tl-relay-") as directory:
        system,tradition,reports,combined = run(directory)
        print("Formation links:",system.filiations)
        print("Collective prediction:",combined.tolist())
        print("Successor predictions:",reports[-1].results[-1].output["predictions"])
