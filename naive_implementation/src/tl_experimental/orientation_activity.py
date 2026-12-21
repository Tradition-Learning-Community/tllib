"""Explicit post-activity orientation development; candidate registration only."""
from dataclasses import dataclass
from .consequence_learning import Consequence, form_preferences
from .preference_learning import LearnedPreference
from .objects import Value


@dataclass(frozen=True)
class OrientationActivity:
    features: tuple
    context: str
    describe: object
    compare: object
    regularization: float
    max_history: int

    def observe(self, system, result, examination):
        if not system.has_completed(result):
            raise ValueError("Completed activity required")
        if self.max_history < 2:
            raise ValueError("At least two history slots required")
        actor = result.disciple_id
        situation, outcomes = self.describe(result, examination)
        record = Consequence(result.instance_id, self.context, tuple(situation),
                             tuple(outcomes), result.instance_id)
        # Existing observation store is part of the system checkpoint.
        with system._lock:
            observations = getattr(system, "_observations", ())
            history = [o["observation"] for o in observations
                       if o["actor_id"] == actor
                       and isinstance(o["observation"], Consequence)
                       and o["observation"].context == self.context]
            if any(r.id == record.id for r in history):
                raise ValueError("Activity already observed in this context")
            system.record_observation(result, record)
            history = (history + [record])[-self.max_history:]
            candidate = form_preferences(history, features=self.features,
                context=self.context, compare=self.compare,
                regularization=self.regularization)
            if candidate is None:
                return None
            previous = [v for v in system.objects_for(actor, Value)
                        if isinstance(v.orientation, LearnedPreference)
                        and v.orientation.context == self.context
                        and v.orientation.features == self.features]
            if previous:
                # Repeated activities that add no strict evidence do not create
                # a fictitious revision of the same learned orientation.
                if candidate.orientation == previous[-1].orientation:
                    return previous[-1]
                return system.transform_acquisition(actor, previous[-1].id,
                                                    candidate, result=result)
            return system.register_acquisition(actor, candidate, result=result,
                                               context=self.context)


@dataclass(frozen=True)
class DevelopingDecision:
    development: OrientationActivity
    decision: object

    def __call__(self, system, request, result, examination):
        self.development.observe(system, result, examination)
        return self.decision(system, request, result, examination)
