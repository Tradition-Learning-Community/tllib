"""Optional numerical experience learning using existing sklearn estimators."""
from dataclasses import dataclass
from .objects import LivedExperience
from .consequence_learning import Consequence, fit_consequence_model
from .experience import retain_experience


@dataclass(frozen=True)
class LearnedConsequences:
    context: str
    features: tuple
    outcomes: tuple
    evidence: tuple
    estimator: object

    def predict(self, situations):
        import numpy as np
        x = np.asarray(situations, dtype=float)
        if x.ndim != 2 or x.shape[1] != len(self.features) or not np.isfinite(x).all():
            raise ValueError("Compatible finite situations required")
        y = np.asarray(self.estimator.predict(x), dtype=float)
        if y.ndim == 1:
            y = y.reshape(-1, 1)
        if y.shape != (len(x), len(self.outcomes)) or not np.isfinite(y).all():
            raise ValueError("Invalid predicted outcomes")
        return y


def learn_experience(system, results, *, context, features, outcomes, describe,
                     estimator, previous=None):
    """Fit a candidate empirical relation from attributed completed activities.

    describe(result) returns numerical situation and observed outcomes.
    Negative outcomes are retained; no performance threshold or causal claim.
    """
    features, outcomes = tuple(features), tuple(outcomes)
    if not context or not features or not outcomes or len(set(features)) != len(features) or len(set(outcomes)) != len(outcomes):
        raise ValueError("Explicit unique feature and outcome names required")
    def interpret(records, prior):
        history = ()
        if prior is not None:
            old = prior.acquisitions
            if not isinstance(old, LearnedConsequences) or (old.context,old.features,old.outcomes) != (context,features,outcomes):
                raise ValueError("Incompatible experience revision")
            history = old.evidence
        new = []
        for r in records:
            x,y = describe(r)
            x,y = tuple(x),tuple(y)
            if len(x) != len(features) or len(y) != len(outcomes):
                raise ValueError("Incompatible observation dimensions")
            new.append(Consequence(r.instance_id,context,x,y,r.instance_id))
        history += tuple(new)
        model = fit_consequence_model(history,context=context,estimator=estimator)
        return LearnedConsequences(context,features,outcomes,history,model), ()
    return retain_experience(system,results,interpret=interpret,context=context,previous=previous)


def choose_from_experience(system, actor_id, experience, options, *, context, encode, choose):
    """Rank actual options using an explicit decision rule on predicted outcomes."""
    if not isinstance(experience,LivedExperience) or not any(
        e is experience for e in system.objects_for(actor_id,LivedExperience)):
        raise ValueError("Associated experience required")
    learned = experience.acquisitions
    if not isinstance(learned,LearnedConsequences) or learned.context != context:
        raise ValueError("Compatible learned experience required")
    options = tuple(options)
    if not options:
        return None
    predicted = learned.predict([encode(o) for o in options])
    index = choose(predicted)
    if index is None:
        return None
    import operator
    index = operator.index(index)
    if not 0 <= index < len(options):
        raise ValueError("Invalid option index")
    return options[index]


@dataclass(frozen=True)
class ExperienceObservation:
    features: tuple
    outcomes: tuple
    consequence: Consequence


@dataclass(frozen=True)
class LearnExperienceDecision:
    context: str
    features: tuple
    outcomes: tuple
    describe: object
    estimator: object
    propose: object
    encode: object
    choose: object
    minimum: int

    def __call__(self, system, request, result, examination):
        if not system.has_completed(result):
            raise ValueError("Recorded completed activity required")
        if self.minimum < 2:
            raise ValueError("At least two observations required by this policy")
        x,y = self.describe(result,examination)
        record = Consequence(result.instance_id,self.context,tuple(x),tuple(y),result.instance_id)
        # Reuse the existing attributed observation store.
        history = [o["observation"].consequence for o in getattr(system,"_observations",())
                   if o["actor_id"] == result.disciple_id
                   and isinstance(o["observation"],ExperienceObservation)
                   and o["observation"].features == self.features
                   and o["observation"].outcomes == self.outcomes
                   and o["observation"].consequence.context == self.context]
        if any(r.id == record.id for r in history):
            raise ValueError("Activity already observed")
        if len(record.situation)!=len(self.features) or len(record.outcomes)!=len(self.outcomes):
            raise ValueError("Incompatible observation dimensions")
        system.record_observation(result,ExperienceObservation(self.features,self.outcomes,record))
        history.append(record)
        options = tuple(self.propose(system,request,result,examination))
        if len(history)<self.minimum:
            return options[0] if options else None
        model = fit_consequence_model(history,context=self.context,estimator=self.estimator)
        content = LearnedConsequences(self.context,self.features,self.outcomes,tuple(history),model)
        previous = [e for e in system.objects_for(result.disciple_id,LivedExperience)
                    if isinstance(e.acquisitions,LearnedConsequences)
                    and (e.acquisitions.context,e.acquisitions.features,e.acquisitions.outcomes)==
                        (self.context,self.features,self.outcomes)]
        experience = retain_experience(system,(result,),interpret=lambda r,p:(content,()),
                                       context=self.context,previous=previous[-1] if previous else None)
        target = choose_from_experience(system,result.disciple_id,experience,options,
                          context=self.context,encode=self.encode,choose=self.choose)
        if target is not None:
            system.record_observation(result,{"experience_guidance":(experience.id,)})
        return target
