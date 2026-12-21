"""Conventional informed comparator. Same catalogue, data, operations and search means."""
from dataclasses import asdict
from pathlib import Path
from time import perf_counter, process_time
from uuid import uuid4
import argparse
import json
import os

from sklearn.tree import DecisionTreeRegressor
from tl_experimental import Consequence, form_preferences, fit_consequence_model, undominated
from .campaign import (Plan, Trial, FEATURES, FAMILIES, SHIFTS, candidate_trials,
                       practice_operation, situation, _rank, composition_examination)
from .experience import OUTCOMES, ChooseWithinLimits
from .values import compare_outcomes
from .principles import initial_principles
from .instrumentation import ExperimentReport, ResourceBudget
from .operations import MeasuredOperations


def _write(path, value):
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(value, indent=2), encoding="utf-8")
    os.replace(tmp, path)


def _choose(plan, training, budget, context):
    options = candidate_trials(plan, training)
    if not options:
        return None
    if len(training) < plan.experience_minimum:
        if training and training[-1]["robustness"] < training[-1]["accuracy"] and not training[-1]["trial"]["augmented"]:
            options.sort(key=lambda t: not t.augmented)
        return options[0]
    history = tuple(Consequence(r["activity_id"], context, tuple(r["situation"]),
                               tuple(r[k] for k in OUTCOMES), r["activity_id"]) for r in training)
    value = form_preferences(history[-plan.cycles:], features=FEATURES, context=context,
                             compare=compare_outcomes, regularization=1.0)
    encode = lambda t: situation(t, plan.sizes[-1])
    if value is not None:
        permitted = set(undominated(tuple(map(encode, options)), (value,)))
        options = [t for t in options if encode(t) in permitted]
    estimator = fit_consequence_model(history, context=context,
                                      estimator=DecisionTreeRegressor(max_depth=2, random_state=0))
    predictions = estimator.predict([encode(t) for t in options])
    index = ChooseWithinLimits(budget.cpu_seconds, plan.sizes[-1])(predictions)
    return options[index] if index is not None else None


def run_informed(root, output, plan=None, budget=None, *, max_runs=None, resume=False):
    """Persistent, validation-only native comparison, without a TL system or heritage."""
    root, output = Path(root).resolve(), Path(output).resolve()
    if output == root or output in root.parents or (root/"conventional_s01") in (output, *output.parents):
        raise ValueError("Use a new independent output directory")
    if max_runs is not None and max_runs < 1:
        raise ValueError("Positive run limit required")
    started, cpu = perf_counter(), process_time()
    state_path = output/"state.json"
    if resume:
        if plan is not None or budget is not None:
            raise ValueError("Use persisted plan and budget")
        state = json.loads(state_path.read_text())
        if Path(state["root"]) != root:
            raise ValueError("Dataset root changed")
        desc = state["plan"]
        plan = Plan(**{**desc, "sizes": tuple(desc["sizes"]), "kinds": tuple(desc["kinds"])})
        budget = ResourceBudget(**state["budget"])
        ledger = ExperimentReport(output/"ledger.json", budget)
        if len(ledger.state["events"]) != state["ledger_event_count"]:
            raise RuntimeError("Interrupted comparison: reconcile ledger and artifacts before resuming")
    else:
        plan, budget = plan or Plan(), budget or ResourceBudget()
        output.mkdir(parents=True, exist_ok=False)
        ops = MeasuredOperations(root, output, budget)
        selections = {str(n): list(map(int, ops.subset(n, plan.seed))) for n in plan.sizes}
        state = {"root": str(root), "plan": asdict(plan), "budget": asdict(budget),
                 "selections": selections, "fingerprint": ops.repository.manifest["prepared_sha256"],
                 "records": [], "ledger_event_count": len(ops.report.state["events"]), "finished": False}
        _write(state_path, state)
    context = "informed:" + state["fingerprint"] + ":validation-shifts-v1"
    principle = initial_principles()[1]
    records = state["records"]
    limit = max_runs if max_runs is not None else plan.cycles
    for _ in range(limit):
        if state["finished"] or len(records) >= plan.cycles:
            break
        ledger = ExperimentReport(output/"ledger.json", budget)
        trained = [r for r in records if r["trial"]["kind"] != "ensemble"]
        supports, support_ids = (), ()
        with ledger.operation("conventional informed selection"):
            if len(records) == plan.cycles - 1 and len(trained) >= 2:
                best = _rank(trained)[:2]
                trial = Trial("ensemble", 0)
                supports = tuple(r["model_file"] for r in best)
                support_ids = tuple(sorted(set(best[0]["original_ids"]) | set(best[1]["original_ids"])))
            else:
                trial = _choose(plan, trained, budget, context)
        if trial is None:
            state["finished"] = True
            state["ledger_event_count"] = len(ledger.state["events"])
            _write(state_path, state)
            break
        cfg = {"root": str(root), "output": str(output), "budget": asdict(budget),
               "fingerprint": state["fingerprint"], "trial": trial,
               "seed": plan.seed, "epochs": plan.epochs, "max_size": plan.sizes[-1],
               "training_ids": state["selections"].get(str(trial.n), ()),
               "translation_principle": principle, "model_files": supports,
               "support_original_ids": support_ids}
        out = practice_operation({}, cfg)
        row = {"partition":"validation", "activity_id":str(uuid4()), "trial":out["trial"],
               "model_file":out["model_file"], "supports":out["supports"],
               "situation":out["situation"], "accuracy":out["metrics"]["accuracy"],
               "f1_macro":out["metrics"]["f1_macro"], "robustness":out["metrics"]["robustness"],
               "transformed_validation":out["metrics"]["transformed_validation"],
               "cpu_seconds":out["cpu_seconds"], "unique_originals":out["unique_originals"],
               "original_ids":out["original_ids"]}
        records.append(row)
        ledger = ExperimentReport(output/"ledger.json", budget)
        state["finished"] = len(records) == plan.cycles
        state["ledger_event_count"] = len(ledger.state["events"])
        _write(state_path, state)
    ledger = ExperimentReport(output/"ledger.json", budget)
    ledger.storage(output)
    selected = _rank(records)[0] if records else None
    result = {"status":"finished" if state["finished"] else "pending",
              "test_evaluated":False, "selected":selected, "activities":records,
              "composition_examination":composition_examination(records),
              "unique_training_originals":len(ledger.state["original_ids"]),
              "ledger":{k:v for k,v in ledger.state.items() if k not in ("events","original_ids")},
              "invocation_wall_seconds":perf_counter()-started,
              "invocation_cpu_seconds":process_time()-cpu}
    _write(output/"summary.json", result)
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    p.add_argument("--sizes",type=int,nargs="+",default=[1000,3000,5000])
    p.add_argument("--kinds",nargs="+",default=list(FAMILIES[:5]))
    p.add_argument("--cycles",type=int,default=12)
    p.add_argument("--seed",type=int,default=0)
    p.add_argument("--max-runs",type=int)
    p.add_argument("--resume",action="store_true")
    a=p.parse_args()
    plan=None if a.resume else Plan(tuple(a.sizes),tuple(a.kinds),a.seed,a.cycles)
    r=run_informed(a.root,a.output,plan,max_runs=a.max_runs,resume=a.resume)
    print(json.dumps({k:r[k] for k in ("status","selected","ledger")},indent=2))


if __name__=="__main__":
    main()
