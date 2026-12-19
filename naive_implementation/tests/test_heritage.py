import pytest
from tl_experimental import *


def test_heritage_survives_author_and_workspace(tmp_path):
    m,d = Master("M"),Disciple("D")
    s = TLSystem(Mission("E"),Problem("P"),master=m,disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    s.add_object(p)
    h = Tradition(tmp_path/"heritage")
    with Workspace(tmp_path/"work") as w:
        source = w.temp/"production.txt"
        source.write_text("discovered relation")
        a = h.preserve(s,[d.id],"activity-1",source,format="text")
        ref = h.preserve_object(s,p,authors=[d.id],activity="activity-1")
        assert not h.integrated
        with pytest.raises(ValueError):
            h.integrate(s,a.id)
        for key in (a.id,ref):
            h.examine(s,key,m,lambda item: {"accepted":True,"reason":"fixture"})
            h.integrate(s,key)
        h.save()
    s.remove_actor(d.id)
    restored = Tradition.load(h.root)
    assert restored.resolve(a.id).read_text()=="discovered relation"
    assert restored.corpus[0].authors==(d.id,)
    assert restored.object(ref)==p
    assert set(restored.integrated)=={a.id,ref}
    assert d not in s.actors


def test_native_model_support(tmp_path):
    import joblib
    from sklearn.linear_model import LinearRegression
    m,d = Master("M"),Disciple("D")
    s = TLSystem(Mission("E"),Problem("P"),master=m,disciples=[d])
    model = LinearRegression().fit([[0],[1],[2]],[1,3,5])
    path = tmp_path/"model.joblib"
    joblib.dump(model,path)
    h = Tradition(tmp_path/"heritage")
    a = h.preserve(s,[d.id],"fit-1",path,format="joblib")
    path.unlink()
    s.remove_actor(d.id)
    h.save()
    restored = Tradition.load(h.root)
    assert joblib.load(restored.resolve(a.id)).predict([[3]])[0] == pytest.approx(7)
    assert not restored.integrated
