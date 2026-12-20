"""Experimental lived experience: retained content, not a training log."""
from pathlib import Path
from hashlib import sha256
from dataclasses import dataclass
from copy import deepcopy
from .objects import LivedExperience


def _digest(path):
    h = sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def reference_support(path, *, format, revision):
    """Reference an existing native snapshot without copying its bytes."""
    if not isinstance(format, str) or not format or not isinstance(revision, str) or not revision:
        raise ValueError("Explicit format and revision required")
    path = Path(path).resolve(strict=True)
    return {"path":str(path), "digest":_digest(path),
            "format":format, "revision":revision}


def resolve_support(reference):
    path = Path(reference["path"])
    if _digest(path) != reference["digest"]:
        raise ValueError("Experience support changed")
    return path


def retain_experience(system, results, *, interpret, context=None, previous=None):
    """Record a candidate integrated acquisition from one or more activities.

    interpret returns (acquisitions, supports), or None when not established.
    It must identify retained content and justify its attribution, not just
    return a log or an arbitrary checkpoint. Supports are native references.
    """
    results = tuple(results)
    if not results or any(not system.has_completed(r) for r in results):
        raise ValueError("Recorded completed activities required")
    actor = results[0].disciple_id
    if any(r.disciple_id != actor for r in results):
        raise ValueError("Activities must belong to the same Disciple")
    if len({r.instance_id for r in results}) != len(results):
        raise ValueError("Distinct activities required")
    if previous is not None and (not isinstance(previous, LivedExperience)
            or not any(e is previous for e in system.objects_for(actor, LivedExperience))):
        raise ValueError("Associated previous experience required")
    content = interpret(results, previous)
    if content is None:
        return None
    acquisitions, supports = content
    if acquisitions is None:
        raise ValueError("Retained content description required")
    supports = tuple(deepcopy(s) for s in supports)
    for support in supports:
        resolve_support(support)
    experience = LivedExperience(deepcopy(acquisitions), supports,
        {"scope":deepcopy(context), "activities":tuple(r.instance_id for r in results)})
    if previous is None:
        system.register_acquisition(actor, experience, result=results[-1])
    else:
        system.transform_acquisition(actor, previous.id, experience, result=results[-1])
    return experience


def mobilize_experience(system, actor_id, experience, *, operation):
    """Explicit native interpretation/use; no automatic transfer of mastery."""
    if not isinstance(experience, LivedExperience) or not any(
            e is experience for e in system.objects_for(actor_id, LivedExperience)):
        raise ValueError("Associated experience required")
    paths = tuple(resolve_support(s) for s in experience.supports)
    return operation(deepcopy(experience.acquisitions), paths)


@dataclass(frozen=True)
class ExperienceDecision:
    interpret: object
    context: object
    next_decision: object

    def __call__(self, system, request, result, examination):
        retain_experience(system, (result,), interpret=self.interpret,
                          context=self.context)
        return self.next_decision(system, request, result, examination)


def apply_experiences(system, actor_id, target, *, select, adapt):
    """Use retained content across changes of computational means.

    select(experience, target) explicitly decides applicability.
    adapt(target, acquisitions, supports) returns the adapted target.
    Supports are references, not automatically loaded: a lesson can remain
    useful even when an old model is unavailable. The adapter resolves only
    supports it actually needs. No automatic exclusion of past failures.
    """
    used = []
    for experience in system.objects_for(actor_id, LivedExperience):
        if select(experience, target) is not True:
            continue
        target = adapt(target, deepcopy(experience.acquisitions),
                       deepcopy(experience.supports))
        used.append(experience.id)
    return target, tuple(used)


@dataclass(frozen=True)
class ExperienceGuidedDecision:
    """Adapt the next practice using the Disciple's own retained experience."""
    next_decision: object
    select: object
    adapt: object

    def __call__(self, system, request, result, examination):
        target = self.next_decision(system, request, result, examination)
        if target is None:
            return None
        target, used = apply_experiences(system, result.disciple_id, target,
                                        select=self.select, adapt=self.adapt)
        system.record_observation(result, {"experience_guidance":used})
        return target
