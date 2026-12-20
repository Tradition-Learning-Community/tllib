import pytest

from tl_experimental import *


def setup():
    m, a, b, c = Master("M"), Disciple("A"), Disciple("B"), Community("C")
    s = TLSystem(Mission("E"), Problem("P"), master=m, disciples=(a, b))
    s.add_actor(c)
    s.set_cohort("both", (a.id, b.id))
    p = Practice(operations=OperationRef("tl_experimental.demo_operations", "mean"))
    s.add_object(p)
    results = []
    for d, values in ((a, [1, 3]), (b, [4, 6])):
        r = Resources()
        r.add("observations", values)
        results.append(realize(s, PracticeRequest(p, d.id, PracticalFramework(("observations",))), r, Budget()))
    return s, m, a, b, c, results


def test_cohort_production_attributed_and_survives_departure(tmp_path):
    s, m, a, b, c, results = setup()
    obj = Message([2.0, 5.0])
    combined = s.collaborate_recorded("both", results, lambda rs: {
        "values": [r.output for r in rs], "tl_discoveries": [obj]})
    assert combined.output["values"] == [2.0, 5.0]
    assert s.objects_for(a.id, Message) == (obj,)
    assert s.objects_for(b.id, Message) == (obj,)
    s.remove_actor(a.id)
    h = Tradition(tmp_path)
    assert h.preserve_collective_productions(s, combined) == (obj.id,)
    h.save()
    rr = Tradition.load(tmp_path).object_contributions[0]
    assert rr["authors"] == [a.id, b.id]
    assert rr["activity"] == combined.id
    assert rr["input_activities"] == [r.instance_id for r in results]
    assert rr["cohort"] == "both"


def test_community_disagreement_and_missing_review(tmp_path):
    s, m, a, b, c, results = setup()
    s.set_community_participants(c, (m, a, b))
    assert s.community_participants[c.id] == (m.id, a.id, b.id)
    obj = Message("candidate")
    s.register_acquisition(a.id, obj)
    h = Tradition(tmp_path)
    ref = h.preserve_object(s, obj, authors=(a.id,), activity="fixture")
    reject = h.examine_collectively(s, ref, c, [
        (m, lambda _: {"accepted": True}), (b, lambda _: {"accepted": False}),
    ], lambda reviews: {"accepted": all(r["decision"]["accepted"] for r in reviews)})
    assert [r["decision"]["accepted"] for r in reject["reviews"]] == [True, False]
    assert not reject["decision"]["accepted"]
    with pytest.raises(ValueError, match="Accepted"):
        h.integrate(s, ref, examination_id=reject["id"])
    def broken(_):
        raise RuntimeError("review unavailable")
    incomplete = h.examine_collectively(s, ref, c, [
        (m, lambda _: {"accepted": True}), (b, broken),
    ], lambda _: pytest.fail("Do not decide on an incomplete review"))
    assert incomplete["decision"] is None
    assert "review unavailable" in incomplete["reviews"][1]["error"]
    with pytest.raises(ValueError, match="Accepted"):
        h.integrate(s, ref, examination_id=incomplete["id"])
    assert not h.integrated


def test_cohort_invalid_batch_and_membership_change():
    s, m, a, b, c, results = setup()
    candidate = Message("candidate")
    with pytest.raises(ValueError, match="identity"):
        s.collaborate_recorded("both", results, lambda _: {"tl_discoveries": [candidate, candidate]})
    assert candidate not in s.objects
    assert s.collaborations[-1]["status"] == "failed"
    def changes(_):
        s.set_cohort("both", (a.id,))
        return {"tl_discoveries": [candidate]}
    with pytest.raises(ValueError, match="membership changed"):
        s.collaborate_recorded("both", results, changes)
    assert candidate not in s.objects
    assert s.collaborations[-1]["status"] == "failed"
    assert not any(e.operation == "collective_object_discovered" for e in s.history)


def test_collective_provenance_must_be_recorded(tmp_path):
    from dataclasses import replace
    s, m, a, b, c, results = setup()
    obj = Message("candidate")
    combined = s.collaborate_recorded("both", results, lambda _: {"tl_discoveries": [obj]})
    h = Tradition(tmp_path)
    for result in (replace(combined, id="invented"), replace(combined, authors=(a.id,))):
        with pytest.raises(ValueError, match="recorded|Recorded"):
            h.preserve_collective_productions(s, result)
    assert not h.object_contributions


