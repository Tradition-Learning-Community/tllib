"""Explicit local guidance and examination; no automatic scientific qualification."""
from dataclasses import dataclass, field
from copy import deepcopy
from uuid import uuid4
from .entities import Master, Disciple
from .objects import Message, Principle
from .execution import PracticeInstance


@dataclass(frozen=True)
class Transmission:
    master_id: str
    disciple_id: str
    object_id: str
    id: str = field(default_factory=lambda: str(uuid4()))


@dataclass(frozen=True)
class Intervention:
    contents: tuple = ()
    changes: dict = field(default_factory=dict)
    stop: bool = False


def guide(system, master, instance, intervention):
    if not isinstance(master, Master) or not any(a is master for a in system.actors):
        raise ValueError("Registered Master required")
    if not any(isinstance(a, Disciple) and a.id == instance.disciple_id for a in system.actors):
        raise ValueError("Registered Disciple required")
    if not any(r.source_id == master.id and instance.disciple_id in r.target_ids for r in system.relations):
        raise ValueError("Explicit guidance relation required")
    if any(not isinstance(obj, (Message, Principle)) for obj in intervention.contents):
        raise TypeError("Expected Message or Principle")
    practice = instance.practice.adapt(**intervention.changes) if intervention.changes else instance.practice
    received = []
    for obj in intervention.contents:
        if not any(o.id == obj.id for o in system.objects):
            system.add_object(obj)
        elif not any(o is obj for o in system.objects):
            raise ValueError("Conflicting content identity")
        transmission = Transmission(master.id, instance.disciple_id, obj.id)
        system.associate(instance.disciple_id, obj.id, context=transmission)
        system._record("content_offered", transmission.id, master.id, instance.disciple_id, obj.id)
        received.append(deepcopy(obj))
    if intervention.changes:
        system.add_object(practice)
        system._record("practice_adapted", instance.practice.id, practice.id, instance.disciple_id)
    config = deepcopy(instance.configuration)
    if received:
        config["tl_contents"] = tuple(config.get("tl_contents", ())) + tuple(received)
    return PracticeInstance(practice, instance.disciple_id, instance.framework, config)
