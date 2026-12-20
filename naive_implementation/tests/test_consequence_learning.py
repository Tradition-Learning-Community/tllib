import pytest
from tl_experimental import Consequence, form_preferences, fit_consequence_model


def test_consequence_induction():
    pytest.importorskip("sklearn")
    from sklearn.linear_model import LinearRegression
    records = [Consequence(str(i),"c",(i,),(2*i,),str(i)) for i in range(1,4)]
    def compare(a,b):
        return (a>b)-(a<b)
    v = form_preferences(records,features=("x",),context="c",compare=compare,regularization=1)
    assert v.orientation.preference((3,),(1,)) == 1
    assert form_preferences(records,features=("x",),context="c",compare=lambda a,b:None,regularization=1) is None
    model = fit_consequence_model(records,context="c",estimator=LinearRegression())
    assert model.predict([[4]])[0,0] == pytest.approx(8)
