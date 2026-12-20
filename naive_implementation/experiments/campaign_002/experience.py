"""Campaign-local experience; no imported models or conventional history."""
from dataclasses import dataclass
from tl_experimental import LearnExperienceDecision

OUTCOMES = ("accuracy", "robustness", "cpu_seconds", "unique_originals")


def describe_activity(result, examination):
    import numpy as np
    if examination.get("partition") != "validation":
        raise ValueError("Only campaign validation evidence is permitted")
    if examination.get("activity_id") != result.instance_id:
        raise ValueError("Evidence must identify the actual activity")
    x = tuple(examination["situation"])
    y = tuple(float(examination[k]) for k in OUTCOMES)
    if not np.isfinite(y).all() or not all(0 <= v <= 1 for v in y[:2]) or min(y[2:]) < 0:
        raise ValueError("Invalid measured consequences")
    return x,y


@dataclass(frozen=True)
class ChooseWithinLimits:
    cpu_limit: float
    originals_limit: int

    def __call__(self, predictions):
        # Predicted costs are screening estimates, not budget enforcement.
        eligible = [i for i,p in enumerate(predictions)
                    if 0 <= p[0] <= 1 and 0 <= p[1] <= 1
                    and 0 <= p[2] <= self.cpu_limit
                    and 0 <= p[3] <= self.originals_limit]
        if not eligible:
            return None
        return max(eligible,key=lambda i:(predictions[i,0],predictions[i,1],
                                         -predictions[i,2],-predictions[i,3],-i))


def experience_decision(*, context, features, propose, encode, minimum,
                        cpu_limit, originals_limit):
    """Fit only on the current Disciple's observed activities.

    propose must supply feasible requests, with exploration options first
    during warmup. encode and examination.situation share a fixed schema.
    Actual budget enforcement remains with the execution/measurement layer.
    """
    from sklearn.tree import DecisionTreeRegressor
    import math
    if not context or not features or minimum < 2:
        raise ValueError("Explicit context, features and warmup required")
    if not math.isfinite(cpu_limit) or cpu_limit <= 0 or originals_limit <= 0:
        raise ValueError("Positive limits required")
    return LearnExperienceDecision(context,tuple(features),OUTCOMES,
        describe_activity,DecisionTreeRegressor(max_depth=2,random_state=0),
        propose,encode,ChooseWithinLimits(cpu_limit,originals_limit),minimum)
