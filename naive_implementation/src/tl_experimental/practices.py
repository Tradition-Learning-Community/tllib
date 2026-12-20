"""Reuse the existing realization engine for evolving practices."""
from dataclasses import dataclass, replace
from copy import deepcopy
from uuid import uuid4
from .objects import Practice
from .execution import PracticeRequest, PracticalFramework, ObjectBinding
from .entities import Disciple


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
        if practice.derived_from not in registered:
            raise ValueError("Missing practice ancestor")
        practice = registered[practice.derived_from]


def revise_request(system, request, *, changes=None, configuration=None,
                   framework=None, object_ids=None, bindings=None):
    """Prepare a new occurrence, optionally deriving a reusable definition.

    Configuration is an instance override; definition changes create a
    revision. Existing definitions and other disciples remain untouched.
    """
    if not isinstance(request, PracticeRequest):
        raise TypeError("PracticeRequest required")
    practice_lineage(system, request.practice)
    if not any(isinstance(a, Disciple) and a.id == request.disciple_id for a in system.actors):
        raise ValueError("Unknown Disciple")
    if framework is not None and not isinstance(framework, PracticalFramework):
        raise TypeError("Expected PracticalFramework")
    config = deepcopy(request.configuration)
    config.update(deepcopy(configuration or {}))
    if {"tl_contents","tl_associated_contents"} & config.keys():
        raise ValueError("Reserved configuration")
    ids = tuple(request.object_ids if object_ids is None else object_ids)
    available = {o.id for o in system.objects_for(request.disciple_id)}
    if len(set(ids)) != len(ids) or not set(ids) <= available:
        raise ValueError("Invalid object selection")
    chosen_bindings = tuple(getattr(request, "bindings", ()) if bindings is None else bindings)
    if any(not isinstance(b, ObjectBinding) for b in chosen_bindings):
        raise TypeError("Expected ObjectBinding")
    if bindings is None and object_ids is not None:
        chosen_bindings = tuple(b for b in chosen_bindings if b.object_id in ids)
    binding_ids = tuple(b.object_id for b in chosen_bindings)
    if len(set(binding_ids)) != len(binding_ids) or not set(binding_ids) <= set(ids):
        raise ValueError("Bindings must identify distinct selected objects")
    practice = request.practice.adapt(**changes) if changes else request.practice
    target = replace(request, practice=practice, configuration=config,
                     framework=request.framework if framework is None else framework,
                     object_ids=ids, bindings=chosen_bindings, id=str(uuid4()))
    if changes:
        system.add_object(practice)
        system.associate(request.disciple_id, practice.id, context={"derived_from": request.practice.id})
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


def _validate_request(system, request, disciple_id):
    if not isinstance(request, PracticeRequest) or request.disciple_id != disciple_id:
        raise ValueError("Composition must retain the Disciple")
    if not any(p is request.practice for p in system.objects):
        raise ValueError("Composition requires a registered Practice")


@dataclass(frozen=True)
class PracticeSequence:
    """Ordered registered practices in the same Disciple's activity.

    Each occurrence is a normal scheduler cycle with separate budget and
    provenance. The optional adaptation policy receives the previous activity
    and its examination; no output is silently made an input to another step.
    A sequence can be combined with other independent works in run_works.
    """
    requests: tuple
    adapt: object = None

    def __post_init__(self):
        requests = tuple(self.requests)
        if not requests or any(not isinstance(r, PracticeRequest) for r in requests):
            raise ValueError("At least one PracticeRequest required")
        if len({r.disciple_id for r in requests}) != 1:
            raise ValueError("One Disciple per sequence")
        if self.adapt is not None and not callable(self.adapt):
            raise TypeError("Explicit adaptation policy required")
        object.__setattr__(self, "requests", requests)

    def __call__(self, system, pending, report):
        index = len(report.results)
        target = replace(self.requests[index], id=pending.id)
        _validate_request(system, target, pending.disciple_id)
        if index and self.adapt is not None:
            target = self.adapt(system, target, report.results[-1], report.examinations[-1])
            _validate_request(system, target, pending.disciple_id)
        return target

    def work(self, *, evaluate=None, resources=None):
        from .scheduler import Work
        # No master regulation is implicit: adaptation is an explicit policy.
        return Work(replace(self.requests[0], id=str(uuid4())), len(self.requests), evaluate=evaluate,
                    select=self, resources=resources)

    def without(self, *indices):
        """Explicit removal (ablation), retaining the original composition."""
        if any(type(i) is not int or not 0 <= i < len(self.requests) for i in indices):
            raise ValueError("Invalid step index")
        return PracticeSequence(tuple(r for i, r in enumerate(self.requests)
                                      if i not in indices), self.adapt)


def run_sequence(system, sequence, resources, budget, *, evaluate=None):
    """Direct developer entry point; same engine as system-scheduled work."""
    from .scheduler import run_works
    if not isinstance(sequence, PracticeSequence):
        raise TypeError("Expected PracticeSequence")
    for request in sequence.requests:
        _validate_request(system, request, sequence.requests[0].disciple_id)
    return run_works(system, (sequence.work(evaluate=evaluate),), resources,
                     budget, max_workers=1)[0]
