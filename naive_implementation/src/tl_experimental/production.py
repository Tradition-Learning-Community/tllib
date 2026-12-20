"""Computational derivations, not new scientific objects or independent observations."""
from dataclasses import dataclass
from copy import deepcopy
from uuid import uuid4
from time import perf_counter, thread_time
from .objects import Principle


@dataclass(frozen=True)
class DerivedObservation:
    id: str
    parent_id: str
    principle_id: str
    operation: str
    content: object


def derive_observations(principle, observations, operation, admissible, *, operation_name, account=None):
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
        iterator = iter(operation(deepcopy(original)))
        while True:
            wall, cpu = perf_counter(), thread_time()
            outcome = "error"
            derived = None
            try:
                candidate = next(iterator)
                decision = admissible(principle.knowledge, original, candidate)
                if decision is True:
                    derived = DerivedObservation(str(uuid4()), parent_id, principle.id,
                                                 operation_name, deepcopy(candidate))
                    outcome = "accepted"
                else:
                    outcome = "rejected" if decision is False else "unknown"
            except StopIteration:
                outcome = "exhausted"
                break
            finally:
                if account is not None:
                    account({"parent_id": parent_id, "principle_id": principle.id,
                             "operation": operation_name, "outcome": outcome,
                             "derived_id": derived.id if derived else None,
                             "wall_seconds": perf_counter()-wall,
                             "thread_cpu_seconds": thread_time()-cpu})
            if derived is not None:
                yield derived
