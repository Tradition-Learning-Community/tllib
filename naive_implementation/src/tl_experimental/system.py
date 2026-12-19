from dataclasses import dataclass, field
from typing import Any
from uuid import uuid4
from .entities import Master, Disciple, Community
from .objects import _Object

@dataclass(frozen=True)
class Mission:
    enterprise: Any
    population: Any = None

@dataclass(frozen=True)
class Problem:
    unknowns: Any
    relations: Any = None

@dataclass
class TLSystem:
    mission: Mission
    problem: Problem
    id: str = field(default_factory=lambda: str(uuid4()), init=False)
    _actors: dict = field(default_factory=dict, init=False, repr=False)
    _objects: dict = field(default_factory=dict, init=False, repr=False)

    @property
    def actors(self):
        return tuple(self._actors.values())

    @property
    def objects(self):
        return tuple(self._objects.values())

    def add_actor(self, actor):
        if not isinstance(actor, (Master, Disciple, Community)):
            raise TypeError('Expected a TL entity representation')
        if actor.id in self._actors:
            raise ValueError('Actor identity already registered')
        self._actors[actor.id] = actor

    def add_object(self, obj):
        if not isinstance(obj, _Object):
            raise TypeError('Expected a TL object representation')
        if obj.id in self._objects:
            raise ValueError('Object identity already registered')
        self._objects[obj.id] = obj
