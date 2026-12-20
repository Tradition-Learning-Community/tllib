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


def test_selection_and_constraint_reused(tmp_path):
    import numpy as np

    m, a, b = Master("M"), Disciple("A"), Disciple("B")
    s = TLSystem(Mission("Estimate"), Problem("Unknown relation"), master=m, disciples=[a,b])
    s.relate(m.id, [a.id,b.id])
    p = Practice(operations=OperationRef("tl_experimental.learning","fit_predict"),
                 model=OperationRef("sklearn.linear_model","LinearRegression"))
    s.add_object(p)
    h = Tradition(tmp_path/"heritage")
    x, y = np.array([[0],[1],[2],[3]]), np.array([1,3,5,-50])
    frame = PracticalFramework(("x_train","y_train","x_eval"))
    resources = Resources()
    resources.add("x_train", x[:3])
    resources.add("y_train", y[:3])
    resources.add("x_eval", x)
    first = realize(s,PracticeInstance(p,a.id,frame),resources,Budget())
    assert first.status == "completed"

    # Selection from existing observations, not generated examples.
    indices = np.flatnonzero(np.isclose(y,first.output["predictions"]))
    with Workspace(tmp_path/"work") as w:
        path = w.temp/"selection.npz"
        np.savez(path,x=x[indices],y=y[indices],source_indices=indices)
        selection = h.preserve(s,first,path,format="npz",
                               dependencies=("observations:v1",),
                               purpose="Observations consistent with estimate")
        # Study the selected observations to produce a structured statement.
        # This dependency is the actual source, not merely a related artifact.
        with np.load(h.resolve(selection.id),allow_pickle=False) as selected:
            order = np.argsort(selected["x"][:,0])
            direction = "nondecreasing" if (np.diff(selected["y"][order]) >= 0).all() else "other"
        constraint = h.preserve_value(s,first,{"feature":0,"direction":direction},
                                      dependencies=(selection.id,),
                                      purpose="Direction of response")
        with pytest.raises(ValueError,match="Integrated"):
            h.value(constraint.id)
        def examine_selection(item):
            with np.load(h.resolve(item.id),allow_pickle=False) as data:
                return {"accepted": bool(np.array_equal(data["y"],y[data["source_indices"]]))}
        h.examine(s,selection.id,m,examine_selection)
        def examine_constraint(item):
            statement = h.value(item.id,integrated_only=False)
            with np.load(h.resolve(selection.id),allow_pickle=False) as data:
                order = np.argsort(data["x"][:,0])
                return {"accepted": bool(statement["direction"] == "nondecreasing"
                                         and (np.diff(data["y"][order]) >= 0).all())}
        h.examine(s,constraint.id,m,examine_constraint)
        h.integrate(s,selection.id)
        h.integrate(s,constraint.id)
        h.save()
    s.remove_actor(a.id)
    del resources, x, y, first

    restored = Tradition.load(h.root)
    reuse = Resources()
    with np.load(restored.resolve(selection.id,integrated_only=True),allow_pickle=False) as data:
        reuse.add("x_train",data["x"])
        reuse.add("y_train",data["y"])
        assert data["source_indices"].tolist() == [0,1,2]
    reuse.add("x_eval",[[4]])
    # The Master interprets the statement using an existing compatible estimator.
    statement = restored.value(constraint.id)
    principle = Principle(statement,support=constraint.id)
    instance = guide(s,m,PracticeInstance(p,b.id,frame),
                     Intervention(contents=(principle,),changes={
                         "configuration":{"model_parameters":{
                             "positive":statement["direction"] == "nondecreasing"
                         }}
                     }))
    second = realize(s,instance,reuse,Budget())
    assert second.status == "completed"
    assert second.output["model"].positive is True
    assert second.output["predictions"] == pytest.approx([9])
    assert restored.corpus[1].dependencies == (selection.id,)
    assert restored.corpus[1].purpose == "Direction of response"


def test_integrated_object_reuse_and_provenance(tmp_path):
    m, d = Master("M"), Disciple("D")
    s = TLSystem(Mission("E"), Problem("P"), master=m, disciples=[d])
    p = Principle(2)
    s.register_acquisition(d.id, p)
    h = Tradition(tmp_path / "heritage")
    ref = h.preserve_object(s, p, authors=[d.id], activity="explicit-origin")
    successor = Disciple("Successor")
    target = TLSystem(Mission("New"), Problem("Unknown"), disciples=[successor])
    with pytest.raises(ValueError):
        h.mobilize_object(target, ref, successor, mode="reuse")
    h.examine(s, ref, m, lambda item: {"accepted": True})
    h.integrate(s, ref)
    obj = h.mobilize_object(target, ref, successor, mode="reuse")
    assert target.objects_for(successor.id, Principle) == (obj,)
    assert obj.id == p.id
    assert h.contributions(author=d.id) == (ref,)
    h.save()
    restored = Tradition.load(h.root)
    assert restored.uses[0]["system"] == target.id
    assert restored.examinations[ref][0]["decision"]["accepted"] is True
