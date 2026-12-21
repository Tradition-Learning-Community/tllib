"""Regression checks for the reusable Python engine (no campaign data)."""
import pickle
import tempfile
import unittest
from dataclasses import replace
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from unittest.mock import patch

from tl_experimental import (
    Budget, Capacity, Community, Disciple, LivedExperience, Master, Message,
    Principle, Value, Virtue, Competence, Property, OrientationActivity,
    RepeatedManifestations, develop_abilities, learn_experience, choose_from_experience,
    observe_disposition, examine_trajectory, guide, Intervention,
    Mission, OperationRef, Practice, PracticeRequest, PracticalFramework,
    Problem, Resources, TLSystem, Tradition, Work, Session, ComponentFactory,
    apply_experiences, examine_as_master, retain_experience,
    retain_master_experience, revise_request, run_works, realize,
)
from tl_experimental.resources import BudgetExhausted

MODULE = "test_generic_hardening"

def native_fit(data, config):
    import numpy as np
    x = np.arange(5, dtype=float).reshape(-1, 1)
    y = 2 * x[:, 0] + 1
    model = config["model"]
    if config.get("flatten"):
        x = x.ravel()
    model.fit(x, y)
    return {"prediction": float(model.predict([[5]])[0]), "model": model,
            "tl_discoveries": (Message({"observed": "linear tendency"}),)}

def adaptive_fit(data, config):
    import numpy as np
    contents = config["tl_contents"]
    message = next(o for o in contents if isinstance(o, Message))
    principle = next(o for o in contents if isinstance(o, Principle))
    x, y = np.asarray(message.content, dtype=float).T
    model = config["model"]
    model.set_params(positive=principle.knowledge, solver="lbfgs")
    model.fit(x.reshape(-1, 1), y)
    prediction = float(model.predict([[5]])[0])
    return {"alpha": model.alpha, "prediction": prediction, "quality": -abs(prediction - 11),
            "tl_used_objects": (message.id, principle.id)}


def factory():
    raise AssertionError("native factory executed")

def condition(data, config):
    return False


