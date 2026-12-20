"""Explicit local guidance and examination; no automatic scientific qualification."""
from dataclasses import dataclass, field, replace
from copy import deepcopy
from uuid import uuid4
from .entities import Disciple
from .objects import Message, Principle, Practice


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
    proposed_practice: Practice | None = None


def guide(system, master, instance, intervention):
    if master is None or not system.is_master(master):
        raise ValueError("Registered Master required")
    if not any(isinstance(a, Disciple) and a.id == instance.disciple_id for a in system.actors):
        raise ValueError("Registered Disciple required")
    if not any(r.source_id == master.id and instance.disciple_id in r.target_ids for r in system.relations):
        raise ValueError("Explicit guidance relation required")
    if any(not isinstance(obj, (Message, Principle)) for obj in intervention.contents):
        raise TypeError("Expected Message or Principle")
    proposed = intervention.proposed_practice
    if proposed is not None and not isinstance(proposed, Practice):
        raise TypeError("Expected Practice proposal")
    base = proposed if proposed is not None else instance.practice
    registered = {o.id: o for o in system.objects}
    for obj in (*intervention.contents, base):
        if obj.id in registered and registered[obj.id] is not obj:
            raise ValueError("Conflicting content identity")
        registered[obj.id] = obj
    practice = base.adapt(**intervention.changes) if intervention.changes else base
    config = deepcopy(instance.configuration)
    if {"tl_contents", "tl_associated_contents"} & config.keys():
        raise ValueError("Reserved TL object configuration key")
    for obj in (*intervention.contents, practice):
        system._validate_identifier(obj.id)
        if obj.id not in registered or not any(o is obj for o in system.objects):
            if any(a.id == obj.id for a in system.actors) or system._historical_actor_id(obj.id):
                raise ValueError("Conflicting participant identity")
    if proposed is not None:
        if not any(o is proposed for o in system.objects):
            system.add_object(proposed)
        transmission = Transmission(master.id, instance.disciple_id, proposed.id)
        system.associate(instance.disciple_id, proposed.id, context=transmission)
        system._record("practice_offered", transmission.id, master.id,
                       instance.disciple_id, proposed.id)
    for obj in intervention.contents:
        if not any(o.id == obj.id for o in system.objects):
            system.add_object(obj)
        elif not any(o is obj for o in system.objects):
            raise ValueError("Conflicting content identity")
        transmission = Transmission(master.id, instance.disciple_id, obj.id)
        system.associate(instance.disciple_id, obj.id, context=transmission)
        system._record("content_offered", transmission.id, master.id, instance.disciple_id, obj.id)
    if intervention.changes:
        system.add_object(practice)
        system.associate(instance.disciple_id, practice.id, context={"derived_from": base.id, "master": master.id})
        system._record("practice_adapted", base.id, practice.id, instance.disciple_id)
    received = tuple(obj.id for obj in intervention.contents)
    return replace(instance, practice=practice, configuration=config, id=str(uuid4()),
                   object_ids=tuple(dict.fromkeys((*instance.object_ids, *received))))

