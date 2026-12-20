"""Real cooperative computation and experimental collective examination.

Local QR summaries are combined by an ordinary distributed least-squares
procedure. This is an application algorithm, not a new TL equation.
"""
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from sklearn.metrics import mean_squared_error

from tl_experimental import (
    Budget, Master, Disciple, Community, Mission, Problem, TLSystem,
    Message, Principle, OperationRef, Practice, PracticeRequest, PracticalFramework,
    Tradition, Resources, Work, run_works, realize,
)
from examples.operating_heritage import resources


def local_summary(data, config):
    x, y = np.asarray(data["x"]), np.asarray(data["y"])
    design = np.column_stack((np.ones(len(x)), x[:, 0]))
    q, r = np.linalg.qr(design, mode="reduced")
    return {"r": r.tolist(), "projected_target": (q.T @ y).tolist(),
            "count": len(y)}


def combined_estimate(results, scope, bounds):
    # The collective computation only receives the local numerical summaries.
    r = np.vstack([res.output["r"] for res in results])
    z = np.concatenate([res.output["projected_target"] for res in results])
    coefficients, _, rank, _ = np.linalg.lstsq(r, z, rcond=None)
    if rank != 2:
        raise ValueError("The combined affine problem is rank deficient")
    grid = np.linspace(*bounds, 10).reshape(-1, 1)
    predictions = coefficients[0] + coefficients[1] * grid[:, 0]
    return {"coefficients": coefficients.tolist(), "local_sample_count": sum(
        res.output["count"] for res in results), "tl_discoveries": [
        Principle({"scope": scope, "direction": "increasing" if coefficients[1] >= 0 else "decreasing"}),
        Message({"scope": scope, "kind": "estimated_pairs", "bounds": list(bounds),
                 "x": grid.tolist(), "y": predictions.tolist()}, source="joint least-squares predictions"),
    ]}


