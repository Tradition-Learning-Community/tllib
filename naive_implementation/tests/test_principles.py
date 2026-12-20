import pytest
from tl_experimental import Principle, mobilize_principle, discover_principles


def test_explicit_mobilization():
    p = Principle(lambda x: x >= 0)
    assert mobilize_principle(p, lambda rule, x: rule(x), 2)
    assert not mobilize_principle(p, lambda rule, x: rule(x), -2)
    assert mobilize_principle(p, lambda rule: None) is None


def test_discovery_candidates():
    p = Principle("x >= 0", support=(1, 2))
    assert discover_principles(lambda: [p]) == (p,)
    with pytest.raises(TypeError):
        discover_principles(lambda: ["x >= 0"])
    with pytest.raises(ValueError):
        discover_principles(lambda: [p, p])
