import pytest
from tl_experimental import Mission, Problem, TLSystem, Master, Disciple, Practice


def test_progressive_foundation():
    system = TLSystem(Mission('Discover a relation'), Problem('Unknown relation'))
    assert not system.objects
    master = Master('M0')
    disciple = Disciple('D0')
    system.add_actor(master)
    system.add_actor(disciple)
    assert master.id != disciple.id
    assert len(system.actors) == 2
    practice = Practice('Explore observations')
    system.add_object(practice)
    assert system.objects == (practice,)
    with pytest.raises(ValueError):
        system.add_actor(disciple)
    with pytest.raises(TypeError):
        system.add_actor(object())
