"""Campaign 002: simple configurable ability development on validation only."""
from dataclasses import dataclass
from uuid import uuid5, NAMESPACE_URL
import math
from tl_experimental import Capacity, Property, AbilityDecision, RepeatedManifestations


@dataclass(frozen=True)
class ValidationProperty:
    metric: str
    threshold: float

    def __call__(self, behavior, context):
        if behavior.get("partition") != "validation":
            return None
        value = behavior.get(self.metric)
        if value is None:
            return None
        value = float(value)
        if not math.isfinite(value) or not 0 <= value <= 1:
            raise ValueError("Expected finite fraction")
        return value >= self.threshold


@dataclass(frozen=True)
class DiscoverAbilities:
    context: str
    thresholds: tuple

    def __call__(self, system, result, examination):
        for metric, threshold in self.thresholds:
            predicate = ValidationProperty(metric, threshold)
            # A conforming actual activity supplies a local witness.
            if predicate(examination, self.context) is True:
                key = repr((result.disciple_id, self.context, metric, threshold))
                yield Capacity(Property(predicate), self.context,
                               id=str(uuid5(NAMESPACE_URL, key)))


def extract_validation(result, examination):
    if examination.get("partition") != "validation":
        raise ValueError("Validation evidence required")
    return examination


def describe_mastery(capacity):
    return capacity.possibility


def continue_work(system, request, result, examination):
    return request


def ability_decision(*, context, accuracy_threshold, robustness_threshold,
                     minimum, next_decision=continue_work):
    thresholds = (("accuracy", accuracy_threshold),
                  ("robustness", robustness_threshold))
    if not isinstance(context, str) or not context:
        raise ValueError("Explicit context required")
    if any(not math.isfinite(t) or not 0 <= t <= 1 for _,t in thresholds):
        raise ValueError("Thresholds must be fractions")
    return AbilityDecision(DiscoverAbilities(context, thresholds), context,
                           extract_validation, describe_mastery,
                           RepeatedManifestations(minimum), next_decision)


def validation_examination(labels, predictions, transformed_predictions=None):
    """Compute actual accuracy and worst supplied transformed accuracy.

    Caller supplies validation labels and predictions of the completed activity.
    Transformations must have been admitted as label preserving.
    """
    import numpy as np
    y, p = np.asarray(labels), np.asarray(predictions)
    if y.ndim != 1 or not len(y) or p.shape != y.shape:
        raise ValueError("Aligned nonempty predictions required")
    result = {"partition":"validation", "accuracy":float(np.mean(y == p))}
    if transformed_predictions is not None:
        scores = []
        for prediction in transformed_predictions:
            q = np.asarray(prediction)
            if q.shape != y.shape:
                raise ValueError("Aligned transformed predictions required")
            scores.append(float(np.mean(y == q)))
        if scores:
            result["robustness"] = min(scores)
    return result
