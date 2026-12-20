"""Reuse the existing realization engine for evolving practices."""
from dataclasses import dataclass, replace
from copy import deepcopy
from uuid import uuid4
from .objects import Practice
from .execution import PracticeRequest


def practice_lineage(system, practice):
    """Return registered definition ancestry, oldest first."""
    registered = {o.id:o for o in system.objects if isinstance(o, Practice)}
    chain, seen = [], set()
    while True:
        if practice.id in seen or registered.get(practice.id) is not practice:
            raise ValueError("Invalid or unregistered practice lineage")
        seen.add(practice.id)
        chain.append(practice.id)
        if practice.derived_from is None:
            return tuple(reversed(chain))
        practice = registered[practice.derived_from]


def revise_request(system, request, *, changes=None, configuration=None,
                   framework=None, object_ids=None):
    """Prepare a new occurrence, optionally deriving a reusable definition.

    Configuration is an instance override; definition changes create a
    revision. Existing definitions and other disciples remain untouched.
    """
    if not isinstance(request, PracticeRequest):
        raise TypeError("PracticeRequest required")
    practice_lineage(system, request.practice)
    if not any(a.id == request.disciple_id for a in system.actors):
        raise ValueError("Unknown participant")
    config = deepcopy(request.configuration)
    config.update(deepcopy(configuration or {}))
    if {"tl_contents","tl_associated_contents"} & config.keys():
        raise ValueError("Reserved configuration")
    ids = tuple(request.object_ids if object_ids is None else object_ids)
    available = {o.id for o in system.objects_for(request.disciple_id)}
    if len(set(ids)) != len(ids) or not set(ids) <= available:
        raise ValueError("Invalid object selection")
    practice = request.practice.adapt(**changes) if changes else request.practice
    target = replace(request, practice=practice, configuration=config,
                     framework=request.framework if framework is None else framework,
                     object_ids=ids, id=str(uuid4()))
    if changes:
        system.add_object(practice)
        system._record("practice_adapted",request.practice.id,practice.id,request.disciple_id)
    return target


@dataclass(frozen=True)
class DecisionSequence:
    """Compose existing local decision policies in an explicit order."""
    policies: tuple

    def __call__(self, system, request, result, examination):
        for policy in self.policies:
            candidate = policy(system, request, result, examination)
            if candidate is None:
                return None
            if not isinstance(candidate, PracticeRequest) or candidate.disciple_id != request.disciple_id:
                raise ValueError("Decision must retain the Disciple")
            request = candidate
        return request
