from tl_experimental import Virtue, DispositionObservation, examine_trajectory
import pytest


def test_trajectory():
    v = Virtue("candidate")
    o = DispositionObservation(v.id,"activity","context",None)
    assert examine_trajectory(v, [], lambda d,t: True) is None
    assert examine_trajectory(v,[o],lambda d,t:t[0].manifestation) is None
    with pytest.raises(ValueError):
        examine_trajectory(Virtue("other"),[o],lambda d,t:True)
