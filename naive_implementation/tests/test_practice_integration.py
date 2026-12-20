"""Executable engineering scenarios, not scientific qualification tests."""
import tempfile
import unittest
from dataclasses import replace
from pathlib import Path

from tl_experimental import *

MODULE = "test_practice_integration"


def ref(name):
    return OperationRef(MODULE, name)


def bind(obj, data, config):
    # Explicit, application-specific interpretation. No universal mapping.
    if isinstance(obj, Message):
        return {"samples": obj.content}
    if isinstance(obj, Principle):
        return {"positive": obj.knowledge}
    if isinstance(obj, Value):
        return {"target": obj.orientation}
    if isinstance(obj, Virtue):
        return {"repetitions": obj.disposition}
    if isinstance(obj, Capacity):
        return {"degree": obj.possibility}
    if isinstance(obj, Competence):
        return {"center": obj.mastery}
    if isinstance(obj, LivedExperience):
        return {"excluded": obj.acquisitions}
    return None


def fit(data, config):
    import numpy as np
    from sklearn.linear_model import LinearRegression
    from sklearn.preprocessing import PolynomialFeatures

    x, y = np.asarray(config["samples"], dtype=float).T
    keep = x != config["excluded"]
    x, y = x[keep], y[keep]
    center = x.mean() if config["center"] else 0
    transform = PolynomialFeatures(config["degree"], include_bias=False)
    features = transform.fit_transform((x-center).reshape(-1, 1))
    errors = []
    for _ in range(config["repetitions"]):
        model = LinearRegression(positive=config["positive"]).fit(features, y)
        errors.append(float(np.mean((model.predict(features)-y)**2)))
    prediction = float(model.predict(transform.transform([[3-center]]))[0])
    return {"prediction": prediction, "meets_target": max(errors) <= config["target"],
            "fit_count": len(errors), "sample_count": len(x),
            "tl_used_objects": [o.id for o in config["tl_associated_contents"]]}


def measured(result):
    return {"prediction": result.output["prediction"]}


def next_step(system, request, result, examination):
    return revise_request(system, request, changes={"criterion": "revised"},
                          configuration={"offset": examination["prediction"]})


def offset(data, config):
    return config.get("offset", 0)


def invalid_binding(obj, data, config):
    return {"tl_associated_contents": ()}


def decline(obj, data, config):
    return None


def condition(data, config):
    return "samples" in config


