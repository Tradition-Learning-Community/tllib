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


def _retain(system, actor, results, *, interpret, context, previous, attribution):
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
    provenance = {"scope": deepcopy(context),
                  "activities": tuple(r.instance_id for r in results),
                  "outcomes": tuple(r.status for r in results),
                  "attribution": attribution}
    experience = LivedExperience(deepcopy(acquisitions), supports, provenance)
    # A failed activity or the activity of a guided Disciple must never be
    # represented as a successful realization of the acquiring participant.
    last = results[-1]
    evidence = last if last.disciple_id == actor and last.status == "completed" else None
    if previous is None:
        system.register_acquisition(actor, experience, result=evidence, context=provenance)
    else:
        system.transform_acquisition(actor, previous.id, experience, result=evidence)
    if hasattr(system, "_record"):
        system._record("experience_retained", actor, experience.id,
                       *(r.instance_id for r in results))
    return experience


def retain_experience(system, results, *, interpret, context=None, previous=None,
                      include_failed=False):
    """Retain interpreted content, not logs or checkpoints.

    By default use successful activities only. A caller may explicitly include
    recorded failed activities as evidence of negative experience; this does
    not qualify the failure as a successful production.
    """
    results = tuple(results)
    valid = system.has_finished if include_failed else system.has_completed
    if not results or any(not valid(r) for r in results):
        raise ValueError("Recorded finished activities required" if include_failed else
                         "Recorded completed activities required")
    actor = results[0].disciple_id
    if any(r.disciple_id != actor for r in results):
        raise ValueError("Activities must belong to the same Disciple")
    return _retain(system, actor, results, interpret=interpret, context=context,
                   previous=previous, attribution="disciple_activity")


def examine_as_master(system, master, result, *, examine):
    """Explicitly examine a related Disciple's completed or failed activity.

    The examination is a real activity of the Master, not appropriation of
    the Disciple's realization or a transfer of a model.
    """
    if not system.is_master(master):
        raise ValueError("Registered Master role required")
    if not system.has_finished(result):
        raise ValueError("Recorded finished activity required")
    if not any(r.source_id == master.id and result.disciple_id in r.target_ids
               for r in system.relations):
        raise ValueError("Explicit guidance relation required")
    observation = examine(result)
    system.record_master_observation(master, result, observation)
    return observation


def retain_master_experience(system, master, results, *, interpret, context=None,
                             previous=None):
    """Retain the Master's own interpreted experience of recorded examinations."""
    if not system.is_master(master):
        raise ValueError("Registered Master role required")
    results = tuple(results)
    if not results or any(not system.has_finished(r) for r in results):
        raise ValueError("Recorded finished activities required")
    examinations = system.observations_for(actor_id=master.id)
    examined = {o["activity_id"] for o in examinations if o.get("role") == "master"}
    if any(r.instance_id not in examined for r in results):
        raise ValueError("Recorded Master examination required for each activity")
    return _retain(system, master.id, results, interpret=interpret, context=context,
                   previous=previous, attribution="master_examination")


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
