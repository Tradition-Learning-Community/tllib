import pytest
from tl_experimental import (
    Mission, Problem, TLSystem, Master, Disciple, Community, Message,
    Principle, Value, Virtue, Capacity, Competence, Practice, LivedExperience,
)


def test_progressive_foundation():
    system = TLSystem(Mission("Discover a relation"), Problem("Unknown relation"))
    assert not system.objects
    master, disciple = Master("M0"), Disciple("D0")
    system.add_actor(master)
    system.add_actor(disciple)
    assert master.id != disciple.id
    practice = Practice("Explore observations")
    system.add_object(practice)
    assert system.objects == (practice,)
    with pytest.raises(ValueError):
        system.add_actor(disciple)
    with pytest.raises(TypeError):
        system.add_actor(object())


def test_distinct_objects_and_associations():
    d = Disciple("D")
    s = TLSystem(Mission("E"), Problem("P"), disciples=[d])
    objects = [Message([1]), Principle("relation"), Value("orientation"),
               Virtue("disposition"), Capacity("estimate"),
               Competence("mastery", "exam reference"), Practice("fit"),
               LivedExperience("acquisition")]
    for obj in objects:
        s.add_object(obj)
        s.associate(d.id, obj.id)
    assert len({type(obj) for obj in s.objects}) == 8
    assert len(s.associations) == 8
    with pytest.raises(KeyError):
        s.associate(d.id, "unknown")


def test_resources_are_not_actors_or_capacities():
    s = TLSystem(Mission("E"), Problem("P"))
    s.add_resource("model", object())
    assert not s.actors and not s.objects
    assert s.inspect_structure()["scientific_conditions"] == "not_evaluated"
    d = Disciple("D")
    s.add_actor(d)
    c = Capacity("predict")
    s.add_object(c)
    s.associate_capacity(d.id, c.id)
    assert s.inspect_structure()["capacity_associations"] == 1


def test_directed_and_collective_relations():
    m, a, b = Master("M"), Disciple("A"), Disciple("B")
    s = TLSystem(Mission("E"), Problem("P"), master=m, disciples=[a, b])
    r = s.relate(m.id, [a.id, b.id])
    assert r.target_ids == (a.id, b.id)
    assert len(s.relations) == 1
    assert s.history[-1].operation == "related"
    with pytest.raises(ValueError):
        s.relate(a.id, [m.id, b.id])
    c = Community("C")
    s.add_actor(c)
    assert s.relate(m.id, c.id).target_ids == (c.id,)
    assert s.relate(c.id, a.id).target_ids == (a.id,)
    with pytest.raises(ValueError, match="dyadic"):
        s.relate(c.id, (a.id, b.id))


def test_invalid_endpoints_leave_no_relation():
    s = TLSystem(Mission("E"), Problem("P"))
    with pytest.raises(KeyError):
        s.relate("missing", "other")
    assert not s.relations


def test_invalid_identifiers_leave_structure_unchanged():
    import pytest
    from tl_experimental import TLSystem, Mission, Problem, Master, Disciple, Message

    master = Master("master")
    system = TLSystem(Mission("mission"), Problem("unknown"), master=master, verbose=True)
    before = system.history
    for invalid in ("", " ", 42):
        with pytest.raises(ValueError):
            system.add_actor(Disciple("invalid", id=invalid))
        with pytest.raises(ValueError):
            system.add_object(Message("invalid", id=invalid))
        with pytest.raises(ValueError):
            system.add_resource(invalid, object())
    with pytest.raises(ValueError):
        system.recruit(master, [Disciple("valid"), Disciple("invalid", id="")])
    assert system.actors == (master,)
    assert not system.objects and not system.resources and not system.filiations
    assert system.history == before