def test_review_population_and_decision_explicit(tmp_path):
    s, m, a, b, c, results = setup()
    s.set_community_participants(c, (m, a))
    h = Tradition(tmp_path)
    obj = Message("candidate")
    s.register_acquisition(a.id, obj)
    ref = h.preserve_object(s, obj, authors=(a.id,), activity="fixture")
    agree = lambda _: {"accepted": True}
    for reviewers in ([(m, agree), (b, agree)], [(m, agree), (m, agree)]):
        with pytest.raises(ValueError):
            h.examine_collectively(s, ref, c, reviewers, agree)
    with pytest.raises(ValueError, match="collective"):
        h.examine(s, ref, c, agree)
    assert not h.examinations
    accepted = h.examine_collectively(s, ref, c, [(m, agree), (a, agree)], agree)
    h.examine_collectively(s, ref, c, [(m, agree), (a, agree)], lambda _: {"accepted": False})
    with pytest.raises(ValueError, match="latest"):
        h.integrate(s, ref, examination_id=accepted["id"])
    s.remove_actor(a.id)
    assert s.community_participants[c.id] == (m.id,)
    s.restore_actor(a.id)
    assert s.community_participants[c.id] == (m.id,)


def test_collective_checkpoint_and_reporting(tmp_path):
    from tl_experimental.reporting import snapshot, export_report
    s, m, a, b, c, results = setup()
    s.set_community_participants(c, (m, a, b))
    obj = Message("collective")
    combined = s.collaborate_recorded("both", results, lambda _: {"tl_discoveries": [obj]})
    session = Session(tmp_path / "session", s)
    h = session.tradition
    ref, = h.preserve_collective_productions(s, combined)
    examination = h.examine_collectively(s, ref, c, [
        (m, lambda _: {"accepted": True, "measurement": 1}),
        (b, lambda _: {"accepted": False, "measurement": 2})],
        lambda _: {"accepted": False}, scope="local")
    session.save()
    restored = Session.load(session.root, trusted=True)
    report = snapshot(restored)
    assert restored.system.recorded_collaboration(combined)["object_ids"] == (obj.id,)
    assert len(report["collaborations"]) == 1
    assert report["community_participations"][0]["participants"] == [m.id, a.id, b.id]
    assert report["heritage_examinations"][0]["reviews"] == examination["reviews"]
    assert report["contributions"][0]["authors"] == [a.id, b.id]
    root = export_report(report, tmp_path / "report")
    assert (root / "collaborations.csv").exists()
    assert (root / "heritage_examinations.csv").exists()


def test_joint_numeric_receipt(tmp_path):
    from examples.collective_heritage import run
    report = run(tmp_path)
    s, h = report["system"], report["heritage"]
    assert all(error < 1e-10 for error in report["pooled_error"].values())
    a, b, c = report["authors"]
    assert report["joint"]["left"].authors == (a.id, b.id)
    assert report["joint"]["right"].authors == (b.id, c.id)
    assert h.integrated_in("whole") == ()
    for scope, records in report["reviews"].items():
        for ref, exams in records.items():
            assert not exams["whole"]["decision"]["accepted"]
            assert {r["decision"]["accepted"] for r in exams["whole"]["reviews"]} == {True, False}
            assert exams["local"]["decision"]["accepted"]
            assert ref in h.integrated_in(scope)
    assert all(author not in s.actors for author in report["authors"])
    assert len(s.objects_for(report["community"].id)) == 4
    result = report["future_result"]
    assert result.status == "completed"
    assert result.output["original_training_count"] == 0
    assert result.output["synthetic_training_count"] == 20
    assert set(result.output["tl_used_objects"]) == set(h.integrated)
    import math
    assert math.isfinite(report["test_mse"])


def test_no_checkpoint_during_collective_computation(tmp_path):
    s, m, a, b, c, results = setup()
    session = Session(tmp_path, s)
    def combine(_):
        with pytest.raises(RuntimeError, match="collaborations"):
            session.save()
        return 7
    assert s.collaborate_recorded("both", results, combine).output == 7
    session.save()
    assert Session.load(tmp_path, trusted=True).system.collaborations[-1]["status"] == "completed"


def test_collective_policy_failure_preserves_individual_reviews(tmp_path):
    s, m, a, b, c, results = setup()
    s.set_community_participants(c, (m, a, b))
    obj = Message("candidate")
    s.register_acquisition(a.id, obj)
    h = Tradition(tmp_path)
    ref = h.preserve_object(s, obj, authors=(a.id,), activity="fixture")
    def invalid(_):
        raise ValueError("policy unavailable")
    exam = h.examine_collectively(s, ref, c, [
        (m, lambda _: {"accepted": True}), (b, lambda _: {"accepted": False}),
    ], invalid)
    assert exam["decision"] is None and "policy unavailable" in exam["error"]
    assert [r["decision"]["accepted"] for r in exam["reviews"]] == [True, False]
    with pytest.raises(ValueError, match="Accepted"):
        h.integrate(s, ref, examination_id=exam["id"])
