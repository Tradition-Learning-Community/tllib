"""Progressive constitution, not an execution or qualification engine."""
from dataclasses import dataclass, field, replace
from datetime import datetime, timezone
from typing import Any
from uuid import uuid4
from .entities import Master, Disciple, Community
from .objects import OBJECT_TYPES, Capacity


@dataclass(frozen=True)
class Mission:
    enterprise: Any
    population: Any = None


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


class TLSystem:
    def __init__(self, mission: Mission, problem: Problem, *, master=None, disciples=(), verbose=False):
        if not isinstance(mission, Mission) or not isinstance(problem, Problem):
            raise TypeError("Expected Mission and Problem")
        self.verbose = verbose
        self.id = str(uuid4())
        self.mission = mission
        self.problem = problem
        self._actors = {}
        self._objects = {}
        self._resources = {}
        self._associations = []
        self._relations = []
        self._history = []
        self._record("created", self.id)
        if master is not None:
            if not isinstance(master, Master):
                raise TypeError("Expected Master")
            self.add_actor(master)
        for disciple in disciples:
            if not isinstance(disciple, Disciple):
                raise TypeError("Expected Disciple")
            self.add_actor(disciple)

    def _record(self, operation, *subjects):
        self._history.append(Event(operation, subjects))
        if self.verbose:
            print(f'[TL {self.id}] {operation}: {", ".join(subjects)}')

    @property
    def actors(self):
        return tuple(self._actors.values())

    @property
    def objects(self):
        return tuple(self._objects.values())

    @property
    def resources(self):
        return dict(self._resources)

    @property
    def associations(self):
        return tuple(self._associations)

    @property
    def relations(self):
        return tuple(self._relations)

    @property
    def history(self):
        return tuple(self._history)

    def add_actor(self, actor):
        if not isinstance(actor, (Master, Disciple, Community)):
            raise TypeError("Expected TL entity representation")
        if actor.id in self._actors or actor.id in self._objects:
            raise ValueError("Identity already registered")
        self._actors[actor.id] = actor
        self._record("actor_added", actor.id)

    def remove_actor(self, actor_id):
        """At a safe point only; retain history and registered objects."""
        actor = self._actors.pop(actor_id)
        self._associations = [a for a in self._associations if a.actor_id != actor_id]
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

    def add_object(self, obj):
        if not isinstance(obj, OBJECT_TYPES):
            raise TypeError("Expected TL object representation")
        if obj.id in self._objects or obj.id in self._actors:
            raise ValueError("Identity already registered")
        self._objects[obj.id] = obj
        self._record("object_added", obj.id)

    def add_resource(self, name, resource):
        if name in self._resources:
            raise ValueError("Resource name already registered")
        self._resources[name] = resource
        self._record("resource_added", name)

    def associate(self, actor_id, object_id, *, context=None):
        if actor_id not in self._actors or object_id not in self._objects:
            raise KeyError("Association endpoints must be registered")
        association = Association(actor_id, object_id, context)
        self._associations.append(association)
        self._record("associated", actor_id, object_id)
        return association

    def associate_capacity(self, actor_id, capacity_id, *, context=None):
        if not isinstance(self._objects.get(capacity_id), Capacity):
            raise TypeError("Expected registered Capacity")
        return self.associate(actor_id, capacity_id, context=context)

    def relate(self, source_id, target_ids, *, context=None):
        targets = (target_ids,) if isinstance(target_ids, str) else tuple(target_ids)
        if not targets or len(set(targets)) != len(targets) or source_id in targets:
            raise ValueError("Expected distinct relation endpoints")
        actors = [self._actors[key] for key in (source_id, *targets)]
        if any(isinstance(actor, Community) for actor in actors):
            raise NotImplementedError("Community relations deferred")
        if len(targets) > 1 and not (
            isinstance(actors[0], Master) and all(isinstance(a, Disciple) for a in actors[1:])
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
            "masters": sum(isinstance(a, Master) for a in self.actors),
            "disciples": sum(isinstance(a, Disciple) for a in self.actors),
            "resources": len(self._resources),
            "capacity_associations": sum(isinstance(self._objects[a.object_id], Capacity)
                                         for a in self._associations),
            "scientific_conditions": "not_evaluated",
        }
