"""Experimental contextual examinations; no automatic scientific qualification."""
from dataclasses import dataclass
from .objects import Capacity, Competence


@dataclass(frozen=True)
class Property:
    predicate: object

    def examine(self, behavior, context):
        conclusion = self.predicate(behavior, context)
        if conclusion is not None and type(conclusion) is not bool:
            raise TypeError("Property must return bool or None")
        return conclusion


@dataclass(frozen=True)
class PossibilityExamination:
    capacity_id: str
    actor_id: str
    context: object
    observations: tuple
    conclusion: bool | None


def examine_possibility(system, actor_id, capacity, context, witnesses, *,
                        exhaustive=False):
    """Witnesses are explicitly accessible behaviors, not a software catalog.

    Exhaustiveness is a supplied assertion about the scoped witness set.
    Failure of a partial search does not establish absence of latent potential.
    """
    if not isinstance(capacity, Capacity) or not isinstance(capacity.possibility, Property):
        raise TypeError("Capacity with explicit Property required")
    if not any(c.id == capacity.id for c in system.objects_for(actor_id, Capacity)):
        raise ValueError("Associated capacity required")
    observations = []
    for witness in witnesses:
        conclusion = capacity.possibility.examine(witness, context)
        observations.append(conclusion)
        if conclusion is True:
            return PossibilityExamination(capacity.id, actor_id, context,
                                          tuple(observations), True)
    conclusion = False if exhaustive and all(x is False for x in observations) else None
    return PossibilityExamination(capacity.id, actor_id, context,
                                  tuple(observations), conclusion)


@dataclass(frozen=True)
class Manifestation:
    capacity_id: str
    actor_id: str
    activity_id: str
    context: object
    conclusion: bool | None


def examine_manifestation(system, result, capacity, *, context, extract):
    if not isinstance(capacity, Capacity) or not isinstance(capacity.possibility, Property):
        raise TypeError("Capacity with explicit Property required")
    if not system.has_completed(result):
        raise ValueError("Completed activity required")
    actor = result.disciple_id
    if not any(c.id == capacity.id for c in system.objects_for(actor, Capacity)):
        raise ValueError("Associated capacity required")
    observation = Manifestation(capacity.id, actor, result.instance_id, context,
                                capacity.possibility.examine(extract(result), context))
    system.record_observation(result, observation, object_id=capacity.id)
    return observation


def propose_competence(system, result, capacity, *, context, mastery, decide):
    """Explicit candidate proposal from recorded manifestations, not recognition."""
    if not system.has_completed(result):
        raise ValueError("Completed activity required")
    actor = result.disciple_id
    if not isinstance(capacity, Capacity) or not any(
        c.id == capacity.id for c in system.objects_for(actor, Capacity)):
        raise ValueError("Associated capacity required")
    evidence = tuple(o["observation"] for o in getattr(system,"_observations",())
        if o["actor_id"] == actor and isinstance(o["observation"], Manifestation)
        and o["observation"].capacity_id == capacity.id)
    if not evidence or decide(evidence, context) is not True:
        return None
    candidate = Competence(mastery, evidence, context)
    return system.register_acquisition(actor, candidate, result=result,
        context={"capacity_id":capacity.id,"scope":context})
