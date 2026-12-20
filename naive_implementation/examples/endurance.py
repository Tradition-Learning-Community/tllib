"""Integrated experimental endurance receipt; deterministic application data, real process kill."""
import json
from pathlib import Path
import subprocess
import sys
from threading import Event, Thread
from time import monotonic, sleep

import numpy as np
from sklearn.metrics import mean_squared_error

from tl_experimental import (
    Master, Disciple, Community, Mission, Problem, TLSystem, Session, Tradition,
    Practice, PracticeRequest, PracticalFramework, OperationRef, Work,
    Principle, Message, Intervention, guide,
)
from tl_experimental.reporting import snapshot, export_report
from examples.collective_heritage import local_summary, combined_estimate
from examples.branching_heritage import activity
from examples.operating_heritage import resources


def wait_until(predicate, timeout=20):
    deadline = monotonic() + timeout
    while not predicate():
        if monotonic() >= deadline:
            raise TimeoutError("Endurance synchronization timeout")
        sleep(.01)


def gate(config):
    path = Path(config["gate"])
    if path.exists():
        path.with_name(path.name + "-" + config["label"]).write_text("entered")
        wait_until(lambda: not path.exists())


def summarize(data, config):
    gate(config)
    if config.get("fail"):
        raise ValueError("Intentional invalid local resource")
    return local_summary(data, config)


def inherit(data, config):
    gate(config)
    return activity(data, config)


def revise(data, config):
    prior, pairs = (next(o for o in config["tl_associated_contents"] if isinstance(o, kind))
                    for kind in (Principle, Message))
    old = pairs.content
    x = np.concatenate((np.array(old["x"]), data["x_new"]))
    y = np.concatenate((np.array(old["y"]), data["y_new"]))
    coef = np.linalg.lstsq(np.column_stack((np.ones(len(x)), x[:, 0])), y, rcond=None)[0]
    grid = np.array(old["x"])
    prediction = coef[0] + coef[1] * grid[:, 0]
    return {"tl_used_objects": [prior.id, pairs.id],
            "tl_transformations": [
                (prior.id, Principle({"scope": old["scope"], "direction":
                                      "increasing" if coef[1] >= 0 else "decreasing"})),
                (pairs.id, Message({**old, "y": prediction.tolist()}, source="revised pairs"))],
            "tl_discoveries": [Message({"kind": "revision_sample_count", "count": len(data["y_new"])})]}


