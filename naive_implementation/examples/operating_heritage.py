"""Technical probe, not a scientific experiment or general TL algorithm.

The application declares how these particular contents influence regression.
Predicted pairs are identified as synthetic, never original observations.
"""
from tempfile import TemporaryDirectory
from pathlib import Path

import numpy as np
from sklearn.linear_model import LinearRegression
from sklearn.metrics import mean_squared_error

from tl_experimental import (
    Budget, Disciple, Master, Message, Principle, Mission, Problem, TLSystem,
    OperationRef, PracticalFramework, Practice, PracticeRequest, Resources,
    Tradition, Intervention, guide, realize,
)


def affine_activity(data, config):
    """Explicit domain adapter; no implicit interpretation by the TL runtime."""
    used, directions, inherited = [], [], []
    for obj in config.get("tl_associated_contents", ()):
        if isinstance(obj, Principle) and obj.knowledge in ("increasing", "decreasing"):
            directions.append(obj.knowledge)
            used.append(obj.id)
        elif isinstance(obj, Message) and isinstance(obj.content, dict):
            if obj.content.get("kind") == "estimated_pairs":
                inherited.append(obj.content)
                used.append(obj.id)
    if len(set(directions)) > 1 or len(inherited) > 1:
        raise ValueError("Ambiguous regression content")
    if inherited and ("x_train" in data or "y_train" in data):
        raise ValueError("This example requires exactly one training source")
    if inherited:
        x, y = inherited[0]["x"], inherited[0]["y"]
        source = "synthetic"
    else:
        x, y = data["x_train"], data["y_train"]
        source = "original"
    sign = -1 if "decreasing" in directions else 1
    x = np.asarray(x, dtype=float)
    model = LinearRegression(positive=bool(directions))
    model.fit(sign * x, y)
    predictions = model.predict(sign * np.asarray(data["x_eval"]))
    output = {"predictions": predictions.tolist(), "training_source": source,
              "training_count": len(y), "original_training_count": len(y) if not inherited else 0,
              "tl_used_objects": used}
    # The operation, not the caller, generates candidate objects from its result.
    if "proposals" in data:
        proposals = np.asarray(data["proposals"])
        estimates = model.predict(sign * proposals)
        direction = "increasing" if model.coef_[0] * sign >= 0 else "decreasing"
        output["tl_discoveries"] = [
            Principle(direction, support="estimated affine response direction"),
            Message({"kind": "estimated_pairs", "x": proposals.tolist(),
                     "y": estimates.tolist()}, source="activity predictions"),
        ]
    return output


def resources(**data):
    result = Resources()
    for name, value in data.items():
        result.add(name, value)
    return result


def run(root):
    rng = np.random.default_rng(42)
    x = rng.uniform(-5, 5, (100, 1))
    y = 3 * x[:, 0] + 2 + rng.normal(0, 1, 100)
    m, d1, d2, control = Master("M"), Disciple("D1"), Disciple("D2"), Disciple("control")
    system = TLSystem(Mission("Estimate response"), Problem("Unknown relation"), master=m)
    system.recruit(m, (d1, control))
    p = Practice(operations=OperationRef("examples.operating_heritage", "affine_activity"))
    system.add_object(p)
    budget = Budget()
    original = resources(x_train=x[:80], y_train=y[:80], x_eval=x[80:],
                         proposals=np.linspace(-5, 5, 10).reshape(-1, 1))
    frame = PracticalFramework(("x_train", "y_train", "x_eval", "proposals"))
    base = realize(system, PracticeRequest(p, d1.id, frame), original, budget)
    wrong = guide(system, m, PracticeRequest(p, control.id, frame),
                  Intervention(contents=(Principle("decreasing"),)))
    negative = realize(system, wrong, original, budget)
    right = guide(system, m, PracticeRequest(p, d1.id, frame),
                  Intervention(contents=(Principle("increasing"),)))
    first = realize(system, right, original, budget)
    for result in (base, negative, first):
        if result.status != "completed":
            raise RuntimeError(result.error)
    heritage = Tradition(Path(root) / "heritage")
    refs = heritage.preserve_discoveries(system, base)
    # Technical examination only: check that candidates have coherent finite
    # contents. Evaluation labels are not consulted for these decisions.
    candidates = [heritage.object(ref) for ref in refs]
    direction = next(obj.knowledge for obj in candidates if isinstance(obj, Principle))
    pairs = next(obj.content for obj in candidates if isinstance(obj, Message))
    dx = np.diff(np.asarray(pairs["x"])[:, 0])
    dy = np.diff(pairs["y"])
    coherent = (pairs["kind"] == "estimated_pairs" and len(pairs["x"]) == len(pairs["y"])
                and np.isfinite(pairs["x"]).all() and np.isfinite(pairs["y"]).all()
                and (dx > 0).all() and ((dy >= 0).all() if direction == "increasing"
                                        else (dy <= 0).all()))
    for ref in refs:
        heritage.examine(system, ref, m, lambda _: {"accepted": bool(coherent)})
        heritage.integrate(system, ref)
    relay = system.promote_experimentally(
        d1, m, base, aspirants=(d2,),
        policy=lambda _: {"accepted": bool(coherent), "origin_agrees": True},
    )
    system.recruit(relay, (d2,))
    heritage.save()
    # D2 gets only evaluation inputs as resources. Original training resources
    # are removed; inherited synthetic pairs are supplied through object selection.
    for name in frame.resources:
        original.remove(name)
    del original
    restored = Tradition.load(heritage.root)
    for ref in refs:
        restored.mobilize_object(system, ref, d2, mode="internal")
    second = realize(system, PracticeRequest(p, d2.id, PracticalFramework(("x_eval",)),
                                             object_ids=refs),
                     resources(x_eval=x[80:]), budget)
    if second.status != "completed":
        raise RuntimeError(second.error)
    unavailable = realize(system, PracticeRequest(p, d2.id, PracticalFramework(("x_eval",))),
                          resources(x_eval=x[80:]), budget)
    return {"system": system, "heritage": restored, "baseline": base, "negative": negative,
            "first": base, "guided": first, "second": second, "unavailable": unavailable, "refs": refs,
            "mse": {name: float(mean_squared_error(y[80:], result.output["predictions"]))
                    for name, result in (("baseline", base), ("wrong", negative),
                                         ("guided", first), ("inherited", second))}}


if __name__ == "__main__":
    with TemporaryDirectory(prefix="tl-operating-") as root:
        report = run(root)
        print("MSE:", report["mse"])
        print("D2 training:", report["second"].output["training_source"],
              report["second"].output["training_count"],
              "original:", report["second"].output["original_training_count"])
        print("D2 without inheritance:", report["unavailable"].error)
        print("Filiations:", report["system"].filiations)
