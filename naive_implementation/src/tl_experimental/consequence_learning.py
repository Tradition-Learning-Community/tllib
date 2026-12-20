"""Optional internal empirical learning, independent of mission model."""
from dataclasses import dataclass
from itertools import combinations
from .preference_learning import PreferenceEvidence, learn_preference


@dataclass(frozen=True)
class Consequence:
    id: str
    context: str
    situation: tuple
    outcomes: tuple
    source: str


def form_preferences(history, *, features, context, compare, regularization):
    """Generate strict comparisons from observed consequences, then induce.

    compare is an explicit contextual examination of outcomes, not a
    learned preference being used to label its own training data.
    Unknown, tied and incomparable outcomes produce no strict evidence.
    Only compare records within the supplied context.
    """
    history = tuple(history)
    if len({r.id for r in history}) != len(history):
        raise ValueError("Duplicate consequence identity")
    if any(r.context != context or not r.source for r in history):
        raise ValueError("Context and provenance required")
    evidence = []
    for a,b in combinations(history,2):
        decision = compare(a.outcomes,b.outcomes)
        if decision is None or decision == 0:
            continue
        if decision not in (-1,1):
            raise ValueError("Invalid comparison")
        p,q = (a,b) if decision == 1 else (b,a)
        if p.situation == q.situation:
            continue
        evidence.append(PreferenceEvidence(repr((p.id,q.id)),context,
            p.situation,q.situation,repr((p.source,q.source))))
    if not evidence:
        return None
    return learn_preference(evidence,features=features,context=context,
                            regularization=regularization)


def fit_consequence_model(history, *, context, estimator):
    """Fit a cloned sklearn-compatible internal predictor of observed outcomes."""
    import numpy as np
    from sklearn.base import clone
    history = tuple(history)
    if not history or any(r.context != context or not r.source for r in history):
        raise ValueError("Situated observations required")
    if len({r.id for r in history}) != len(history):
        raise ValueError("Duplicate consequence identity")
    x = np.asarray([r.situation for r in history],dtype=float)
    y = np.asarray([r.outcomes for r in history],dtype=float)
    if x.ndim != 2 or y.ndim != 2 or not np.isfinite(x).all() or not np.isfinite(y).all():
        raise ValueError("Finite numerical matrices required")
    return clone(estimator).fit(x,y)