def run(root, *, seed=42):
    rng = np.random.default_rng(seed)
    def observe(x):
        v = x[:, 0]
        return np.where(v < 0, -2*v + 1, 3*v + 1) + rng.normal(0, 0.2, len(v))

    m = Master("M")
    a, b, c, r1, r2, future = (Disciple(name) for name in ("A", "B", "C", "R1", "R2", "Future"))
    community = Community("Review and continuity")
    s = TLSystem(Mission("Estimate response"), Problem("Unknown local relations"), master=m)
    s.recruit(m, (a, b, c, r1, r2))
    s.add_actor(community)
    s.set_community_participants(community, (m, a, b, c, r1, r2))
    for member in (m, a, b, c, r1, r2):
        s.relate(member.id, community.id)
    s.set_cohort("AB", (a.id, b.id))
    s.set_cohort("BC", (b.id, c.id))
    p = Practice(operations=OperationRef("examples.collective_heritage", "local_summary"))
    h = Tradition(Path(root) / "heritage")
    s.add_object(p)
    budget = Budget()

    training = {}
    for actor, x in ((a, np.linspace(-3, -0.2, 20).reshape(-1, 1)),
                     (b, np.zeros((10, 1))),
                     (c, np.linspace(0.2, 3, 20).reshape(-1, 1))):
        training[actor.id] = x, observe(x)
    reports = run_works(s, [Work(PracticeRequest(p, actor.id, PracticalFramework(("x", "y"))), 1,
                                    resources=resources(x=training[actor.id][0], y=training[actor.id][1]))
                            for actor in (a, b, c)], Resources(), budget, max_workers=3)
    if any(report.error for report in reports):
        raise RuntimeError([report.error for report in reports])
    local = {report.disciple_id: report.results[0] for report in reports}
    bounds = {"left": (-3.0, 0.0), "right": (0.0, 3.0)}
    joint, refs, pooled_error = {}, {}, {}
    for scope, cohort, authors in (("left", "AB", (a, b)), ("right", "BC", (b, c))):
        joint[scope] = s.collaborate_recorded(cohort, tuple(local[i.id] for i in authors),
                         lambda results, scope=scope: combined_estimate(results, scope, bounds[scope]))
        refs[scope] = h.preserve_collective_productions(s, joint[scope])
        # Independent technical check against an ordinary pooled least-squares fit.
        xx = np.concatenate([training[i.id][0] for i in authors])
        yy = np.concatenate([training[i.id][1] for i in authors])
        expected = np.linalg.lstsq(np.column_stack((np.ones(len(xx)), xx[:, 0])), yy, rcond=None)[0]
        pooled_error[scope] = float(np.max(np.abs(expected - joint[scope].output["coefficients"])))

    validation, test = {}, {}
    for scope, (lo, hi) in bounds.items():
        validation[scope] = []
        for _ in range(2):
            x = rng.uniform(lo, hi, (15, 1))
            validation[scope].append((x, observe(x)))
        x = rng.uniform(lo, hi, (30, 1))
        test[scope] = x, observe(x)
    # Compare each candidate against a constant baseline fitted to local training,
    # not fitted to the examination labels. The reviewers have distinct resources.
    null = {"left": np.concatenate((training[a.id][1], training[b.id][1])).mean(),
            "right": np.concatenate((training[b.id][1], training[c.id][1])).mean()}

    def review(reference_scope, review_scope, index):
        def evaluate(item):
            obj = h.object(item["fields"]["id"])
            pairs = next(h.object(ref).content for ref in refs[reference_scope]
                         if isinstance(h.object(ref), Message))
            if isinstance(obj, Principle):
                expected = np.diff(pairs["y"])
                orientation = "increasing" if expected.mean() >= 0 else "decreasing"
                coherent = obj.knowledge["direction"] == orientation
            else:
                coherent = obj.content == pairs
            x, y = validation[review_scope][index]
            # Reconstruct from the candidate Message alone, not the training arrays.
            grid = np.asarray(pairs["x"])[:, 0]
            coeff = np.linalg.lstsq(np.column_stack((np.ones(len(grid)), grid)), pairs["y"], rcond=None)[0]
            mse = float(mean_squared_error(y, coeff[0] + coeff[1]*x[:, 0]))
            base = float(mean_squared_error(y, np.full(len(y), null[review_scope])))
            return {"accepted": bool(coherent and mse < base), "mse": mse,
                    "constant_baseline_mse": base, "domain": review_scope}
        return evaluate

    # Application policy for this receipt: every requested test must accept.
    # This is not a TL voting rule or a scientific community threshold.
    def decide(reviews):
        return {"accepted": all(row["decision"]["accepted"] for row in reviews),
                "protocol": "all requested local tests pass"}

    review_records = {}
    for candidate_scope in bounds:
        review_records[candidate_scope] = {}
        for ref in refs[candidate_scope]:
            global_exam = h.examine_collectively(s, ref, community, [
                (r1, review(candidate_scope, "left", 0)),
                (r2, review(candidate_scope, "right", 0)),
            ], decide, scope="whole")
            local_exam = h.examine_collectively(s, ref, community, [
                (r1, review(candidate_scope, candidate_scope, 0)),
                (r2, review(candidate_scope, candidate_scope, 1)),
            ], decide, scope=candidate_scope)
            review_records[candidate_scope][ref] = {"whole": global_exam, "local": local_exam}
            for scope, exam in (("whole", global_exam), (candidate_scope, local_exam)):
                if exam["decision"] and exam["decision"]["accepted"]:
                    h.integrate(s, ref, scope=scope, examination_id=exam["id"])
            if local_exam["decision"] and local_exam["decision"]["accepted"]:
                h.mobilize_object(s, ref, community, mode="internal", scope=candidate_scope)

    # Retire original contributors; the Community still holds the integrated contents.
    for actor in (a, b, c):
        s.remove_actor(actor.id)
    h.save()
    h = Tradition.load(h.root)
    s.recruit(m, (future,))
    s.set_community_participants(community, (m, r1, r2, future))
    s.relate(community.id, future.id)
    selected = []
    for scope, refs_here in refs.items():
        for ref in refs_here:
            if ref in h.integrated_in(scope):
                obj = h.mobilize_object(s, ref, future, mode="internal", scope=scope)
                selected.append(obj.id)
    p2 = Practice(operations=OperationRef("examples.branching_heritage", "activity"))
    s.add_object(p2)
    xx = np.concatenate([test[scope][0] for scope in bounds])
    yy = np.concatenate([test[scope][1] for scope in bounds])
    final = realize(s, PracticeRequest(p2, future.id, PracticalFramework(("x_eval",)),
                                       object_ids=tuple(selected)), resources(x_eval=xx), budget)
    h.save()
    mse = float(mean_squared_error(yy, final.output["predictions"])) if final.status == "completed" else None
    return {"system": s, "heritage": h, "community": community, "authors": (a, b, c),
            "future": future, "joint": joint, "refs": refs, "reviews": review_records,
            "pooled_error": pooled_error, "future_result": final, "test_mse": mse}


if __name__ == "__main__":
    with TemporaryDirectory(prefix="tl-collectives-") as root:
        result = run(root)
        print("Joint versus pooled coefficient maximum absolute difference:", result["pooled_error"])
        for scope, records in result["reviews"].items():
            sample = next(iter(records.values()))
            for context, review in sample.items():
                print(scope, context, [(r["decision"]["mse"], r["decision"]["accepted"])
                                      for r in review["reviews"]], "decision:", review["decision"])
        print("Future independent test MSE:", result["test_mse"])
        print("Original training count:", result["future_result"].output["original_training_count"]
              if result["future_result"].status == "completed" else result["future_result"].error)
