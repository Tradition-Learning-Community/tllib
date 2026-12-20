import pickle
import pytest
from tl_experimental import Mission, Problem, TLSystem


def positive(x):
    return x > 0


def unknown(x):
    return None


def square(x):
    return x*x


def invariant(f, x):
    return f(x) == f(-x)


def test_composition_and_legacy():
    old = Mission("enterprise", "population")
    assert old.enterprise == "enterprise"
    assert old.membership(1) is None
    m = (Mission().define_domain(range(10))
         .define_enterprise("differentiate")
         .add_membership(positive).add_property(square)
         .add_constraint(invariant))
    assert m.membership(2) is True
    assert m.membership(-2) is False
    assert m.characterize(2) == (4,)
    assert m.examine(square, 2) == (True,)
    assert m.add_membership(unknown).membership(2) is None
    assert m.membership(2) is True
    with pytest.raises(ValueError):
        m.characterize(-2)
    with pytest.raises(TypeError):
        m.add_property("not callable")
    restored = pickle.loads(pickle.dumps(m))
    assert restored.characterize(2) == (4,)
    assert TLSystem(m, Problem("unknown")).mission is m
