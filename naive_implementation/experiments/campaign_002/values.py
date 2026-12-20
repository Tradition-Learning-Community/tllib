"""Experimental preference formation from measured validation consequences."""
from tl_experimental import Consequence, form_preferences


def compare_outcomes(a,b):
    # Explicit experimental anchor: maximize accuracy and robustness,
    # minimize measured CPU and unique original observations.
    # Conflicts are not resolved by an invented weighted score.
    if len(a)!=4 or len(b)!=4:
        raise ValueError("Expected four measured outcomes")
    import numpy as np
    a,b = np.asarray(a,dtype=float),np.asarray(b,dtype=float)
    if not np.isfinite(a).all() or not np.isfinite(b).all():
        return None
    d = (a-b)*np.array([1,1,-1,-1])
    if (d>=0).all() and (d>0).any():
        return 1
    if (d<=0).all() and (d<0).any():
        return -1
    return 0 if (d==0).all() else None


def develop_from_activities(records, *, features, context, regularization):
    # records must contain observed outcomes, not final-test or predictions.
    return form_preferences(records,features=features,context=context,
                            compare=compare_outcomes,regularization=regularization)


def describe_activity(result, examination):
    # Evaluator must supply measured validation outcomes and pre-activity
    # numerical descriptors in a consistent scale. No final test.
    return tuple(examination["situation"]), (
        examination["accuracy"], examination["robustness"],
        examination["cpu_seconds"], examination["unique_originals"])


def orientation_decision(decision, *, features, context, regularization, max_history):
    from tl_experimental import OrientationActivity, DevelopingDecision
    return DevelopingDecision(OrientationActivity(tuple(features), context,
        describe_activity, compare_outcomes, regularization, max_history), decision)
