"""Structural representations; construction is not scientific qualification.

Frozen records protect field bindings, not arbitrary numerical payloads.
Payload ownership is explicit: callers must not mutate shared definitions
in place. Practice.adapt creates an independent definition.
"""
from dataclasses import dataclass, field
from typing import Any
from uuid import uuid4


@dataclass(frozen=True, kw_only=True)
class _Object:
    id: str = field(default_factory=lambda: str(uuid4()))


@dataclass(frozen=True)
class Message(_Object):
    content: Any
    source: Any = None


@dataclass(frozen=True)
class Principle(_Object):
    knowledge: Any
    support: Any = None


@dataclass(frozen=True)
class Value(_Object):
    orientation: Any


@dataclass(frozen=True)
class Virtue(_Object):
    disposition: Any
    evidence: tuple = ()

    def __post_init__(self):
        object.__setattr__(self, "evidence", tuple(self.evidence))


@dataclass(frozen=True)
class Capacity(_Object):
    possibility: Any
    context: Any = None


@dataclass(frozen=True)
class Competence(_Object):
    mastery: Any
    examination: Any
    context: Any = None


@dataclass(frozen=True)
class Practice(_Object):
    operations: Any = None
    configuration: Any = None
    conditions: Any = None
    algorithm: Any = None
    criterion: Any = None
    optimizer: Any = None
    model: Any = None
    methods: Any = None
    derived_from: str | None = None

    def adapt(self, **changes: Any) -> "Practice":
        """Independent definition; provenance is not scientific transmission."""
        from dataclasses import replace
        from copy import deepcopy
        if {'id', 'derived_from'} & changes.keys():
            raise ValueError('Identity and provenance are managed internally')
        return replace(deepcopy(self), id=str(uuid4()), derived_from=self.id,
                       **deepcopy(changes))


@dataclass(frozen=True)
class LivedExperience(_Object):
    acquisitions: Any
    supports: tuple = ()
    context: Any = None

    def __post_init__(self):
        object.__setattr__(self, "supports", tuple(self.supports))


OBJECT_TYPES = (Message, Principle, Value, Virtue, Capacity, Competence,
                Practice, LivedExperience)
