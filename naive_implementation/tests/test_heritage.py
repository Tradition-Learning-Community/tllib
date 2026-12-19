import pytest
from tl_experimental import *
from examples.regression_heritage import run


def test_heritage_survives_author_and_workspace(tmp_path):
    m,d = Master("M"),Disciple("D")
    s = TLSystem(Mission("E"),Problem("P"),master=m,disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","mean"))
    s.add_object(p)
    resources = Resources()
    resources.add("observations", [1, 2, 3])
    result = realize(s, PracticeInstance(p,d.id,PracticalFramework(("observations",))),
                     resources,Budget())
    h = Tradition(tmp_path/"heritage")
    with Workspace(tmp_path/"work") as w:
        source = w.temp/"production.txt"
        source.write_text(str(result.output))
        a = h.preserve(s,result,source,format="text",dependencies=("observations",))
        ref = h.preserve_object(s,p,authors=[d.id],activity=result.instance_id)
        assert not h.integrated
        h.examine(s,a.id,m,lambda item: {"accepted":False,"reason":"fixture"})
        with pytest.raises(ValueError):
            h.integrate(s,a.id)
        with pytest.raises(ValueError):
            h.resolve(a.id,integrated_only=True)
        for key in (a.id,ref):
            h.examine(s,key,m,lambda item: {"accepted":True,"reason":"fixture"})
            h.integrate(s,key)
        h.save()
    s.remove_actor(d.id)
    restored = Tradition.load(h.root)
    assert restored.resolve(a.id,integrated_only=True).read_text()=="2.0"
    assert restored.corpus[0].authors==(d.id,)
    assert restored.corpus[0].activity==result.instance_id
    assert restored.corpus[0].practice_id==p.id
    assert restored.object(ref)==p
    assert set(restored.integrated)=={a.id,ref}
    assert d not in s.actors
    restored.resolve(a.id).write_text("altered")
    with pytest.raises(ValueError,match="integrity"):
        restored.resolve(a.id,integrated_only=True)


def test_regression_artifact_reused(tmp_path):
    system, tradition, artifact, result = run(tmp_path)
    assert result.status == "completed"
    assert result.output["predictions"] == pytest.approx([13, 15])
    assert len(tradition.corpus) == 1  # no automatic model/checkpoint artifact
    assert tradition.integrated == (artifact.id,)
    assert artifact.authors[0] not in {actor.id for actor in system.actors}
    assert system.relations[0].target_ids == (result.disciple_id,)
    assert artifact.dependencies == ("x_train", "y_train", "x_eval")


def test_failed_or_unrecorded_activity_cannot_submit(tmp_path):
    d = Disciple("D")
    s = TLSystem(Mission("E"),Problem("P"),disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.demo_operations","fail"))
    s.add_object(p)
    result = realize(s,PracticeInstance(p,d.id,PracticalFramework()),Resources(),Budget())
    h = Tradition(tmp_path/"heritage")
    path = tmp_path/"production.txt"
    path.write_text("not an acquisition")
    with pytest.raises(ValueError,match="Completed realization"):
        h.preserve(s,result,path,format="text")
    from dataclasses import replace
    with pytest.raises(ValueError,match="not recorded"):
        h.preserve(s,replace(result,status="completed"),path,format="text")
    assert not h.corpus
