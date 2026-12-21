"""Progressive constitution, not an execution or qualification engine."""
from copy import deepcopy
from threading import RLock
import json
from pathlib import Path
from dataclasses import dataclass, field, replace
from datetime import datetime, timezone
from typing import Any
from uuid import uuid4
from .entities import Master, Disciple, Community
from .objects import OBJECT_TYPES, Capacity


@dataclass(frozen=True)
class Mission:
    """Open enterprise in a population; composition does not solve it.

    Builder operations return a new definition. Callbacks are supplied by the
    application and must be importable/pickleable for session persistence.
    Membership and constraints return True, False or None (undetermined).
    """
    enterprise: Any = None
    population: Any = None
    properties: tuple = ()
    membership_rules: tuple = ()
    constraints: tuple = ()

    def define_domain(self, domain):
        return replace(self, population=domain)

    def define_enterprise(self, enterprise):
        return replace(self, enterprise=enterprise)

    def add_property(self, operator):
        if not callable(operator):
            raise TypeError("Expected property operator")
        return replace(self, properties=self.properties + (operator,))

    def add_membership(self, predicate):
        if not callable(predicate):
            raise TypeError("Expected membership predicate")
        return replace(self, membership_rules=self.membership_rules + (predicate,))

    def add_constraint(self, predicate):
        if not callable(predicate):
            raise TypeError("Expected enterprise constraint")
        return replace(self, constraints=self.constraints + (predicate,))

    @staticmethod
    def _decision(value):
        if value is None:
            return None
        if type(value) is bool:
            return value
        # Accept scalar boolean values from numerical providers, not arrays.
        if getattr(value, "ndim", None) == 0 and getattr(
                getattr(value, "dtype", None), "kind", None) == "b":
            return bool(value)
        raise TypeError("Expected scalar boolean or None")

    def membership(self, element):
        """Conjoin explicit necessary conditions; unknown is not exclusion."""
        checks = self.membership_rules
        domain_check = getattr(self.population, "membership", None)
        if callable(domain_check):
            checks = (domain_check,) + checks
        if not checks:
            return None
        unknown = False
        for check in checks:
            value = self._decision(check(element))
            if value is False:
                return False
            unknown |= value is None
        return None if unknown else True

    def characterize(self, element):
        if self.membership(element) is False:
            raise ValueError("Element outside known population conditions")
        return tuple(operator(element) for operator in self.properties)

    def examine(self, candidate, *args, **kwargs):
        """Evaluate supplied constraints, not scientific qualification."""
        return tuple(self._decision(rule(candidate, *args, **kwargs))
                     for rule in self.constraints)


@dataclass(frozen=True)
class Problem:
    unknowns: Any
    relations: Any = None


@dataclass(frozen=True)
class Association:
    actor_id: str
    object_id: str
    context: Any = None


@dataclass(frozen=True)
class Relation:
    source_id: str
    target_ids: tuple[str, ...]
    context: Any = None


@dataclass(frozen=True)
class Event:
    operation: str
    subjects: tuple[str, ...]
    timestamp: str = field(default_factory=lambda: datetime.now(timezone.utc).isoformat())


@dataclass(frozen=True)
class CollectiveResult:
    """Technical result of a collaborative computation, not a TL entity/object."""
    id: str
    cohort: str
    authors: tuple[str, ...]
    input_activities: tuple[str, ...]
    output: Any


