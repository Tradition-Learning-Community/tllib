from types import SimpleNamespace
import pytest
from tl_experimental import reference_support, retain_experience, mobilize_experience


class System:
    def __init__(self):
        self.items = []
    def has_completed(self,r):
        return r.status == "completed"
    def objects_for(self,actor,kind):
        return tuple(x for a,x in self.items if a == actor and isinstance(x,kind))
    def register_acquisition(self,actor,obj,**kwargs):
        self.items.append((actor,obj))
    def transform_acquisition(self,actor,previous,obj,**kwargs):
        self.items.append((actor,obj))


def test_retained_support(tmp_path):
    p = tmp_path / "native"
    p.write_bytes(b"learned")
    ref = reference_support(p,format="fixture",revision="1")
    s = System()
    r = SimpleNamespace(disciple_id="d",instance_id="r",status="completed")
    assert retain_experience(s,[r],interpret=lambda r,p:None) is None
    e = retain_experience(s,[r],interpret=lambda r,p:("candidate relation",[ref]))
    assert mobilize_experience(s,"d",e,operation=lambda a,p:p[0].read_bytes()) == b"learned"
    with pytest.raises(ValueError):
        mobilize_experience(s,"other",e,operation=lambda a,p:None)
    p.write_bytes(b"changed")
    with pytest.raises(ValueError):
        mobilize_experience(s,"d",e,operation=lambda a,p:None)
