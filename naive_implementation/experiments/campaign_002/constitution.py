"""Initial constitution; no training or scientific qualification."""
from dataclasses import dataclass, field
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
    cohort_objectives: dict = field(default_factory=dict)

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
        system.set_generation("G1", tuple(d.id for d in disciples))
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


def recruit_branch(constitution, relay, *, names, cohort_members, cohort_name,
                   objective, generation=None):
    """Explicit experimental recruitment at a safe point; no automatic promotion."""
    system = constitution.system
    names, cohort_members = tuple(names), tuple(cohort_members)
    if not system.is_master(relay) or not isinstance(relay, Disciple):
        raise ValueError("An active examined relay is required")
    if (not names or len(set(names)) != len(names)
            or any(not isinstance(n, str) or not n.strip() for n in names)
            or set(names) & {a.name for a in system.actors}):
        raise ValueError("Distinct new names required")
    if (len(cohort_members) < 2 or len(set(cohort_members)) != len(cohort_members)
            or not set(cohort_members) <= set(names)):
        raise ValueError("Explicit cohort subset required")
    if (not isinstance(cohort_name, str) or not cohort_name.strip()
            or cohort_name in system.cohorts
            or not isinstance(objective, str) or not objective.strip()):
        raise ValueError("New cohort name and explicit common objective required")
    if generation is not None and (not isinstance(generation, str) or not generation.strip()):
        raise ValueError("Invalid generation name")
    children = tuple(Disciple(n) for n in names)
    by_name = {d.name: d for d in children}
    system.recruit(relay, children)
    system.set_cohort(cohort_name, tuple(by_name[n].id for n in cohort_members))
    constitution.cohort_objectives[cohort_name] = objective
    if generation is not None:
        previous = system.generations.get(generation, ())
        system.set_generation(generation, (*previous, *(d.id for d in children)))
    community = constitution.community
    participants = set(system.community_participants.get(community.id, ()))
    participants.update(d.id for d in children)
    system.set_community_participants(community,
        tuple(a for a in system.actors if a.id in participants))
    for child in children:
        system.relate(child.id, community.id)
    return children
