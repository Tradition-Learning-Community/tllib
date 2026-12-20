"""No Fashion-MNIST access; synthetic policy checks."""
from types import SimpleNamespace
import numpy as np
from experiments.campaign_002.experience import describe_activity, ChooseWithinLimits, experience_decision


def verify():
    r=SimpleNamespace(instance_id="a")
    e=dict(partition="validation",activity_id="a",situation=(1,0),
           accuracy=.4,robustness=.3,cpu_seconds=2,unique_originals=10)
    assert describe_activity(r,e)==((1,0),(.4,.3,2.,10.))
    try:
        describe_activity(r,{**e,"partition":"test"})
    except ValueError:
        pass
    else:
        raise AssertionError("Final test accepted")
    choose=ChooseWithinLimits(5,100)
    assert choose(np.array([[.95,.9,6,10],[.8,.7,2,10]]))==1
    assert choose(np.array([[.95,.9,6,10]])) is None
    policy=experience_decision(context="synthetic",features=("a","b"),
        propose=None,encode=None,minimum=2,cpu_limit=5,originals_limit=100)
    assert policy.estimator.max_depth==2


if __name__=="__main__":
    verify()
