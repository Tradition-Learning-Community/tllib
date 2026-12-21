"""Initial constitution; no training or scientific qualification."""
from dataclasses import dataclass
from tl_experimental import Master, Disciple, Community, TLSystem, Problem
from .mission import build_mission
from .principles import initial_principles
from .messages import class_messages

@dataclass
class Constitution:
    system: TLSystem
    master: Master
    disciples: tuple
    community: Community
    messages: tuple
    principles: tuple

def constitute(operations, *, names, initial_size, seed=0):
    names = tuple(names)
    if not names or len(set(names)) != len(names):
        raise ValueError("Distinct initial Disciple names required")
    ids = operations.subset(initial_size, seed)
    messages = class_messages(operations, ids)
    with operations.report.operation("constitute TL system"):
        mission = build_mission()
        master = Master("M0")
        disciples = tuple(Disciple(name) for name in names)
        community = Community("C0")
        system = TLSystem(mission, Problem("Unknown visual classification relations"),
                          master=master)
        system.recruit(master, disciples)
        system.set_cohort("initial", tuple(d.id for d in disciples))
        system.add_actor(community)
        system.set_community_participants(community, (master, *disciples))
        for actor in (master, *disciples):
            system.relate(actor.id, community.id)
        principles = initial_principles()
        for obj in (*messages, *principles):
            system.add_object(obj)
            system.associate(master.id, obj.id)
        system.add_resource("training", "MeasuredOperations training partition")
        system.add_resource("validation", "MeasuredOperations validation partition")
        return Constitution(system, master, disciples, community, messages, principles)