class TLSystem:
    def __init__(self, mission: Mission, problem: Problem, *, master=None, disciples=(), verbose=False):
        if not isinstance(mission, Mission) or not isinstance(problem, Problem):
            raise TypeError("Expected Mission and Problem")
        self.verbose = verbose
        self.id = str(uuid4())
        self.mission = mission
        self.problem = problem
        self._lock = RLock()
        self._actors = {}
        self._retired_actors = {}
        self._objects = {}
        self._resources = {}
        self._associations = []
        self._relations = []
        self._history = []
        self._observations = []
        self._relay_ids = set()
        self._cohorts = {}
        self._community_participants = {}
        self._collaborations = {}
        self._generations = {}
        self._record("created", self.id)
        if master is not None:
            if not isinstance(master, Master):
                raise TypeError("Expected Master")
            self.add_actor(master)
        for disciple in disciples:
            if not isinstance(disciple, Disciple):
                raise TypeError("Expected Disciple")
            self.add_actor(disciple)

    def __getstate__(self):
        state = dict(self.__dict__)
        state.pop("_lock", None)
        state.pop("_event_journal", None)
        return state

    def __setstate__(self, state):
        self.__dict__.update(state)
        self._lock = RLock()

    def observe_to(self, path):
        """Enable a local append-only event journal at a safe point."""
        path = Path(path).resolve()
        path.parent.mkdir(parents=True, exist_ok=True)
        with self._lock:
            with path.open("x", encoding="utf-8") as stream:
                for event in self._history:
                    stream.write(json.dumps({"system": self.id, "operation": event.operation,
                                             "subjects": event.subjects, "timestamp": event.timestamp}) + "\n")
            self._event_journal = path
            self._journal_error = None

    def _record(self, operation, *subjects):
        with self._lock:
            event = Event(operation, subjects)
            self._history.append(event)
            journal = getattr(self, "_event_journal", None)
            if journal is not None:
                try:
                    with journal.open("a", encoding="utf-8") as stream:
                        stream.write(json.dumps({"system": self.id, "operation": operation,
                                                 "subjects": subjects, "timestamp": event.timestamp}) + "\n")
                except (OSError, TypeError) as exc:
                    self._journal_error = str(exc)
                    self._event_journal = None
        if self.verbose:
            print(f'[TL {self.id}] {operation}: {", ".join(subjects)}')

    @property
    def journal_error(self):
        """Last diagnostic journal failure, if any."""
        return getattr(self, "_journal_error", None)

    def stop_observing(self):
        with self._lock:
            self._event_journal = None

    @property
    def actors(self):
        return tuple(self._actors.values())

    def is_master(self, actor):
        """An active Master role, including an experimentally enabled relay."""
        return isinstance(actor, (Master, Disciple)) and self._actors.get(actor.id) is actor and (
            isinstance(actor, Master) or actor.id in self._relay_ids
        )

    @property
    def masters(self):
        return tuple(a for a in self.actors if self.is_master(a))

    @property
    def cohorts(self):
        return dict(self._cohorts)

    @property
    def community_participants(self):
        """Explicit known active participation; not qualified membership."""
        return dict(getattr(self, "_community_participants", {}))

    @property
    def collaborations(self):
        """Recorded cooperative occurrences, including failures, without model outputs."""
        return tuple(deepcopy(record) for record in getattr(self, "_collaborations", {}).values())

    def set_community_participants(self, community, participants):
        """Declare an application's known participants without inferring admission."""
        if not isinstance(community, Community) or self._actors.get(community.id) is not community:
            raise ValueError("Registered Community required")
        participants = tuple(participants)
        if any(not isinstance(a, (Master, Disciple)) or self._actors.get(a.id) is not a
               for a in participants):
            raise ValueError("Active registered Masters or Disciples required")
        ids = tuple(a.id for a in participants)
        if len(set(ids)) != len(ids):
            raise ValueError("Distinct participants required")
        with self._lock:
            if not hasattr(self, "_community_participants"):
                self._community_participants = {}
            self._community_participants[community.id] = ids
            self._record("community_participants", community.id, *ids)
        return ids

    @property
    def generations(self):
        """Explicit candidate memberships, not inferred generation recognition."""
        return dict(self._generations)

    @property
    def filiations(self):
        """Historical recruitment links, independent of active guidance relations."""
        return tuple(dict.fromkeys(e.subjects for e in self.history
                                   if e.operation == "recruited"))

    def descendants(self, actor_id):
        """Technical reachability of recruitment links, not a generation number."""
        seen, result, queue = {actor_id}, [], [actor_id]
        links = {}
        for parent, child in self.filiations:
            links.setdefault(parent, []).append(child)
        for source in queue:
            for child in links.get(source, ()):
                if child not in seen:
                    seen.add(child)
                    result.append(child)
                    queue.append(child)
        return tuple(result)

    @property
    def objects(self):
        return tuple(self._objects.values())

    @property
    def resources(self):
        return dict(self._resources)

    @property
    def associations(self):
        """Associations of active participants only."""
        with self._lock:
            return tuple(a for a in self._associations if a.actor_id in self._actors)

    def historical_associations(self, actor_id):
        """Retained associations, including those of a departed participant."""
        with self._lock:
            if actor_id not in self._actors and actor_id not in getattr(self, "_retired_actors", {}):
                raise KeyError(actor_id)
            return tuple(a for a in self._associations if a.actor_id == actor_id)

    @property
    def relations(self):
        return tuple(self._relations)

    @property
    def history(self):
        return tuple(self._history)

    @property
    def observations(self):
        """Explicit examination outputs, not inferred qualifications."""
        return self.observations_for()

    def observations_for(self, *, actor_id=None, practice_id=None, activity_id=None,
                         object_id=None):
        """Read attributed observations without mutating retained evidence."""
        filters = {"actor_id": actor_id, "practice_id": practice_id,
                   "activity_id": activity_id, "object_id": object_id}
        with self._lock:
            return tuple(deepcopy(item) for item in getattr(self, "_observations", ())
                         if all(value is None or item[key] == value
                                for key, value in filters.items()))

    def record_observation(self, result, observation, *, object_id=None):
        if not self.has_completed(result):
            raise ValueError("Recorded completed activity required")
        if object_id is not None and object_id not in self._objects:
            raise KeyError(object_id)
        with self._lock:
            if not hasattr(self, "_observations"):
                self._observations = []
            self._observations.append({
                "activity_id": result.instance_id, "actor_id": result.disciple_id,
                "practice_id": result.practice_id, "object_id": object_id,
                "observation": deepcopy(observation),
            })

    def record_master_observation(self, master, result, observation):
        """Attribute an examination to its active Master, not the Disciple."""
        with self._lock:
            if not self.is_master(master) or not self.has_finished(result):
                raise ValueError("Registered Master and recorded finished activity required")
            if not any(r.source_id == master.id and result.disciple_id in r.target_ids
                       for r in self._relations):
                raise ValueError("Explicit guidance relation required")
            if not hasattr(self, "_observations"):
                self._observations = []
            self._observations.append({
                "activity_id": result.instance_id, "actor_id": master.id,
                "practice_id": result.practice_id, "object_id": None,
                "observation": deepcopy(observation), "role": "master",
                "disciple_id": result.disciple_id,
            })
            self._record("master_examined", master.id, result.instance_id)

    @staticmethod
    def _validate_identifier(value):
        if not isinstance(value, str) or not value.strip():
            raise ValueError("Expected a non-empty string identifier")

    def _historical_actor_id(self, actor_id):
        return any(e.operation == "actor_added" and e.subjects == (actor_id,)
                   for e in self._history)

    def _validate_candidate(self, actor):
        self._validate_identifier(actor.id)
        if actor.id in self._objects or (actor.id in self._actors and self._actors[actor.id] is not actor):
            raise ValueError("Conflicting identity")
        if actor.id not in self._actors and self._historical_actor_id(actor.id):
            raise ValueError("Retired identity; use restore_actor")

    def add_actor(self, actor):
        with self._lock:
            if not isinstance(actor, (Master, Disciple, Community)):
                raise TypeError("Expected TL entity representation")
            self._validate_candidate(actor)
            if actor.id in self._actors or actor.id in self._objects:
                raise ValueError("Identity already registered")
            self._actors[actor.id] = actor
            self._record("actor_added", actor.id)

    def remove_actor(self, actor_id):
        """At a safe point only; retain history and registered objects."""
        with self._lock:
            actor = self._actors.pop(actor_id)
            if not hasattr(self, "_retired_actors"):
                self._retired_actors = {}
            self._retired_actors[actor_id] = actor
            self._relay_ids.discard(actor_id)
            for name, members in tuple(self._cohorts.items()):
                if actor_id in members:
                    self.set_cohort(name, (i for i in members if i != actor_id))
            for community_id, members in tuple(self.community_participants.items()):
                if community_id == actor_id:
                    del self._community_participants[community_id]
                    self._record("community_participation_removed", community_id)
                elif actor_id in members:
                    self.set_community_participants(self._actors[community_id],
                        (self._actors[i] for i in members if i != actor_id))
            relations = []
            for r in self._relations:
                if r.source_id == actor_id:
                    continue
                targets = tuple(t for t in r.target_ids if t != actor_id)
                if targets:
                    relations.append(r if targets == r.target_ids else replace(r, target_ids=targets))
            self._relations = relations
            self._record("actor_removed", actor_id)
            return actor

    def restore_actor(self, actor_id: str):
        """Restore the original participant and retained contents, not relations or relay roles."""
        with self._lock:
            retired = getattr(self, "_retired_actors", {})
            if actor_id in self._actors or actor_id in self._objects:
                raise ValueError("Identity already registered")
            if actor_id not in retired:
                raise KeyError("No retained participant for this identity")
            actor = retired.pop(actor_id)
            self._actors[actor_id] = actor
            self._record("actor_restored", actor_id)
            return actor

    def set_cohort(self, name, disciple_ids):
        """Create or update a collective of active Disciples; overlap is allowed."""
        members = tuple(disciple_ids)
        for identifier in members:
            self._validate_identifier(identifier)
        if not isinstance(name, str) or not name.strip() or len(set(members)) != len(members):
            raise ValueError("Cohort name and distinct members required")
        if any(not isinstance(self._actors.get(i), Disciple) for i in members):
            raise ValueError("Cohort members must be registered Disciples")
        self._cohorts[name] = members
        self._record("cohort_members", name, *members)
        return members

    def set_generation(self, name, actor_ids):
        """Record a proposed contextual membership; no automatic partition."""
        members = tuple(actor_ids)
        for identifier in members:
            self._validate_identifier(identifier)
        if not isinstance(name, str) or not name.strip() or len(set(members)) != len(members):
            raise ValueError("Generation name and distinct participants required")
        if any(not isinstance(self._actors.get(i), (Master, Disciple)) for i in members):
            raise ValueError("Registered participants required")
        self._generations[name] = members
        self._record("generation_members_proposed", name, *members)
        return members

    def recruit(self, master, disciples):
        """Register participants and explicit formation links; reuse guidance relations."""
        with self._lock:
            if not self.is_master(master):
                raise ValueError("Registered Master role required")
            disciples = tuple(disciples)
            if not disciples or any(not isinstance(d, Disciple) for d in disciples):
                raise ValueError("Expected candidate Disciples")
            ids = tuple(d.id for d in disciples)
            for identifier in ids:
                self._validate_identifier(identifier)
            if len(set(ids)) != len(ids) or master.id in ids:
                raise ValueError("Expected distinct formation endpoints")
            for d in disciples:
                self._validate_candidate(d)
                if master.id in self.descendants(d.id):
                    raise ValueError("Recruitment would create a historical filiation cycle")
            for d in disciples:
                if d.id not in self._actors:
                    self.add_actor(d)
            missing = tuple(i for i in ids if not any(r.source_id == master.id and i in r.target_ids
                                                     for r in self._relations))
            if missing:
                self.relate(master.id, missing)
            existing = set(self.filiations)
            for i in ids:
                if (master.id, i) not in existing:
                    self._record("recruited", master.id, i)
            return disciples

    def has_finished(self, result):
        """Check recorded occurrence, attribution and terminal status.

        This is technical provenance, not authentication of arbitrary native
        output payloads. Checkpoints and supplied results must be trusted.
        """
        from .execution import RunResult
        if not isinstance(result, RunResult) or result.status not in ("completed", "failed"):
            return False
        started = (result.instance_id, result.disciple_id, result.practice_id)
        with self._lock:
            return (any(e.operation == "practice_started" and e.subjects == started
                        for e in self._history)
                    and any(e.operation == "practice_" + result.status
                            and e.subjects == (result.instance_id,) for e in self._history))

    def has_completed(self, result):
        """Check a successful realization's recorded technical provenance."""
        return getattr(result, "status", None) == "completed" and self.has_finished(result)

    def promote_experimentally(self, disciple, origin, result, *, aspirants, policy):
        """Enable a Master role by explicit experimental decision, not scientific validation."""
        if not isinstance(disciple, Disciple) or self._actors.get(disciple.id) is not disciple:
            raise ValueError("Registered Disciple required")
        if self.is_master(disciple):
            raise ValueError("Master role already enabled")
        if not self.is_master(origin) or (origin.id, disciple.id) not in self.filiations:
            raise ValueError("Recorded formation by the originating Master required")
        if not self.has_completed(result) or result.disciple_id != disciple.id:
            raise ValueError("Recorded completed activity of the candidate required")
        aspirants = tuple(aspirants)
        if (not aspirants or any(not isinstance(d, Disciple) or d.id == disciple.id
                                 for d in aspirants)
                or len({d.id for d in aspirants}) != len(aspirants)):
            raise ValueError("At least one distinct candidate aspirant required")
        for d in aspirants:
            self._validate_candidate(d)
            if disciple.id in self.descendants(d.id):
                raise ValueError("Aspirant would create a historical filiation cycle")
        if not callable(policy):
            raise TypeError("Expected callable experimental policy")
        decision = policy(result)
        if (not isinstance(decision, dict) or type(decision.get("accepted")) is not bool
                or type(decision.get("origin_agrees")) is not bool):
            raise ValueError("Explicit experimental decision and origin agreement required")
        accepted = decision["accepted"] and decision["origin_agrees"]
        self._record("relay_examined_experimentally", origin.id, disciple.id,
                     result.instance_id, "accepted" if accepted else "rejected",
                     "criterion_accepted" if decision["accepted"] else "criterion_rejected",
                     "origin_agreed" if decision["origin_agrees"] else "origin_refused",
                     str(decision.get("reason", "")), *(d.id for d in aspirants))
        if not accepted:
            return None
        self._relay_ids.add(disciple.id)
        self._record("relay_enabled_experimentally", origin.id, disciple.id, result.instance_id)
        return disciple

    def collaborate(self, cohort, results, combine):
        """Compatibility surface returning only the ordinary computation output."""
        return self.collaborate_recorded(cohort, results, combine).output

    def collaborate_recorded(self, cohort, results, combine):
        """Execute a cooperative computation with attribution and candidate productions."""
        results = tuple(results)
        if len(results) < 2 or any(not self.has_completed(r) for r in results):
            raise ValueError("At least two recorded completed realizations required")
        authors = tuple(r.disciple_id for r in results)
        members = self._cohorts[cohort]
        if len(set(authors)) != len(authors) or not set(authors) <= set(members):
            raise ValueError("Distinct members of this Cohort required")
        if not callable(combine):
            raise TypeError("Expected callable collective operation")
        occurrence = str(uuid4())
        activities = tuple(r.instance_id for r in results)
        record = {"id": occurrence, "cohort": cohort, "authors": authors,
                  "input_activities": activities, "members": members, "status": "running",
                  "object_ids": ()}
        with self._lock:
            if not hasattr(self, "_collaborations"):
                self._collaborations = {}
            self._collaborations[occurrence] = record
            self._record("cohort_collaboration_started", occurrence, cohort, *authors)
        try:
            # Never hold the engine lock across the supplied computation.
            output = combine(results)
            discoveries = ()
            if isinstance(output, dict) and "tl_discoveries" in output:
                declared = output["tl_discoveries"]
                if not isinstance(declared, (list, tuple)):
                    raise TypeError("Collective discoveries must be a list or tuple")
                discoveries = tuple(declared)
                if any(not isinstance(obj, OBJECT_TYPES) for obj in discoveries):
                    raise TypeError("Collective discoveries must be TL objects")
            with self._lock:
                if self._cohorts.get(cohort) != members or not set(authors) <= self._actors.keys():
                    raise ValueError("Cohort membership changed during collaboration")
                ids = tuple(obj.id for obj in discoveries)
                for identifier in ids:
                    self._validate_identifier(identifier)
                if len(set(ids)) != len(ids) or any(
                        i in self._objects or i in self._actors or self._historical_actor_id(i)
                        for i in ids):
                    raise ValueError("Collective production identity already registered")
                for obj in discoveries:
                    self.add_object(obj)
                    for author in authors:
                        self.associate(author, obj.id, context={"collaboration": occurrence})
                    self._record("collective_object_discovered", occurrence, obj.id)
                record.update(status="completed", object_ids=ids)
                self._record("cohort_collaborated", cohort, *activities)
                self._record("cohort_collaboration_completed", occurrence)
        except Exception as exc:
            with self._lock:
                record.update(status="failed", error=f"{type(exc).__name__}: {exc}")
                self._record("cohort_collaboration_failed", occurrence)
            raise
        return CollectiveResult(occurrence, cohort, authors, activities, output)

    def recorded_collaboration(self, result):
        """Resolve completed provenance from the system, not from a caller's output."""
        if not isinstance(result, CollectiveResult):
            raise TypeError("Expected collective result")
        record = getattr(self, "_collaborations", {}).get(result.id)
        if (record is None or record["status"] != "completed"
                or (record["cohort"], record["authors"], record["input_activities"])
                != (result.cohort, result.authors, result.input_activities)):
            raise ValueError("Recorded completed collaboration required")
        return deepcopy(record)

    def add_object(self, obj):
        with self._lock:
            if not isinstance(obj, OBJECT_TYPES):
                raise TypeError("Expected TL object representation")
            self._validate_identifier(obj.id)
            if obj.id in self._objects or obj.id in self._actors or self._historical_actor_id(obj.id):
                raise ValueError("Identity already registered")
            self._objects[obj.id] = obj
            self._record("object_added", obj.id)

    def add_resource(self, name, resource):
        self._validate_identifier(name)
        if name in self._resources:
            raise ValueError("Resource name already registered")
        self._resources[name] = resource
        self._record("resource_added", name)

    def associate(self, actor_id, object_id, *, context=None):
        with self._lock:
            self._validate_identifier(actor_id)
            self._validate_identifier(object_id)
            if actor_id not in self._actors or object_id not in self._objects:
                raise KeyError("Association endpoints must be registered")
            association = Association(actor_id, object_id, context)
            self._associations.append(association)
            self._record("associated", actor_id, object_id)
            return association

    def objects_for(self, actor_id, object_type=None):
        """Resolve associated objects without interpreting their payloads."""
        with self._lock:
            self._validate_identifier(actor_id)
            if actor_id not in self._actors:
                raise KeyError(actor_id)
            if object_type is not None and object_type not in OBJECT_TYPES:
                raise TypeError("Expected fundamental object class")
            ids = dict.fromkeys(a.object_id for a in self._associations
                                if a.actor_id == actor_id)
            return tuple(self._objects[i] for i in ids
                         if object_type is None or isinstance(self._objects[i], object_type))

    def register_acquisition(self, actor_id, obj, *, result=None, context=None):
        """Register an explicitly identified candidate content, with optional activity provenance.

        Registration and provenance do not establish scientific qualification.
        """
        with self._lock:
            self._validate_identifier(actor_id)
            if actor_id not in self._actors:
                raise KeyError(actor_id)
            if result is not None and (not self.has_completed(result) or result.disciple_id != actor_id):
                raise ValueError("Invalid supplied activity provenance")
            self.add_object(obj)
            self.associate(actor_id, obj.id, context=context)
            self._record("acquisition_registered", actor_id, obj.id,
                         *((result.instance_id,) if result is not None else ()))
            return obj

    def transform_acquisition(self, actor_id, previous_id, obj, *, result=None):
        """Register a successor content while retaining the original and its provenance."""
        with self._lock:
            previous = {item.id: item for item in self.objects_for(actor_id)}[previous_id]
            if type(previous) is not type(obj):
                raise TypeError("A successor must retain the fundamental object type")
            self.register_acquisition(actor_id, obj, result=result,
                                      context={"derived_from": previous_id})
            self._record("acquisition_transformed", actor_id, previous_id, obj.id)
            if result is not None:
                self._record("object_transformed", result.instance_id, actor_id, previous_id, obj.id)
            return obj

    def examine_competence(self, actor_id, competence_id, result, *, examiner):
        """Observe a manifestation with a supplied protocol, without qualification."""
        from .objects import Competence
        candidates = {obj.id: obj for obj in self.objects_for(actor_id, Competence)}
        competence = candidates[competence_id]
        if not self.has_completed(result) or result.disciple_id != actor_id:
            raise ValueError("Recorded activity of this participant required")
        if not callable(examiner):
            raise TypeError("Explicit examination protocol required")
        observation = examiner(competence, result)
        self.record_observation(result, observation, object_id=competence_id)
        self._record("competence_examined_experimentally", actor_id,
                     competence_id, result.instance_id)
        return observation

    def associate_capacity(self, actor_id, capacity_id, *, context=None):
        if not isinstance(self._objects.get(capacity_id), Capacity):
            raise TypeError("Expected registered Capacity")
        return self.associate(actor_id, capacity_id, context=context)

    def relate(self, source_id, target_ids, *, context=None):
        with self._lock:
            targets = (target_ids,) if isinstance(target_ids, str) else tuple(target_ids)
            for identifier in (source_id, *targets):
                self._validate_identifier(identifier)
            if not targets or len(set(targets)) != len(targets) or source_id in targets:
                raise ValueError("Expected distinct relation endpoints")
            actors = [self._actors[key] for key in (source_id, *targets)]
            communities = sum(isinstance(actor, Community) for actor in actors)
            if communities and (communities != 1 or len(actors) != 2):
                raise ValueError("Expected explicit dyadic Master/Disciple–Community relation")
            if len(targets) > 1 and not (
                self.is_master(actors[0]) and all(isinstance(a, Disciple) for a in actors[1:])
            ):
                raise ValueError("Only Master to multiple Disciples is represented")
            relation = Relation(source_id, targets, context)
            self._relations.append(relation)
            self._record("related", source_id, *targets)
            return relation

    def inspect_structure(self):
        """Technical inventory only; no scientific readiness assertion."""
        return {
            "mission_present": self.mission.enterprise is not None,
            "problem_present": self.problem.unknowns is not None,
            "masters": len(self.masters),
            "experimental_relays": len(self._relay_ids),
            "cohorts": len(self._cohorts),
            "communities": sum(isinstance(a, Community) for a in self.actors),
            "disciples": sum(isinstance(a, Disciple) for a in self.actors),
            "resources": len(self._resources),
            "capacity_associations": sum(isinstance(self._objects[a.object_id], Capacity)
                                         for a in self.associations),
            "scientific_conditions": "not_evaluated",
        }