class TestIntegratedPractices(unittest.TestCase):
    def setUp(self):
        self.d, self.other = Disciple("D"), Disciple("other")
        self.m = Master("M")
        self.s = TLSystem(Mission("Explore"), Problem("Unknown"), master=self.m,
                          disciples=[self.d, self.other])
        self.s.relate(self.m.id, [self.d.id, self.other.id])
        self.r = Resources()
        self.p = Practice(operations=ref("fit"), conditions=(ref("condition"),))
        self.s.add_object(self.p)
        self.contents = (
            Message(((0, 1), (1, 3), (2, 5), (3, 7), (10, -50))),
            Principle(True), Value(0.001), Virtue(2), Capacity(1),
            Competence(True, "illustrative examination"), LivedExperience(10),
        )
        for obj in self.contents:
            self.s.register_acquisition(self.d.id, obj)
        self.request = PracticeRequest(self.p, self.d.id, PracticalFramework(),
            object_ids=tuple(o.id for o in self.contents),
            bindings=tuple(ObjectBinding(o.id, ref("bind")) for o in self.contents))

    def test_native_mobilization_and_observation(self):
        budget = Budget()
        out = run_practice(self.s, self.p, self.d, self.r, budget,
                           object_ids=self.request.object_ids, bindings=self.request.bindings,
                           evaluate=measured)
        self.assertEqual(out.status, "completed", out.error)
        self.assertAlmostEqual(out.output["prediction"], 7)
        self.assertTrue(out.output["meets_target"])
        self.assertEqual(out.output["sample_count"], 4)
        self.assertEqual(out.output["fit_count"], 2)
        self.assertEqual(budget.runs, 1)
        self.assertEqual(len([e for e in self.s.history if
                              e.operation == "object_binding_applied"]), 7)
        self.assertEqual(len([e for e in self.s.history if
                              e.operation == "object_use_reported"]), 7)
        obs = self.s.observations_for(actor_id=self.d.id, activity_id=out.instance_id)
        self.assertEqual(len(obs), 1)
        obs[0]["observation"]["prediction"] = -100
        self.assertAlmostEqual(self.s.observations_for(actor_id=self.d.id)[0]["observation"]["prediction"], 7)

    def test_sequence_uses_previous_examination_and_keeps_lineage(self):
        p2 = Practice(operations=ref("offset"), criterion="initial")
        self.s.add_object(p2)
        req2 = PracticeRequest(p2, self.d.id, PracticalFramework())
        seq = PracticeSequence((self.request, req2), adapt=next_step)
        def evaluate(result):
            return measured(result) if isinstance(result.output, dict) else result.output
        b = Budget()
        report = run_sequence(self.s, seq, self.r, b, evaluate=evaluate)
        self.assertIsNone(report.error)
        self.assertEqual(len(report.results), 2)
        self.assertAlmostEqual(report.results[1].output, 7)
        revised = next(p for p in self.s.objects if p.id == report.results[1].practice_id)
        self.assertEqual(practice_lineage(self.s, revised), (p2.id, revised.id))
        self.assertEqual(p2.criterion, "initial")
        self.assertIn(revised, self.s.objects_for(self.d.id, Practice))
        self.assertNotIn(revised, self.s.objects_for(self.other.id, Practice))
        self.assertEqual(b.runs, 2)
        self.assertEqual(len(self.s.observations_for(actor_id=self.d.id)), 2)
        self.assertEqual(len(seq.without(0).requests), 1)
        self.assertEqual(len(seq.requests), 2)
        # The sequence definition is reusable, but occurrences cannot be replayed.
        again = run_sequence(self.s, seq, self.r, Budget(), evaluate=evaluate)
        self.assertIsNone(again.error)
        self.assertNotEqual(again.results[0].instance_id, report.results[0].instance_id)

    def test_binding_rejected_and_failure_counted(self):
        wrong = replace(self.request, disciple_id=self.other.id)
        b = Budget()
        with self.assertRaises(ValueError):
            realize(self.s, wrong, self.r, b)
        self.assertEqual(b.runs, 0)
        bad = replace(self.request, bindings=(ObjectBinding(self.contents[0].id, ref("invalid_binding")),))
        out = realize(self.s, bad, self.r, b)
        self.assertEqual(out.status, "failed")
        self.assertEqual(b.failed, 1)
        self.assertFalse(self.s.has_completed(out))
        self.assertEqual(len(self.s.observations), 0)

    def test_declined_binding_and_removal(self):
        p2 = Practice(operations=ref("offset"))
        self.s.add_object(p2)
        req = PracticeRequest(p2, self.d.id, PracticalFramework(), object_ids=(self.contents[0].id,),
                              bindings=(ObjectBinding(self.contents[0].id, ref("decline")),))
        out = realize(self.s, req, self.r, Budget())
        self.assertEqual(out.output, 0)
        self.assertFalse(any(e.operation == "object_binding_applied" for e in self.s.history))
        revised = revise_request(self.s, req, object_ids=())
        self.assertEqual(revised.bindings, ())
        self.assertEqual(req.object_ids, (self.contents[0].id,))

    def test_guidance_revision_and_persistence(self):
        changed = guide(self.s, self.m, self.request, Intervention(changes={"criterion": "new"}))
        self.assertEqual(changed.bindings, self.request.bindings)
        self.assertEqual(practice_lineage(self.s, changed.practice), (self.p.id, changed.practice.id))
        out = realize(self.s, changed, self.r, b := Budget())
        self.assertEqual(out.status, "completed", out.error)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "realization.json"
            save_realization(changed, out, b, path)
            loaded = load_realization(path)
            self.assertEqual(loaded["instance"]["bindings"], changed.bindings)

    def test_disciple_decision_reuses_attributed_observations(self):
        p = Practice(operations=ref("offset"))
        self.s.add_object(p)
        first = PracticeRequest(p, self.d.id, PracticalFramework(), configuration={"offset": 2})
        def decide(system, request, result, examination):
            observations = system.observations_for(actor_id=request.disciple_id,
                                                     practice_id=p.id)
            if len(observations) == 1:
                return revise_request(system, request, changes={"optimizer": "changed"},
                                      configuration={"offset": observations[0]["observation"] + 3})
            return None
        report = run_works(self.s, (Work(first, 2, evaluate=lambda r: r.output,
                                         decide=decide),), self.r, Budget(), max_workers=1)[0]
        self.assertIsNone(report.error)
        self.assertEqual([r.output for r in report.results], [2, 5])
        self.assertNotEqual(report.results[0].practice_id, report.results[1].practice_id)

    def test_failed_step_stops_composition(self):
        bad = Practice(operations=OperationRef("tl_experimental.demo_operations", "fail"))
        self.s.add_object(bad)
        seq = PracticeSequence((PracticeRequest(bad, self.d.id, PracticalFramework()), self.request))
        budget = Budget()
        report = run_sequence(self.s, seq, self.r, budget)
        self.assertEqual(len(report.results), 1)
        self.assertEqual(report.results[0].status, "failed")
        self.assertEqual(budget.failed, 1)
        self.assertEqual(len(self.s.observations), 0)

    def test_sequence_budget_resume(self):
        p = Practice(operations=ref("offset"))
        self.s.add_object(p)
        seq = PracticeSequence((PracticeRequest(p, self.d.id, PracticalFramework()),) * 2)
        w = seq.work()
        b = Budget(max_runs=1)
        report = run_works(self.s, (w,), self.r, b, max_workers=1)[0]
        self.assertEqual(report.stop_reason, "budget")
        self.assertEqual(report.remaining_cycles, 1)
        resumed = run_works(self.s, (w,), self.r, Budget(max_runs=1), max_workers=1,
                            resume_reports={self.d.id: report})[0]
        self.assertIsNone(resumed.error)
        self.assertEqual(len(resumed.results), 2)


if __name__ == "__main__":
    unittest.main()
