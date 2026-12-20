"""Technical D1 -> D2 -> D3 receipt; synthetic stress case, not a TL benchmark.

The target is quadratic but the first learner observes only the negative range.
The application predeclares candidate families and an independent examination.
No target labels from the test partition are used for revision selection.
"""
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from sklearn.linear_model import LinearRegression
from sklearn.preprocessing import PolynomialFeatures
from sklearn.pipeline import make_pipeline
from sklearn.metrics import mean_squared_error

from tl_experimental import (
    Budget, Disciple, Master, Message, Principle, Mission, Problem, TLSystem,
    OperationRef, PracticalFramework, Practice, PracticeRequest, Tradition, Intervention, guide, realize,
)
from examples.operating_heritage import resources

FAMILIES = {"constant": 0, "affine": 1, "quadratic": 2}


def fit(family, x, y):
    model = make_pipeline(PolynomialFeatures(FAMILIES[family], include_bias=True),
                          LinearRegression(fit_intercept=False))
    model.fit(x, y)
    return model


def hypothesis(family, predictions):
    differences = np.diff(predictions)
    if np.allclose(differences, 0):
        shape = "constant"
    elif (differences >= 0).all():
        shape = "nondecreasing"
    elif (differences <= 0).all():
        shape = "nonincreasing"
    else:
        shape = "nonmonotonic"
    return Principle({"kind": "relation_hypothesis", "family": family, "shape": shape},
                     support="estimated response over proposal inputs")


def pair_message(grid, predictions):
    return Message({"kind": "estimated_pairs", "x": np.asarray(grid).tolist(),
                    "y": np.asarray(predictions).tolist()}, source="activity predictions")


def activity(data, config):
    """Three modes of the same application adapter, never automatic TL semantics."""
    selected = config.get("tl_associated_contents", ())
    by_kind = {}
    for obj in selected:
        payload = obj.knowledge if isinstance(obj, Principle) else (
            obj.content if isinstance(obj, Message) else None)
        if not isinstance(payload, dict) or payload.get("kind") not in (
                "relation_hypothesis", "estimated_pairs", "coverage"):
            continue
        kind = payload["kind"]
        if kind in by_kind:
            raise ValueError("Ambiguous content kind")
        by_kind[kind] = obj
    mode = config["mode"]
    used = []
    if mode == "initial":
        x, y = data["x_train"], data["y_train"]
        family = config["family"]
        original_count = len(y)
        synthetic_count = 0
    else:
        prior, pairs = by_kind["relation_hypothesis"], by_kind["estimated_pairs"]
        if not isinstance(prior, Principle) or not isinstance(pairs, Message):
            raise TypeError("Incompatible received content")
        x = np.asarray(pairs.content["x"])
        y = np.asarray(pairs.content["y"])
        family = prior.knowledge["family"]
        used.extend((prior.id, pairs.id))
        original_count = 0
        synthetic_count = len(y)
        if mode == "revise":
            # Mobilize the earlier hypothesis to evaluate the inherited model.
            previous = fit(family, x, y).predict(data["x_eval"])
            new_x, new_y = data["x_new"], data["y_new"]
            original_count = len(new_y)
            x = np.concatenate((x, new_x))
            y = np.concatenate((y, new_y))
            family = config["family"]
        elif mode == "inherit":
            if "coverage" in by_kind:
                coverage = by_kind["coverage"]
                lo, hi = coverage.content["bounds"]
                evaluation = np.asarray(data["x_eval"])
                if (evaluation < lo).any() or (evaluation > hi).any():
                    raise ValueError("Evaluation outside declared coverage")
                used.append(coverage.id)
        else:
            raise ValueError("Unknown activity mode")
    model = fit(family, x, y)
    output = {"predictions": model.predict(data["x_eval"]).tolist(),
              "original_training_count": original_count,
              "synthetic_training_count": synthetic_count,
              "tl_used_objects": used}
    if mode == "initial":
        grid = data["proposals"]
        estimated = model.predict(grid)
        output["tl_discoveries"] = [hypothesis(family, estimated), pair_message(grid, estimated)]
    elif mode == "revise":
        grid = data["proposals"]
        estimated = model.predict(grid)
        output["previous_predictions"] = previous.tolist()
        output["tl_transformations"] = [
            (prior.id, hypothesis(family, estimated)),
            (pairs.id, pair_message(grid, estimated)),
        ]
        output["tl_discoveries"] = [
            Message({"kind": "coverage", "bounds": [float(np.min(x)), float(np.max(x))]},
                    source="combined inherited and new training input coverage")
        ]
    return output