class GenericHardening(unittest.TestCase):
    def setUp(self):
        self.master, self.d, self.other = Master("M"), Disciple("D"), Disciple("D2")
        self.system = TLSystem(Mission("Open regression"), Problem("Unknown relation"),
                               master=self.master)
        self.system.recruit(self.master, (self.d, self.other))
        self.community = Community("C")
        self.system.add_actor(self.community)
        self.system.set_community_participants(self.community, (self.master, self.d, self.other))
        self.resources = Resources()

    def practice(self, **kwargs):
        p = Practice(operations=OperationRef(MODULE, "native_fit"), **kwargs)
        self.system.add_object(p)
        return p

    def test_recovery_from_native_error_and_change_of_estimator(self):
        p = self.practice(model=ComponentFactory(OperationRef("sklearn.linear_model", "LinearRegression")))
        req = PracticeRequest(p, self.d.id, PracticalFramework(), {"flatten": True})
        def recover(system, request, result):
            e = retain_experience(system, [result], include_failed=True,
                interpret=lambda rs, previous: ({"flatten": False}, ()) if
                    "2D array" in rs[0].error else None)
            self.assertIsNotNone(e)
            target, used = apply_experiences(system, self.d.id, request,
                select=lambda experience, target: "flatten" in experience.acquisitions,
                adapt=lambda target, acquisitions, supports: revise_request(system, target,
                    changes={"model": ComponentFactory(OperationRef("sklearn.linear_model", "Ridge"),
                                                        kwargs={"alpha": 0.001})},
                    configuration=acquisitions))
            self.assertEqual(used, (e.id,))
            return target
        budget = Budget(max_runs=2)
        report = run_works(self.system, (Work(req, 2, failure_decision=recover,
                                       evaluate=lambda r: r.output["prediction"]),),
                           self.resources, budget, max_workers=1)[0]
        self.assertIsNone(report.error, report.error)
        failed, passed = report.results
        self.assertEqual([r.status for r in report.results], ["failed", "completed"])
        self.assertAlmostEqual(passed.output["prediction"], 11, places=2)
        self.assertEqual(len(report.examinations), 2)
        self.assertIsNone(report.examinations[0])
        self.assertEqual((budget.runs, budget.failed, budget.completed), (2, 1, 1))
        self.assertTrue(self.system.has_finished(failed))
        self.assertFalse(self.system.has_completed(failed))
        self.assertFalse(self.system.has_finished(replace(failed, status="completed")))
        self.assertNotEqual(passed.practice_id, failed.practice_id)
        self.assertEqual(len(self.system.objects_for(self.other.id, LivedExperience)), 0)
        with self.assertRaises(ValueError):
            retain_experience(self.system, [failed], interpret=lambda r, p: ("x", ()))
        experience, = self.system.objects_for(self.d.id, LivedExperience)
        self.assertEqual(experience.context["outcomes"], ("failed",))
        # The Master must actually examine this activity before claiming an acquisition.
        with self.assertRaises(ValueError):
            retain_master_experience(self.system, self.master, [failed],
                                     interpret=lambda r, p: ("x", ()))
        examine_as_master(self.system, self.master, failed,
                          examine=lambda r: {"shape_error": "2D array" in r.error})
        master_experience = retain_master_experience(self.system, self.master, [failed],
            interpret=lambda r, p: ({"guide_shape": "2D"}, ()))
        self.assertEqual(master_experience.context["attribution"], "master_examination")
        self.assertEqual(self.system.objects_for(self.master.id, LivedExperience), (master_experience,))
        self.assertNotIn(master_experience, self.system.objects_for(self.d.id, LivedExperience))
        self.assertEqual(self.system.observations_for(actor_id=self.master.id)[0]["disciple_id"], self.d.id)

        # Retire the first Disciple before preservation and collective examination.
        self.system.set_cohort("first cohort", (self.d.id, self.other.id))
        self.system.remove_actor(self.d.id)
        self.assertTrue(self.system.historical_associations(self.d.id))
        self.assertFalse(any(a.actor_id == self.d.id for a in self.system.associations))
        with self.assertRaises(KeyError):
            self.system.objects_for(self.d.id)
        with tempfile.TemporaryDirectory() as root:
            h = Tradition(Path(root) / "tradition")
            identifiers = h.preserve_productions(self.system, passed)
            self.assertEqual(len(identifiers), 1)
            ref, = identifiers
            review = h.examine_collectively(self.system, ref, self.community,
                [(self.master, lambda entry: {"accepted": True}),
                 (self.other, lambda entry: {"accepted": True})],
                lambda reviews: {"accepted": all(r["decision"]["accepted"] for r in reviews)})
            h.integrate(self.system, ref, examination_id=review["id"])
            h.save()
            self.assertIn(ref, h.integrated)
            # Checkpoint independent of the original model and active relations.
            session = Session(Path(root) / "session", self.system)
            session.save()
            restored = Session.load(session.root, trusted=True).system
            restored.restore_actor(self.d.id)
            self.assertEqual(restored.objects_for(self.d.id, LivedExperience)[0].id, experience.id)
            self.assertFalse(any(self.d.id in r.target_ids for r in restored.relations))
            self.assertEqual(restored.cohorts["first cohort"], (self.other.id,))

    def test_formation_of_acquisitions_from_actual_activities(self):
        from sklearn.linear_model import LinearRegression
        # Case-specific examination/decision protocols. No TL-wide threshold.
        message = Message(tuple((i, 2*i+1) for i in range(5)))
        principle = Principle(True)
        p = Practice(operations=OperationRef(MODULE, "adaptive_fit"),
                     model=ComponentFactory(OperationRef("sklearn.linear_model", "Ridge"),
                                            kwargs={"alpha": 0.01}))
        self.system.add_object(p)
        req = guide(self.system, self.master, PracticeRequest(p, self.d.id, PracticalFramework()),
                    Intervention(contents=(message, principle)))
        virtue = self.system.register_acquisition(self.d.id, Virtue("candidate consistency"))
        capacity = Capacity(Property(lambda quality, scope: quality > -0.1), "fixture")
        orientation = OrientationActivity(("alpha",), "fixture",
            lambda r, e: ((r.output["alpha"],), (e,)),
            lambda a, b: (a > b) - (a < b), 1, 10)
        records, observations = [], []
        for alpha in (0.01, 1.0, 0.02):
            req = revise_request(self.system, req, changes={"model": ComponentFactory(
                OperationRef("sklearn.linear_model", "Ridge"), kwargs={"alpha": alpha})})
            run = realize(self.system, req, self.resources, Budget())
            self.assertEqual(run.status, "completed", run.error)
            quality = run.output["quality"]
            records.append(run)
            orientation.observe(self.system, run, quality)
            develop_abilities(self.system, run, quality,
                discover=lambda system, result, exam: (capacity,), context="fixture",
                extract=lambda result, exam: exam, mastery=lambda c: "fit a positive trend",
                decide=RepeatedManifestations(2))
            observations.append(observe_disposition(self.system, run, virtue,
                context="fixture", examiner=lambda result, scope: result.output["prediction"] > 1))
        values = self.system.objects_for(self.d.id, Value)
        self.assertTrue(values)
        self.assertEqual(values[-1].orientation.preference((0.01,), (1.0,)), 1)
        self.assertEqual(len(self.system.objects_for(self.d.id, Competence)), 1)
        self.assertTrue(examine_trajectory(virtue, observations,
            lambda disposition, records: all(o.manifestation for o in records)))
        experience = learn_experience(self.system, records, context="fixture",
            features=("alpha",), outcomes=("quality",),
            describe=lambda r: ((r.output["alpha"],), (r.output["quality"],)),
            estimator=LinearRegression())
        self.assertEqual(choose_from_experience(self.system, self.d.id, experience, (0.01, 1.0),
            context="fixture", encode=lambda a: (a,), choose=lambda y: y[:, 0].argmax()), 0.01)
        self.assertEqual({type(o).__name__ for o in self.system.objects_for(self.d.id)},
                         {"Message", "Principle", "Value", "Virtue", "Capacity",
                          "Competence", "Practice", "LivedExperience"})
        self.assertEqual(self.system.objects_for(self.other.id), ())
        self.assertIs(self.system.objects_for(self.d.id, Principle)[0], principle)
        self.assertEqual(len([e for e in self.system.history if e.operation == "object_use_reported"]), 6)

    def test_native_preparation_obeys_budget_and_accounts_errors(self):
        p = self.practice(model=ComponentFactory(OperationRef(MODULE, "factory")))
        req = PracticeRequest(p, self.d.id, PracticalFramework())
        with patch(__name__ + ".factory", side_effect=AssertionError("called")) as build:
            with self.assertRaises(BudgetExhausted):
                realize(self.system, req, self.resources, Budget(max_runs=0))
            build.assert_not_called()
        budget = Budget(max_runs=1)
        outcome = realize(self.system, req, self.resources, budget)
        self.assertEqual(outcome.status, "failed")
        self.assertIn("native factory", outcome.error)
        self.assertEqual(budget.failed, 1)
        self.assertTrue(self.system.has_finished(outcome))
        # A condition is an executed operation, even without object bindings.
        p2 = self.practice(conditions=(OperationRef(MODULE, "condition"),))
        b = Budget()
        denied = realize(self.system, PracticeRequest(p2, self.d.id, PracticalFramework()),
                         self.resources, b)
        self.assertEqual(denied.status, "failed")
        self.assertIn("condition not satisfied", denied.error)
        self.assertEqual((b.runs, b.failed), (1, 1))

    def test_atomic_duplicate_acquisition(self):
        obj = Capacity("candidate")
        def register(_):
            try:
                self.system.register_acquisition(self.d.id, obj)
                return True
            except ValueError:
                return False
        with ThreadPoolExecutor(max_workers=10) as pool:
            outcomes = list(pool.map(register, range(20)))
        self.assertEqual(sum(outcomes), 1)
        self.assertEqual(self.system.objects_for(self.d.id, Capacity), (obj,))
        self.assertEqual(len(self.system.historical_associations(self.d.id)), 1)


if __name__ == "__main__":
    unittest.main()
