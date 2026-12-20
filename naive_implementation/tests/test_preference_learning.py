import pytest
from tl_experimental import (PreferenceEvidence, learn_preference, revise_preference,
    examine_preference, undominated, Value, OrderedOrientation)


def test_preference_revision():
    pytest.importorskip("sklearn")
    def evidence(i,a,b):
        return PreferenceEvidence(str(i),"context",(a,),(b,),"activity-"+str(i))
    initial = learn_preference([evidence(1,2,1)],features=("quantity",),
                               context="context",regularization=1)
    assert initial.orientation.preference((2,),(1,)) == 1
    revised = revise_preference(initial,[evidence(i,1,2) for i in range(2,6)],
                                regularization=1)
    assert revised.orientation.preference((2,),(1,)) == -1
    assert initial.orientation.preference((2,),(1,)) == 1
    assert examine_preference(revised,[evidence(6,3,4)]) == (("6",1),)
    with pytest.raises(ValueError):
        examine_preference(revised,[evidence(1,2,1)])


def test_conflict():
    def compare(a,b):
        return (a>b)-(a<b)
    a = Value(OrderedOrientation(lambda x:x[0],compare))
    b = Value(OrderedOrientation(lambda x:x[1],compare))
    assert undominated([(2,1),(1,2),(0,0)],[a,b]) == ((2,1),(1,2))
