"""Concurrent branching receipt, not a scientific comparison or TL algorithm.

A piecewise affine synthetic response has opposite local directions.
Two branches learn independently; a descendant can use both local contents.
"""
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from sklearn.linear_model import LinearRegression
from sklearn.metrics import mean_squared_error

from tl_experimental import (
    Budget, Disciple, Master, Message, Principle, Mission, Problem, TLSystem,
    OperationRef, PracticalFramework, Practice, PracticeRequest, Tradition,
    Intervention, guide, realize, Work, run_works, Resources,
)
from examples.operating_heritage import resources


def activity(data, config):
    scope = config.get("scope")
    if scope is not None:
        x, y = np.asarray(data["x_train"]), np.asarray(data["y_train"])
        model = LinearRegression().fit(x, y)
        grid = np.asarray(data["proposals"])
        estimates = model.predict(grid)
        direction = "increasing" if model.coef_[0] >= 0 else "decreasing"
        return {"predictions": model.predict(data["x_eval"]).tolist(),
                "tl_discoveries": [
                    Principle({"scope": scope, "direction": direction}),
                    Message({"scope": scope, "kind": "estimated_pairs",
                             "bounds": [float(grid.min()), float(grid.max())],
                             "x": grid.tolist(), "y": estimates.tolist()},
                            source="local regression predictions"),
                ], "original_training_count": len(y), "synthetic_training_count": 0}

    # Only the application interprets these particular contents.
    groups = {}
    for obj in config.get("tl_associated_contents", ()):
        payload = obj.knowledge if isinstance(obj, Principle) else (
            obj.content if isinstance(obj, Message) else None)
        if not isinstance(payload, dict) or "scope" not in payload:
            continue
        kind = "principle" if isinstance(obj, Principle) else "message"
        group = groups.setdefault(payload["scope"], {})
        if kind in group:
            raise ValueError("Conflicting duplicate content in one scope")
        group[kind] = obj
    if not groups:
        raise ValueError("No scoped content selected")
    x = np.asarray(data["x_eval"])
    predictions = np.empty(len(x))
    coverage = np.zeros(len(x), dtype=int)
    used, fitted = [], 0
    for group in groups.values():
        if set(group) != {"principle", "message"}:
            raise ValueError("Incomplete scoped content")
        principle, message = group["principle"], group["message"]
        pairs = message.content
        if pairs.get("kind") != "estimated_pairs":
            raise ValueError("Expected estimated pairs")
        lo, hi = pairs["bounds"]
        mask = (x[:, 0] >= lo) & (x[:, 0] <= hi)
        if not mask.any():
            continue
        if principle.knowledge["direction"] not in ("increasing", "decreasing"):
            raise ValueError("Unsupported local direction")
        sign = -1 if principle.knowledge["direction"] == "decreasing" else 1
        xx = np.asarray(pairs["x"])
        model = LinearRegression(positive=True).fit(sign * xx, pairs["y"])
        predictions[mask] = model.predict(sign * x[mask])
        coverage[mask] += 1
        used.extend((principle.id, message.id))
        fitted += len(pairs["y"])
    if (coverage == 0).any():
        raise ValueError("Uncovered evaluation input")
    if (coverage > 1).any():
        raise ValueError("Ambiguous overlapping scopes; explicit application policy required")
    return {"predictions": predictions.tolist(), "tl_used_objects": used,
            "original_training_count": 0, "synthetic_training_count": fitted}


