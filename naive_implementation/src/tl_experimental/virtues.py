"""Experimental observations of dispositions; no automatic qualification."""
from dataclasses import dataclass
from .objects import Virtue


@dataclass(frozen=True)
class DispositionObservation:
    virtue_id: str
    activity_id: str
    context: object
    manifestation: object


def observe_disposition(system, result, virtue, *, context, examiner):
    if not isinstance(virtue, Virtue):
        raise TypeError("Expected Virtue")
    if not system.has_completed(result):
        raise ValueError("Completed activity required")
    if not any(v.id == virtue.id for v in system.objects_for(result.disciple_id, Virtue)):
        raise ValueError("Associated candidate disposition required")
    observation = DispositionObservation(virtue.id, result.instance_id,
                                         context, examiner(result, context))
    system.record_observation(result, observation, object_id=virtue.id)
    return observation


def examine_trajectory(virtue, observations, examiner):
    """Invoke supplied temporal/contextual examination, preserving unknowns."""
    if not isinstance(virtue, Virtue):
        raise TypeError("Expected Virtue")
    observations = tuple(observations)
    if any(o.virtue_id != virtue.id for o in observations):
        raise ValueError("Incompatible disposition identity")
    if not observations:
        return None
    return examiner(virtue.disposition, observations)
