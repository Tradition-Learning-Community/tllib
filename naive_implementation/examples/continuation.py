"""A three-batch incremental regression, stopped and resumed in another process."""
from dataclasses import replace
import argparse
import json

from tl_experimental import (
    Disciple, Master, Mission, OperationRef, PracticalFramework, Practice,
    PracticeInstance, Problem, Resources, Session, TLSystem, Work,
)


def select_batch(system, instance, report):
    # Cumulative cycle history survives the checkpoint.
    index = len(report.results)
    configuration = dict(instance.configuration, batch_index=index)
    if report.results:
        configuration["model_state"] = report.results[-1].output["model"]
    system._record("batch_selected",instance.disciple_id,str(index))
    return replace(instance,configuration=configuration)


def incremental_fit(data, config):
    # Ordinary sklearn incremental learning; TL does not implement the optimizer.
    model = config.get("model_state")
    if model is None:
        model = config["model"](**config["model_parameters"])
    x,y = data["batches"][config["batch_index"]]
    model.partial_fit(x,y)
    return {"model":model,"predictions":model.predict(data["x_eval"]).tolist(),
            "metrics":{"samples_seen":float(model.t_-1),"batch_index":config["batch_index"]}}


def create(root):
    m,d = Master("M"),Disciple("D")
    system = TLSystem(Mission("Estimate"),Problem("Unknown relation"),master=m)
    system.recruit(m,(d,))
    practice = Practice(
        operations=OperationRef("examples.continuation","incremental_fit"),
        model=OperationRef("sklearn.linear_model","SGDRegressor"),
        configuration={"model_parameters":{"random_state":7,"shuffle":False,
                                           "learning_rate":"constant","eta0":0.01,"penalty":None}}
    )
    system.add_object(practice)
    resources = Resources()
    resources.add("batches",[
        ([[0],[1]],[1,3]),
        ([[2],[3]],[5,7]),
        ([[4],[5]],[9,11]),
    ])
    resources.add("x_eval",[[6]])
    frame = PracticalFramework(("batches","x_eval"))
    work = Work(PracticeInstance(practice,d.id,frame),3,master=m,
                select=OperationRef("examples.continuation","select_batch"))
    return Session(root,system,(work,),resources)



def recruit_after_mean(system, result, report):
    """Small importable scheduling policy for the continuation acceptance test."""
    parent = next(a for a in system.actors if a.id == result.disciple_id)
    if parent.name != "parent":
        return ()
    origin = system.masters[0]
    child = Disciple("child")
    relay = system.promote_experimentally(
        parent,origin,result,aspirants=(child,),
        policy=lambda r: {"accepted":r.output == 3,"origin_agrees":True}
    )
    if relay is None:
        return ()
    system.recruit(relay,(child,))
    resources = Resources()
    resources.add("observations",[result.output,5])
    p = next(p for p in system.objects if p.id == result.practice_id)
    return (Work(PracticeInstance(p,child.id,PracticalFramework(("observations",))),
                 1,master=relay,resources=resources),)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action",choices=("start","resume","inspect"))
    parser.add_argument("directory")
    args = parser.parse_args()
    if args.action == "start":
        session = create(args.directory)
        session.run(max_runs=1)
    elif args.action == "resume":
        session = Session.load(args.directory,trusted=True)
        session.run()
    print(json.dumps(Session.inspect(args.directory)))