def run(root, *, seed=42):
    rng = np.random.default_rng(seed)
    bounds = {"left": (-4., -0.1), "right": (0.1, 4.)}
    # Fixed asymmetric slopes; test labels are never used in examination.
    def observe(x):
        values = x[:, 0]
        return np.where(values < 0, -2 * values + 1, 3 * values + 1) + rng.normal(0, 0.25, len(x))
    training, validation, tests = {}, {}, {}
    for scope, (lo, hi) in bounds.items():
        x = np.linspace(lo, hi, 25).reshape(-1, 1)
        v = rng.uniform(lo, hi, (12, 1))
        t = rng.uniform(lo, hi, (30, 1))
        training[scope] = (x, observe(x))
        validation[scope] = (v, observe(v))
        tests[scope] = (t, observe(t))
    x_val = np.concatenate([validation[k][0] for k in bounds])
    slices = {"left": slice(0, 12), "right": slice(12, 24)}
    m = Master("M")
    parents = {scope: Disciple("D1-" + scope) for scope in bounds}
    children = {scope: Disciple("D2-" + scope) for scope in bounds}
    joint = Disciple("D2-joint")
    system = TLSystem(Mission("Estimate response"), Problem("Unknown relation"), master=m)
    system.recruit(m, tuple(parents.values()))
    p = Practice(operations=OperationRef("examples.branching_heritage", "activity"))
    system.add_object(p)
    h = Tradition(Path(root) / "heritage")
    budget = Budget()
    refs, relays, examinations = {}, {}, {}
    scope_by_actor = {actor.id: name for name, actor in parents.items()}

    def parent_work(scope):
        lo, hi = bounds[scope]
        x, y = training[scope]
        data = resources(x_train=x, y_train=y, x_eval=x_val,
                         proposals=np.linspace(lo, hi, 8).reshape(-1, 1))
        return Work(PracticeRequest(p, parents[scope].id, PracticalFramework(
                    ("x_train", "y_train", "x_eval", "proposals")),
                    configuration={"scope": scope}), 1, resources=data)

    def guided_work(actor, scopes, evaluation):
        request = PracticeRequest(p, actor.id, PracticalFramework(("x_eval",)))
        for scope in scopes:
            contents = tuple(h.mobilize_object(system, ref, actor, mode="internal", scope=scope)
                             for ref in refs[scope])
            request = guide(system, relays[scope], request, Intervention(contents=contents))
        return Work(request, 1, resources=resources(x_eval=evaluation))

    def on_completed(system, result, report):
        nonlocal h
        scope = scope_by_actor.get(result.disciple_id)
        if scope is None:
            return ()
        refs[scope] = h.preserve_productions(system, result)
        predictions = np.asarray(result.output["predictions"])
        examinations[scope] = {}
        for context in bounds:
            y = validation[context][1]
            mse = float(mean_squared_error(y, predictions[slices[context]]))
            # Local ordinary constant baseline, fitted only on that scope's training observations.
            null_mse = float(mean_squared_error(y, np.full(len(y), training[context][1].mean())))
            accepted = mse < null_mse
            examinations[scope][context] = {"mse": mse, "null_mse": null_mse, "accepted": accepted}
            for ref in refs[scope]:
                h.examine(system, ref, m, lambda _, accepted=accepted, mse=mse, null_mse=null_mse:
                          {"accepted": accepted, "mse": mse, "null_mse": null_mse}, scope=context)
                if accepted:
                    h.integrate(system, ref, scope=context)
        # Local continuation is triggered by this parent alone.
        if not examinations[scope][scope]["accepted"]:
            return ()
        relay = system.promote_experimentally(parents[scope], m, result, aspirants=(children[scope],),
                 policy=lambda _: {"accepted": examinations[scope][scope]["accepted"],
                                   "origin_agrees": True})
        relays[scope] = relay
        system.recruit(relay, (children[scope],))
        h.save()
        h = Tradition.load(h.root)
        works = [guided_work(children[scope], (scope,), tests[scope][0])]
        if len(relays) == len(bounds):
            # This particular joint operation needs both contributions; no global barrier.
            for owner in bounds:
                system.recruit(relays[owner], (joint,))
            works.append(guided_work(joint, tuple(bounds),
                                     np.concatenate([tests[k][0] for k in bounds])))
        return works

    reports = run_works(system, [parent_work(scope) for scope in bounds],
                        Resources(), budget, max_workers=2, on_completed=on_completed)
    by_actor = {report.disciple_id: report for report in reports}
    results = {}
    for scope in bounds:
        child = by_actor.get(children[scope].id)
        if child is not None and not child.error:
            results[scope] = float(mean_squared_error(tests[scope][1], child.results[-1].output["predictions"]))
    j = by_actor.get(joint.id)
    if j is not None and not j.error:
        results["joint"] = float(mean_squared_error(
            np.concatenate([tests[k][1] for k in bounds]), j.results[-1].output["predictions"]))
    rejected = []
    for origin, target in (("left", "right"), ("right", "left")):
        if origin not in refs or target not in relays:
            continue
        for ref in refs[origin]:
            try:
                h.mobilize_object(system, ref, children[target], mode="internal", scope=target)
            except ValueError as exc:
                rejected.append((ref, target, str(exc)))
    outside = None
    if j is not None and not j.error:
        outside = realize(system, PracticeRequest(p, joint.id, PracticalFramework(("x_eval",)),
                          object_ids=tuple(ref for scope in bounds for ref in refs[scope])),
                          resources(x_eval=[[0.0]]), budget)
    h.save()
    return {"system": system, "heritage": h, "refs": refs, "parents": parents,
            "children": children, "joint": joint, "reports": by_actor,
            "examinations": examinations, "test_mse": results, "rejected": rejected,
            "outside": outside, "budget": budget.snapshot()}


if __name__ == "__main__":
    with TemporaryDirectory(prefix="tl-branches-") as root:
        report = run(root)
        print("Validation:", report["examinations"])
        print("Independent descendant test MSE:", report["test_mse"])
        print("Rejected cross-scope imports:", len(report["rejected"]))
        print("Uncovered input:", report["outside"].error if report["outside"] else None)
        print("Run budget:", report["budget"])
