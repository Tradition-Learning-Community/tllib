from types import SimpleNamespace
import pytest
pytest.importorskip("sklearn")
from sklearn.linear_model import LinearRegression
from tl_experimental import learn_experience, choose_from_experience, LivedExperience


class System:
    def __init__(self):
        self.items=[]
    def has_completed(self,r):
        return r.status=="completed"
    def objects_for(self,a,k):
        return tuple(o for actor,o in self.items if actor==a and isinstance(o,k))
    def register_acquisition(self,a,o,**kwargs):
        self.items.append((a,o))
    def transform_acquisition(self,a,p,o,**kwargs):
        self.items.append((a,o))


def test_learning_and_reuse():
    s=System()
    rs=[SimpleNamespace(instance_id=str(i),disciple_id="d",status="completed",
                        x=i,y=-2*i) for i in range(3)]
    e=learn_experience(s,rs,context="scope",features=("complexity",),
        outcomes=("utility",),describe=lambda r:((r.x,),(r.y,)),
        estimator=LinearRegression())
    assert isinstance(e,LivedExperience)
    assert e.acquisitions.predict([[2]])[0,0]==pytest.approx(-4)
    options=[{"complexity":2,"model":"A"},{"complexity":1,"model":"B"}]
    assert choose_from_experience(s,"d",e,options,context="scope",
        encode=lambda o:(o["complexity"],),choose=lambda y:y[:,0].argmax()) is options[1]
    with pytest.raises(ValueError):
        choose_from_experience(s,"other",e,options,context="scope",
            encode=lambda o:(o["complexity"],),choose=lambda y:0)