def run(root, *, seed=42, new_label_shift=0.0):
    rng = np.random.default_rng(seed)
    def observe(x):
        return 2 * x[:, 0] ** 2 + x[:, 0] + rng.normal(0, 0.5, len(x))
    x1 = np.linspace(-3, -1, 40).reshape(-1, 1)
    y1 = observe(x1)
    x2 = np.linspace(0, 3, 12).reshape(-1, 1)
    # Optional deliberate corruption of only the new training labels.
    y2 = observe(x2) + new_label_shift
    x_val = rng.uniform(-3, 3, (30, 1))
    y_val = observe(x_val)
    x_test = rng.uniform(-3, 3, (60, 1))
    y_test = observe(x_test)

    m, d1, d2, d3 = Master("M"), Disciple("D1"), Disciple("D2"), Disciple("D3")
    system = TLSystem(Mission("Estimate response"), Problem("Unknown relation"), master=m)
    system.recruit(m, (d1,))
    p = Practice(operations=OperationRef("examples.inherited_revision", "activity"))
    system.add_object(p)
    budget = Budget()

    def execute(actor, values, mode, *, refs=(), family=None, sender=None):
        config = {"mode": mode}
        if family is not None:
            config["family"] = family
        request = PracticeRequest(p, actor.id, PracticalFramework(tuple(values)),
                                  configuration=config, object_ids=tuple(refs) if sender is None else ())
        if sender is not None:
            available = {obj.id: obj for obj in system.objects_for(actor.id)}
            request = guide(system, sender, request,
                            Intervention(contents=tuple(available[ref] for ref in refs)))
        return realize(system, request, resources(**values), budget)

    def completed(result):
        if result.status != "completed":
            raise RuntimeError(result.error)
        return result

    first = completed(execute(d1, {"x_train": x1, "y_train": y1, "x_eval": x_val,
                                  "proposals": np.linspace(-3, -1, 10).reshape(-1, 1)},
                              "initial", family="affine"))
    h = Tradition(Path(root) / "heritage")
    old_refs = h.preserve_productions(system, first)
    # Check finite, coherent predictions within the original proposal range.
    # This local technical examination deliberately makes no global claim.
    initial_objects = [h.object(ref) for ref in old_refs]
    initial_hypothesis = next(obj for obj in initial_objects if isinstance(obj, Principle))
    initial_pairs = next(obj.content for obj in initial_objects if isinstance(obj, Message))
    grid = np.asarray(initial_pairs["x"])[:, 0]
    values = np.asarray(initial_pairs["y"])
    coherent = bool(len(grid) == len(values) and np.isfinite(grid).all()
                    and np.isfinite(values).all() and (np.diff(grid) > 0).all()
                    and initial_hypothesis.knowledge["family"] == "affine"
                    and initial_hypothesis.knowledge["shape"] in
                    ("nonincreasing", "nondecreasing", "constant"))
    for ref in old_refs:
        h.examine(system, ref, m, lambda _: {"accepted": coherent, "scope": "limited original support"})
        h.integrate(system, ref)
    relay1 = system.promote_experimentally(d1, m, first, aspirants=(d2,),
                 policy=lambda _: {"accepted": coherent, "origin_agrees": True})
    system.recruit(relay1, (d2,))
    h.save()
    h = Tradition.load(h.root)
    for ref in old_refs:
        h.mobilize_object(system, ref, d2, mode="internal")

    inherited = completed(execute(d2, {"x_eval": x_val}, "inherit", refs=old_refs, sender=relay1))
    inherited_test = completed(execute(d2, {"x_eval": x_test}, "inherit", refs=old_refs))
    baseline = float(mean_squared_error(y_val, inherited.output["predictions"]))
    candidates, refs_by_family, validation = {}, {}, {}
    # Families are declared before seeing outcomes; all candidates are retained.
    for family in ("constant", "affine", "quadratic"):
        candidate = completed(execute(d2, {"x_new": x2, "y_new": y2, "x_eval": x_val,
                                           "proposals": np.linspace(-3, 3, 16).reshape(-1, 1)},
                                     "revise", refs=old_refs, family=family))
        candidates[family] = candidate
        refs_by_family[family] = h.preserve_productions(system, candidate)
        validation[family] = float(mean_squared_error(y_val, candidate.output["predictions"]))
    # The declared selection uses only independent validation labels, no test labels.
    # A revision is accepted only if it beats the inherited reference.
    best = min(validation, key=validation.get)
    winner = best if validation[best] < baseline else None
    for family, refs in refs_by_family.items():
        system.record_observation(candidates[family], {
            "validation_mse": validation[family], "inherited_validation_mse": baseline,
            "accepted": family == winner})
        for ref in refs:
            h.examine(system, ref, relay1, lambda _, family=family: {
                "accepted": family == winner, "validation_mse": validation[family],
                "inherited_validation_mse": baseline, "family": family})
            if family == winner:
                h.integrate(system, ref)
    h.save()
    if winner is None:
        return {"system": system, "heritage": h, "winner": None, "validation": validation,
                "baseline": baseline, "candidates": candidates, "refs_by_family": refs_by_family,
                "old_refs": old_refs, "rejected": [], "third": None, "budget": budget.snapshot()}
    new_refs = refs_by_family[winner]
    relay2 = system.promote_experimentally(d2, relay1, candidates[winner], aspirants=(d3,),
                 policy=lambda _: {"accepted": validation[winner] < baseline
                                              and set(new_refs) <= set(h.integrated),
                                   "origin_agrees": True})
    system.recruit(relay2, (d3,))
    # D3 receives selected integrated snapshots, no training resource from D1/D2.
    h = Tradition.load(h.root)
    for ref in new_refs:
        h.mobilize_object(system, ref, d3, mode="internal")
    third = completed(execute(d3, {"x_eval": x_test}, "inherit", refs=new_refs, sender=relay2))
    third_val = completed(execute(d3, {"x_eval": x_val}, "inherit", refs=new_refs))
    outside = execute(d3, {"x_eval": [[4.0]]}, "inherit", refs=new_refs)
    rejected = []
    for family, refs in refs_by_family.items():
        if family != winner:
            for ref in refs:
                try:
                    h.mobilize_object(system, ref, d3, mode="internal")
                except ValueError as exc:
                    rejected.append((ref, str(exc)))
    h.save()
    return {"system": system, "heritage": h, "winner": winner, "validation": validation,
            "baseline": baseline, "candidates": candidates, "refs_by_family": refs_by_family,
            "old_refs": old_refs, "new_refs": new_refs, "first": first, "third": third,
            "outside": outside, "rejected": rejected, "d2": d2, "d3": d3,
            "test_mse_inherited": float(mean_squared_error(y_test, inherited_test.output["predictions"])),
            "test_mse_d3": float(mean_squared_error(y_test, third.output["predictions"])),
            "d3_validation_mse": float(mean_squared_error(y_val, third_val.output["predictions"])),
            "budget": budget.snapshot()}


if __name__ == "__main__":
    with TemporaryDirectory(prefix="tl-revision-") as root:
        report = run(root)
        print("Inherited validation MSE:", report["baseline"])
        print("Candidate validation MSE:", report["validation"])
        print("Selected:", report["winner"])
        if report["winner"] is not None:
            print("Independent test MSE:", report["test_mse_inherited"], report["test_mse_d3"])
            print("D3 training counts:", report["third"].output["original_training_count"],
                  report["third"].output["synthetic_training_count"])
            print("D3 outside coverage:", report["outside"].error)
            print("Rejected imports:", len(report["rejected"]))
            print("Dependencies:", report["heritage"].verify())