def run(root, *, seed=42, rounds=4, interrupt=True):
    root = Path(root).resolve()
    rng = np.random.default_rng(seed)
    def observe(x):
        v = x[:, 0]
        return np.where(v < 0, 1 - 2*v, 1 + 3*v) + rng.normal(0, .15, len(v))

    bounds = {"left": (-3., -.1), "right": (.1, 3.)}
    m = Master("M")
    a, b, c, f, r1, r2 = [Disciple(n) for n in ("A", "B", "C", "F", "R1", "R2")]
    community = Community("C")
    system = TLSystem(Mission("Estimate local responses"), Problem("Unknown relation"), master=m)
    system.recruit(m, (a, b, c, f, r1, r2))
    system.add_actor(community)
    system.set_community_participants(community, (m, a, b, c, f, r1, r2))
    system.set_cohort("AB", (a.id, b.id))
    system.set_cohort("BC", (b.id, c.id))
    p = Practice(operations=OperationRef("examples.endurance", "summarize"))
    system.add_object(p)
    session = Session(root, system)
    pause_gate = root / "pause"
    train = {}
    for actor, x in ((a, np.linspace(-3, -.1, 25)[:, None]),
                     (b, np.zeros((10, 1))), (c, np.linspace(.1, 3, 25)[:, None]),
                     (f, np.zeros((2, 1)))):
        y = observe(x)
        train[actor.name] = (x, y)
        session.queue(Work(PracticeRequest(p, actor.id, PracticalFramework(("x", "y")),
                      configuration={"gate": str(pause_gate), "label": actor.name,
                                     "fail": actor is f}), rounds if actor is not f else 1,
                      resources=resources(x=x, y=y)))
    if interrupt:
        pause = Event()
        pause_gate.touch()
        errors = []
        def stopper():
            try:
                wait_until(lambda: len(list(root.glob("pause-*"))) >= 2)
                pause.set()
            except Exception as exc:
                errors.append(exc)
            finally:
                pause_gate.unlink(missing_ok=True)
        thread = Thread(target=stopper)
        thread.start()
        try:
            session.run(pause=pause, max_workers=2)
        finally:
            thread.join()
        if errors:
            raise errors[0]
        if session.totals["runs"] != 2 or not session.pending:
            raise AssertionError("Pause did not drain exactly two concurrent activities")
        session = Session.load(root, trusted=True)
        while session.pending:
            session.run(max_runs=3, max_workers=3)
            session = Session.load(root, trusted=True)
    else:
        session.run(max_workers=3)
    s, h = session.system, session.tradition
    actors = {i.name: i for i in s.actors if not isinstance(i, Community)}
    m, r1, r2 = (actors[n] for n in ("M", "R1", "R2"))
    community = next(i for i in s.actors if isinstance(i, Community))
    local = {n: session.latest[(actors[n].id, p.id)] for n in ("A", "B", "C")}
    refs, pooled_delta, validation, test = {}, {}, {}, {}
    for scope, cohort, names in (("left", "AB", ("A", "B")), ("right", "BC", ("B", "C"))):
        results = tuple(local[n] for n in names)
        joint = s.collaborate_recorded(cohort, results,
                                      lambda rs: combined_estimate(rs, scope, bounds[scope]))
        refs[scope] = h.preserve_collective_productions(s, joint)
        x = np.concatenate([train[n][0] for n in names])
        y = np.concatenate([train[n][1] for n in names])
        expected = np.linalg.lstsq(np.column_stack((np.ones(len(x)), x[:, 0])), y, rcond=None)[0]
        pooled_delta[scope] = float(np.max(np.abs(expected - joint.output["coefficients"])))
        validation[scope] = [(v, observe(v)) for v in
                             [rng.uniform(*bounds[scope], (20, 1)) for _ in range(2)]]
        t = rng.uniform(*bounds[scope], (40, 1))
        test[scope] = t, observe(t)
    null = {scope: float(np.concatenate([train[n][1] for n in names]).mean())
            for scope, names in (("left", ("A", "B")), ("right", ("B", "C")))}
    def examine(candidates, context):
        pairs = next(h.object(i).content for i in candidates if isinstance(h.object(i), Message))
        x = np.array(pairs["x"])[:, 0]
        coef = np.linalg.lstsq(np.column_stack((np.ones(len(x)), x)), pairs["y"], rcond=None)[0]
        def protocol(domain, index):
            def review(item):
                obj = h.object(item["fields"]["id"])
                coherent = (obj.content == pairs if isinstance(obj, Message) else
                            obj.knowledge["direction"] == ("increasing" if coef[1] >= 0 else "decreasing"))
                xx, yy = validation[domain][index]
                mse = float(mean_squared_error(yy, coef[0] + coef[1]*xx[:, 0]))
                base = float(mean_squared_error(yy, np.full(len(yy), null[domain])))
                return {"accepted": bool(coherent and mse < base), "mse": mse, "baseline": base}
            return review
        accepted = []
        for ref in candidates:
            domains = ("left", "right") if context == "whole" else (context, context)
            exam = h.examine_collectively(s, ref, community,
                    [(r1, protocol(domains[0], 0)), (r2, protocol(domains[1], 1))],
                    lambda rows: {"accepted": all(row["decision"]["accepted"] for row in rows)},
                    scope=context)
            if exam["decision"] and exam["decision"]["accepted"]:
                h.integrate(s, ref, scope=context, examination_id=exam["id"])
                accepted.append(ref)
        return accepted
    def unavailable(_):
        raise OSError("Intentional unavailable reviewer resource")
    incomplete = h.examine_collectively(s, refs["left"][0], community,
                  [(r1, unavailable), (r2, unavailable)],
                  lambda rows: {"accepted": all(row["decision"]["accepted"] for row in rows)},
                  scope="left")
    assert incomplete["decision"] is None
    try:
        h.integrate(s, refs["left"][0], scope="left", examination_id=incomplete["id"])
    except ValueError:
        pass
    else:
        raise AssertionError("Incomplete collective examination integrated")
    rejected = 0
    for scope in bounds:
        rejected += len(refs[scope]) - len(examine(refs[scope], "whole"))
        if set(examine(refs[scope], scope)) != set(refs[scope]):
            raise AssertionError("Local examination rejected a contribution")
    # Two branches, descendants can be recruited independently.
    d2, right, d3 = [Disciple(n) for n in ("D2-left", "D2-right", "D3")]
    for name, child in (("A", d2), ("C", right)):
        parent = actors[name]
        scope = "left" if name == "A" else "right"
        relay = s.promote_experimentally(parent, m, local[name], aspirants=(child,),
                policy=lambda _: {"accepted": set(refs[scope]) <= set(h.integrated_in(scope)),
                                  "origin_agrees": True})
        s.recruit(relay, (child,))
    s.set_community_participants(community, (m, r1, r2, d2, right))
    revision = Practice(operations=OperationRef("examples.endurance", "revise"))
    inherited = Practice(operations=OperationRef("examples.endurance", "inherit"))
    s.add_object(revision)
    s.add_object(inherited)
    def request(actor, practice, scopes, names, config):
        req = PracticeRequest(practice, actor.id, PracticalFramework(names), configuration=config)
        for scope in scopes:
            contents = tuple(h.mobilize_object(s, ref, actor, mode="internal", scope=scope)
                             for ref in refs[scope])
            master = next(i for i in s.masters if (i.id, actor.id) in s.filiations)
            req = guide(s, master, req, Intervention(contents=contents))
        return req
    new_x = rng.uniform(*bounds["left"], (30, 1))
    crash_gate = root / "crash"
    session.queue(Work(request(d2, revision, ("left",), ("x_new", "y_new"), {}), 1,
                       resources=resources(x_new=new_x, y_new=observe(new_x))),
                  Work(request(right, inherited, ("right",), ("x_eval",),
                               {"gate": str(crash_gate), "label": "right"}), 1,
                       resources=resources(x_eval=test["right"][0])))
    # Original raw observations no longer provided to the descendants.
    del train
    session.run(max_workers=2)
    revision_result = session.latest[(d2.id, revision.id)]
    produced = h.preserve_productions(s, revision_result)
    revised = tuple(ref for ref in produced if ref in {o.id for _, o in revision_result.output["tl_transformations"]})
    if len(revised) != 2 or set(examine(revised, "left")) != set(revised):
        raise AssertionError("Revision failed examination")
    def heldout_error(candidates):
        pairs = next(h.object(ref).content for ref in candidates if isinstance(h.object(ref), Message))
        xx = np.array(pairs["x"])[:, 0]
        coef = np.linalg.lstsq(np.column_stack((np.ones(len(xx)), xx)), pairs["y"], rcond=None)[0]
        return [float(mean_squared_error(y, coef[0] + coef[1]*x[:, 0])) for x, y in validation["left"]]
    revision_mse = {"inherited": heldout_error(refs["left"]), "revised": heldout_error(revised)}
    refs["left"] = revised
    relay = s.promote_experimentally(d2, actors["A"], revision_result, aspirants=(d3,),
              policy=lambda _: {"accepted": set(revised) <= set(h.integrated_in("left")), "origin_agrees": True})
    s.recruit(relay, (d3,))
    s.recruit(actors["C"], (d3,))
    x_eval = np.concatenate([test[k][0] for k in bounds])
    y_eval = np.concatenate([test[k][1] for k in bounds])
    session.queue(Work(request(d3, inherited, tuple(bounds), ("x_eval",),
                          {"gate": str(crash_gate), "label": "D3"}), rounds,
                       resources=resources(x_eval=x_eval)))
    for actor in (actors["B"], actors["F"]):
        s.remove_actor(actor.id)
    session.save()
    killed = None
    if interrupt:
        crash_gate.touch()
        before = Session.inspect(root)
        child = subprocess.Popen([sys.executable, "-m", "examples.endurance", "worker", str(root)])
        signal = root / "crash-D3"
        try:
            wait_until(lambda: signal.exists() or child.poll() is not None)
            if child.poll() is not None:
                raise RuntimeError("Worker exited before interruption")
            child.kill()
            killed = child.wait(timeout=10)
        finally:
            if child.poll() is None:
                child.kill()
                child.wait()
        assert Session.inspect(root) == before
        interrupted = Session.load(root, trusted=True)
        try:
            interrupted.run()
        except RuntimeError as exc:
            assert "reconciliation" in str(exc)
        else:
            raise AssertionError("Unsafe automatic replay")
        assert signal.read_text() == "entered"
        signal.unlink()
        crash_gate.unlink()
        session = Session.reconcile(root, trusted=True, effects_checked=True,
                                    note="Inspected and removed probe's only external marker")
    while session.pending:
        session.run(max_runs=2 if interrupt else None, max_workers=2)
        session = Session.load(root, trusted=True)
    result = session.latest[(d3.id, inherited.id)]
    report = snapshot(session)
    export_report(report, root / "report")
    standalone = Tradition.load(session.tradition.root)
    assert {r["reference"]: r for r in standalone.object_contributions} == {
        r["reference"]: r for r in session.tradition.object_contributions}
    return {"report": report, "pooled_delta": pooled_delta, "rejected": rejected,
            "killed": killed, "revision_validation_mse": revision_mse, "mse": float(mean_squared_error(y_eval, result.output["predictions"])),
            "predictions": result.output["predictions"],
            "original_training_count": result.output["original_training_count"],
            "synthetic_training_count": result.output["synthetic_training_count"]}


if __name__ == "__main__":
    if sys.argv[1] == "worker":
        Session.load(sys.argv[2], trusted=True).run()
    else:
        result = run(sys.argv[2], seed=int(sys.argv[3]) if len(sys.argv) > 3 else 42,
                     rounds=int(sys.argv[4]) if len(sys.argv) > 4 else 4)
        print(json.dumps({k: v for k, v in result.items() if k not in ("report", "predictions")}))
