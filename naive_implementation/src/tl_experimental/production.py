"""Computational derivations, not new scientific objects or independent observations."""
from dataclasses import dataclass
from copy import deepcopy
from uuid import uuid4
from .objects import Principle


@dataclass(frozen=True)
class DerivedObservation:
    id: str
    parent_id: str
    principle_id: str
    operation: str
    content: object


def derive_observations(principle, observations, operation, admissible, *, operation_name):
    """Yield accepted derivations from (source_id, content) pairs.

    Operation returns iterable of candidates. Admissibility receives knowledge,
    original and candidate; only explicit True authorizes production.
    Call within measured Practice; rejected attempts also consume resources.
    """
    if not isinstance(principle, Principle):
        raise TypeError("Expected Principle")
    if not callable(operation) or not callable(admissible) or not operation_name:
        raise ValueError("Explicit operation and admissibility required")
    for parent_id, original in observations:
        if not isinstance(parent_id, str) or not parent_id:
            raise ValueError("Explicit source identity required")
        for candidate in operation(deepcopy(original)):
            if admissible(principle.knowledge, original, candidate) is True:
                yield DerivedObservation(str(uuid4()), parent_id, principle.id,
                                         operation_name, deepcopy(candidate))
