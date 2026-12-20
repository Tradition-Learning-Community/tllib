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
        and o["observation"].capacity_id == capacity.id
        and o["observation"].context == context)
    if not evidence or decide(evidence, context) is not True:
        return None
    candidate = Competence(mastery, evidence, context)
    return system.register_acquisition(actor, candidate, result=result,
        context={"capacity_id":capacity.id,"scope":context})


@dataclass(frozen=True)
class RepeatedManifestations:
    """Experimental policy, not a universal mastery criterion."""
    minimum: int

    def __post_init__(self):
        if type(self.minimum) is not int or self.minimum < 1:
            raise ValueError("Positive minimum required")

    def __call__(self, evidence, context):
        scoped = [e for e in evidence if e.context == context]
        # Count distinct activities; conflicting or unknown observations
        # of the same activity do not establish success.
        ids = {e.activity_id for e in scoped}
        return sum(all(e.conclusion is True for e in scoped
                       if e.activity_id == i) for i in ids) >= self.minimum


def develop_abilities(system, result, examination, *, discover, context,
                      extract, mastery, decide):
    """Discover candidate potentials and examine actual manifestations.

    discover supplies explicit Capacity candidates, possibly from internal
    learning or search. Stable identities must be reused by the discoverer.
    extract receives the actual result and its examination.
    """
    if not system.has_completed(result):
        raise ValueError("Completed activity required")
    actor = result.disciple_id
    candidates = tuple(discover(system, result, examination))
    if any(not isinstance(c, Capacity) or not isinstance(c.possibility, Property)
           for c in candidates):
        raise TypeError("Expected Capacity candidates with explicit properties")
    known = {c.id:c for c in system.objects_for(actor, Capacity)}
    for c in candidates:
        if c.id not in known:
            system.register_acquisition(actor, c, result=result, context=context)
            known[c.id] = c
    observations = []
    proposals = []
    for c in known.values():
        if not isinstance(c.possibility, Property) or (c.context is not None and c.context != context):
            continue
        prior = [o["observation"] for o in getattr(system,"_observations",())
                 if o["actor_id"] == actor and isinstance(o["observation"], Manifestation)
                 and o["observation"].capacity_id == c.id
                 and o["observation"].activity_id == result.instance_id
                 and o["observation"].context == context]
        if prior:
            continue
        observation = examine_manifestation(system, result, c, context=context,
                            extract=lambda r: extract(r, examination))
        observations.append(observation)
        if observation.conclusion is not True:
            continue
        existing = [v for v in system.objects_for(actor, Competence)
                    if v.context == context and isinstance(v.examination, tuple)
                    and any(isinstance(e, Manifestation) and e.capacity_id == c.id
                            for e in v.examination)]
        if existing:
            continue
        candidate = propose_competence(system, result, c, context=context,
                            mastery=mastery(c), decide=decide)
        if candidate is not None:
            proposals.append(candidate)
    return tuple(observations), tuple(proposals)


@dataclass(frozen=True)
class AbilityDecision:
    discover: object
    context: object
    extract: object
    mastery: object
    decide: object
    next_decision: object

    def __call__(self, system, request, result, examination):
        develop_abilities(system, result, examination, discover=self.discover,
                          context=self.context, extract=self.extract,
                          mastery=self.mastery, decide=self.decide)
        return self.next_decision(system, request, result, examination)
