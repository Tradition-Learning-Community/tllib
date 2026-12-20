"""Optional empirical preference models; not scientific qualification of Values."""
from dataclasses import dataclass
from .objects import Value


@dataclass(frozen=True)
class PreferenceEvidence:
    id: str
    context: str
    preferred: tuple
    alternative: tuple
    source: str


@dataclass(frozen=True)
class LearnedPreference:
    coefficients: tuple
    evidence: tuple
    features: tuple
    context: str

    def appreciate(self, situation):
        import numpy as np
        x = np.asarray(situation, dtype=float)
        if x.shape != (len(self.coefficients),) or not np.isfinite(x).all():
            raise ValueError("Incompatible situation")
        return float(x @ np.asarray(self.coefficients))

    def preference(self, a, b):
        x, y = self.appreciate(a), self.appreciate(b)
        return (x > y) - (x < y)


def learn_preference(history, *, features, context, regularization):
    """Fit pairwise logistic model from explicitly justified strict preferences.

    Coordinates, context and evidence sources are supplied, not inferred from
    performance. Mirroring pairs avoids an arbitrary intercept. No claim of
    preference outside this representation or context.
    """
    import numpy as np
    from sklearn.linear_model import LogisticRegression
    history, features = tuple(history), tuple(features)
    if not history or not features or len(set(features)) != len(features):
        raise ValueError("Evidence and unique feature names required")
    if not np.isfinite(regularization) or regularization <= 0:
        raise ValueError("Positive finite regularization required")
    if len({e.id for e in history}) != len(history):
        raise ValueError("Duplicate evidence")
    if any(e.context != context or not e.source for e in history):
        raise ValueError("Context and evidence provenance required")
    a = np.asarray([e.preferred for e in history], dtype=float)
    b = np.asarray([e.alternative for e in history], dtype=float)
    if a.shape != (len(history),len(features)) or b.shape != a.shape:
        raise ValueError("Incompatible features")
    d = a-b
    if not np.isfinite(d).all() or (np.linalg.norm(d,axis=1)==0).any():
        raise ValueError("Strict preferences require distinct finite features")
    model = LogisticRegression(C=regularization, fit_intercept=False,
                               solver="lbfgs").fit(np.vstack([d,-d]),
                               np.r_[np.ones(len(d)),np.zeros(len(d))])
    return Value(LearnedPreference(tuple(model.coef_[0]), history, features, context))


def revise_preference(previous, new_evidence, *, regularization):
    if not isinstance(previous.orientation, LearnedPreference):
        raise TypeError("Expected learned preference")
    p = previous.orientation
    return learn_preference(p.evidence + tuple(new_evidence), features=p.features,
                            context=p.context, regularization=regularization)


def examine_preference(value, evidence):
    """Return individual agreement outcomes on disjoint evidence, not qualification."""
    p = value.orientation
    seen = {e.id for e in p.evidence}
    evidence = tuple(evidence)
    if any(e.id in seen or e.context != p.context for e in evidence):
        raise ValueError("Independent evidence in matching context required")
    return tuple((e.id, p.preference(e.preferred,e.alternative)) for e in evidence)


def undominated(options, values):
    """Keep conflicts and unknown comparisons; no implicit scalarization."""
    options, values = tuple(options), tuple(values)
    def dominates(a,b):
        judgments = [v.orientation.preference(a,b) for v in values]
        return bool(judgments) and all(j in (0,1) for j in judgments) and 1 in judgments
    return tuple(a for i,a in enumerate(options)
                 if not any(dominates(b,a) for j,b in enumerate(options) if i!=j))
