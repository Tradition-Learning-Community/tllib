"""Campaign 002: measured validation-only learning, reusable in a notebook or CLI."""
from dataclasses import asdict, dataclass, replace
from pathlib import Path
import argparse
import os
import importlib.util
import json
from time import perf_counter, process_time
from uuid import uuid4

import numpy as np

from tl_experimental import (Master, Disciple, TLSystem, Problem, Message, Principle,
    Value, Virtue, LivedExperience, Capacity, Competence, Practice, PracticeRequest,
    PracticalFramework, OperationRef, ObjectBinding, Work, Session, Resources,
    Intervention, guide, revise_request, practice_lineage, undominated)
from .common import Catalog, ModelConfig, Preprocessing
from .instrumentation import ExperimentReport, ResourceBudget
from .operations import MeasuredOperations
from .constitution import constitute
from .principles import initial_principles, Invariance
from .experience import experience_decision
from .values import orientation_decision
from .abilities import ability_decision

MODULE = __name__ if __name__ != "__main__" else "experiments.campaign_002.campaign"
SHIFTS = ((0, 1), (0, -1))
FAMILIES = ("tree", "knn", "forest", "mlp", "cnn", "ensemble")
FEATURES = FAMILIES + ("volume_fraction", "translation", "edges", "model_size")


@dataclass(frozen=True)
class Trial:
    kind: str
    n: int
    augmented: bool = False
    mode: str = "pixels"
    size: int = 0

    def __post_init__(self):
        if self.kind not in FAMILIES or self.mode not in ("pixels", "edges", "combined"):
            raise ValueError("Unsupported trial")
        if type(self.n) is not int or (self.kind != "ensemble" and (self.n < 10 or self.n % 10)):
            raise ValueError("Balanced positive training size required")
        if (self.kind == "ensemble") != (self.n == 0):
            raise ValueError("An inference ensemble does not train on new observations")


@dataclass(frozen=True)
class Plan:
    sizes: tuple = (1000, 3000, 5000)
    kinds: tuple = ("tree", "knn", "forest", "mlp", "cnn")
    seed: int = 0
    cycles: int = 12
    experience_minimum: int = 3
    epochs: int = 5
    accuracy_threshold: float | None = None
    robustness_threshold: float | None = None
    ability_minimum: int = 2

    def __post_init__(self):
        if not self.sizes or sorted(set(self.sizes)) != list(self.sizes) or any(
                type(n) is not int or n < 10 or n > 59000 or n % 10 for n in self.sizes):
            raise ValueError("Distinct increasing balanced training sizes required")
        if not self.kinds or len(set(self.kinds)) != len(self.kinds) or not set(self.kinds) <= set(FAMILIES[:-1]):
            raise ValueError("Explicit native model families required")
        if self.cycles < 2 or self.experience_minimum < 2 or self.epochs < 1:
            raise ValueError("Positive bounded exploration and experience warmup required")
        if (self.accuracy_threshold is None) != (self.robustness_threshold is None):
            raise ValueError("Supply both exploratory ability thresholds or neither")
        if ({"mlp", "cnn"} & set(self.kinds)) and importlib.util.find_spec("torch") is None:
            raise RuntimeError("PyTorch required by selected model families; use --kinds tree knn forest for a CPU probe")

    def candidates(self):
        # Deterministic catalogue, not a ranking. Same options for B and C.
        sizes = {"tree": 10, "knn": 3, "forest": 30, "mlp": 64, "cnn": 16}
        return tuple(Trial(k, n, aug, mode, sizes[k])
                     for n in self.sizes for aug in (False, True)
                     for mode in ("pixels", "edges") for k in self.kinds)


@dataclass(frozen=True)
class TrainingSlice:
    ids: tuple
    fingerprint: str


def ref(name):
    return OperationRef(MODULE, name)


def _settings(request):
    return {**(request.practice.configuration or {}), **request.configuration}


def _trial_key(trial):
    return (trial.kind, trial.n, trial.augmented, trial.mode, trial.size)


def situation(trial, max_size):
    # Explicit numerical representation for internal learning, not TL anatomy.
    return tuple(float(trial.kind == k) for k in FAMILIES) + (
        trial.n / max_size, float(trial.augmented), float(trial.mode == "edges"),
        trial.size / 64.0)


def bind_training(obj, data, config):
    if not isinstance(obj, Message) or not isinstance(obj.content, TrainingSlice):
        raise TypeError("Training-slice Message required")
    if obj.content.fingerprint != config["fingerprint"]:
        raise ValueError("Different dataset revision")
    if len(obj.content.ids) != config["trial"].n:
        raise ValueError("Message size does not match realization")
    return {"training_ids": obj.content.ids}


def bind_translation(obj, data, config):
    if (not isinstance(obj, Principle) or not isinstance(obj.knowledge, Invariance)
            or obj.knowledge.family != "translation"):
        raise TypeError("Translation Principle required")
    return {"translation_principle": obj} if config["trial"].augmented else None


def native_model(trial, seed, epochs):
    c = ModelConfig(kind=trial.kind, seed=seed, epochs=epochs)
    if trial.kind == "tree":
        c = replace(c, depth=trial.size)
    elif trial.kind == "knn":
        c = replace(c, k=trial.size)
    elif trial.kind == "forest":
        c = replace(c, trees=trial.size, depth=20)
    elif trial.kind == "mlp":
        c = replace(c, hidden=(trial.size,))
    elif trial.kind == "cnn":
        c = replace(c, filters=(8, trial.size))
    return Catalog.create(c, Preprocessing(mode=trial.mode))


def _report(config):
    return ExperimentReport(Path(config["output"])/"ledger.json", ResourceBudget(**config["budget"]))


def practice_operation(data, config):
    """Run actual native fit or composition and fixed validation, never final test."""
    trial = config["trial"]
    start_cost = _report(config).state["cpu_seconds"]
    ops = MeasuredOperations(config["root"], config["output"], ResourceBudget(**config["budget"]))
    if ops.repository.manifest["prepared_sha256"] != config["fingerprint"]:
        raise ValueError("Data revision changed")
    name = "model_" + uuid4().hex + ".pkl"
    supports, counts, used = (), {}, []
    original_ids = ()
    if trial.kind == "ensemble":
        supports = tuple(config["model_files"])
        if len(supports) < 2 or len(set(supports)) != len(supports):
            raise ValueError("Distinct local productions required")
        models = [ops.load_model(n, trusted=True) for n in supports]
        model = ops.compose(models)
        n = 0
        original_ids = tuple(config["support_original_ids"])
    else:
        ids = config.get("training_ids")
        if ids is None or len(ids) != trial.n or len(set(ids)) != trial.n:
            raise ValueError("Distinct transmitted training observations required")
        n = len(ids)
        original_ids = tuple(map(int, ids))
        model = native_model(trial, config["seed"], config["epochs"])
        if trial.augmented:
            principle = config["translation_principle"]
            counts = ops.fit_admitted(model, ids, principle, SHIFTS,
                                      provenance=name + ".derivations.jsonl")
            used.append(principle.id)
        else:
            ops.fit(model, ids)
        used.extend(o.id for o in config.get("tl_associated_contents", ())
                    if isinstance(o, Message) and isinstance(o.content, TrainingSlice)
                    and tuple(ids) == o.content.ids)
    metrics = ops.evaluate_admitted(model, SHIFTS)
    if metrics["robustness"] is None:
        raise ValueError("Comparable admitted validation shifts unavailable")
    ops.save_model(model, name)
    return {"trial": asdict(trial), "metrics": metrics, "model_file": name,
            "supports": supports, "derivations": counts,
            "situation": situation(trial, config["max_size"]),
            "cpu_seconds": ops.report.state["cpu_seconds"] - start_cost,
            "unique_originals": n, "original_ids": original_ids, "tl_used_objects": tuple(used)}


@dataclass(frozen=True)
class Evaluate:
    output: str
    budget: ResourceBudget

    def __call__(self, result):
        report = ExperimentReport(Path(self.output)/"ledger.json", self.budget)
        with report.operation("TL examination"):
            out = result.output
            return {"partition": "validation", "activity_id": result.instance_id,
                    "trial": out["trial"], "model_file": out["model_file"],
                    "supports": out["supports"], "situation": out["situation"],
                    "accuracy": out["metrics"]["accuracy"],
                    "f1_macro": out["metrics"]["f1_macro"],
                    "robustness": out["metrics"]["robustness"],
                    "transformed_validation": out["metrics"]["transformed_validation"],
                    "cpu_seconds": out["cpu_seconds"],
                    "unique_originals": out["unique_originals"],
                    "original_ids": out["original_ids"]}


def validation_history(system, actor):
    return tuple(e["observation"] for e in system.observations_for(actor_id=actor)
                 if isinstance(e["observation"], dict)
                 and e["observation"].get("partition") == "validation"
                 and "trial" in e["observation"])


def _rank(records):
    return sorted(records, key=lambda r: (-r["accuracy"], -r["f1_macro"],
                                          r["cpu_seconds"], r["activity_id"]))


def composition_examination(records):
    """Compare full composition against removal of one of its two constituents."""
    by_file = {r["model_file"]: r for r in records}
    return [{"composition":r["model_file"], "accuracy":r["accuracy"],
             "constituents":[{"model_file":p, "accuracy":by_file[p]["accuracy"],
                              "f1_macro":by_file[p]["f1_macro"]} for p in r["supports"]],
             "difference_vs_best_individual":r["accuracy"]-max(by_file[p]["accuracy"] for p in r["supports"])}
            for r in records if r["trial"]["kind"] == "ensemble"]


def _bind_request(system, request, trial, *, supports=(), support_original_ids=()):
    config = dict(request.configuration, trial=trial, model_files=tuple(supports),
                  support_original_ids=tuple(support_original_ids))
    ids, bindings = [], []
    if trial.kind != "ensemble":
        messages = [m for m in system.objects_for(request.disciple_id, Message)
                    if isinstance(m.content, TrainingSlice) and len(m.content.ids) == trial.n]
        if len(messages) != 1:
            raise ValueError("Exactly one matching transmitted Message required")
        ids.append(messages[0].id)
        bindings.append(ObjectBinding(ids[-1], ref("bind_training")))
        if trial.augmented:
            principles = [p for p in system.objects_for(request.disciple_id, Principle)
                          if isinstance(p.knowledge, Invariance) and p.knowledge.family == "translation"]
            if len(principles) != 1:
                raise ValueError("Exactly one applicable Principle required")
            ids.append(principles[0].id)
            bindings.append(ObjectBinding(ids[-1], ref("bind_translation")))
    return replace(request, configuration=config, object_ids=tuple(ids), bindings=tuple(bindings))


@dataclass(frozen=True)
class Encode:
    max_size: int
    def __call__(self, request):
        return situation(_settings(request)["trial"], self.max_size)


def candidate_trials(plan, trained):
    tried = {_trial_key(Trial(**r["trial"])) for r in trained}
    trials = [t for t in plan.candidates() if _trial_key(t) not in tried]
    families = {r["trial"]["kind"] for r in trained}
    trials.sort(key=lambda t: t.kind in families)
    if len(trained) == 1:
        initial = Trial(**trained[0]["trial"])
        paired = replace(initial, augmented=not initial.augmented)
        trials.sort(key=lambda t: t != paired)
    return trials


@dataclass(frozen=True)
class Propose:
    plan: Plan

    def __call__(self, system, request, result, examination):
        records = validation_history(system, request.disciple_id)
        trained = [r for r in records if r["trial"]["kind"] != "ensemble"]
        if len(records) >= self.plan.cycles:
            return ()
        # Do not extrapolate a training consequence model to a composition.
        if len(records) == self.plan.cycles - 1 and len(trained) >= 2:
            return ()
        trials = candidate_trials(self.plan, trained)
        if not trials:
            return ()
        # Guidance may prioritize a paired perturbation during exploration;
        # the actual decision still belongs to the local policy.
        notes = [m for m in system.objects_for(request.disciple_id, Message)
                 if isinstance(m.content, dict) and m.source == result.instance_id
                 and m.content.get("observation") == "translation sensitivity"]
        if notes and len(records) < self.plan.experience_minimum:
            trials.sort(key=lambda t: not t.augmented)
            system.record_observation(result, {"guidance_consulted": notes[-1].id})
        options = tuple(_bind_request(system, request, t) for t in trials)
        if len(records) >= self.plan.experience_minimum:
            learned = [v for v in system.objects_for(request.disciple_id, Value)
                       if getattr(v.orientation, "context", None) == _settings(request)["context"]]
            if learned:
                encode = Encode(self.plan.sizes[-1])
                permitted = set(undominated(tuple(encode(o) for o in options), (learned[-1],)))
                options = tuple(o for o in options if encode(o) in permitted)
                system.record_observation(result, {"orientation_guidance": learned[-1].id,
                                                    "remaining_options": len(options)})
        return options


@dataclass(frozen=True)
class MasterGuidance:
    """Offer a contextual correction, without imposing a preferred model."""
    def __call__(self, result, exam):
        if exam is None:
            return Intervention(stop=True)
        if (exam["trial"]["kind"] != "ensemble" and not exam["trial"]["augmented"]
                and exam["robustness"] < exam["accuracy"]):
            return Intervention(contents=(Message(
                {"observation": "translation sensitivity",
                 "clean": exam["accuracy"], "transformed": exam["robustness"]},
                source=exam["activity_id"]),))
        return Intervention()


@dataclass(frozen=True)
class Decide:
    plan: Plan
    output: str
    budget: ResourceBudget
    context: str

    def __call__(self, system, request, result, exam):
        ledger = ExperimentReport(Path(self.output)/"ledger.json", self.budget)
        with ledger.operation("TL internal learning and decision"):
            if exam["trial"]["kind"] == "ensemble":
                # Marginal composition cost is not comparable to model training.
                return None
            propose, encode = Propose(self.plan), Encode(self.plan.sizes[-1])
            # Orientation development uses observed dominance, not a pre-set
            # set of preference coefficients. Experience learns consequences.
            policy = experience_decision(context=self.context, features=FEATURES,
                propose=propose, encode=encode, minimum=self.plan.experience_minimum,
                cpu_limit=self.budget.cpu_seconds, originals_limit=self.plan.sizes[-1])
            policy = orientation_decision(policy, features=FEATURES, context=self.context,
                                          regularization=1.0, max_history=self.plan.cycles)
            if self.plan.accuracy_threshold is not None:
                policy = ability_decision(context=self.context,
                    accuracy_threshold=self.plan.accuracy_threshold,
                    robustness_threshold=self.plan.robustness_threshold,
                    minimum=self.plan.ability_minimum, next_decision=policy)
            choice = policy(system, request, result, exam)
            # A composition of trained local models is a different operation
            # category. Its actual feasibility is established by the artifacts,
            # not by the fit-only consequence estimator.
            records = validation_history(system, request.disciple_id)
            trained = [r for r in records if r["trial"]["kind"] != "ensemble"]
            if len(records) == self.plan.cycles - 1 and len(trained) >= 2:
                best = _rank(trained)[:2]
                choice = _bind_request(system, request, Trial("ensemble", 0),
                    supports=tuple(r["model_file"] for r in best),
                    support_original_ids=tuple(sorted(set(best[0]["original_ids"]) | set(best[1]["original_ids"]))))
            if choice is None:
                return None
            trial = _settings(choice)["trial"]
            # Revise only the selected realization; do not register hypothetical candidates.
            revised = revise_request(system, choice, changes={"configuration": {"trial": trial}},
                                     configuration={"trial": trial})
            return revised


def prepare_tl(root, output, plan=None, budget=None, *, constitution=None):
    """Prepare independent work for the constituted system, without training.

    An existing constitution must use the same measured output ledger.
    Call once at a safe point, before any activities.
    """
    root, output = Path(root).resolve(), Path(output).resolve()
    if output == root or output in root.parents or (root/"conventional_s01") in (output, *output.parents):
        raise ValueError("Use a separate TL output directory")
    plan, budget = plan or Plan(), budget or ResourceBudget()
    if constitution is None:
        output.mkdir(parents=True, exist_ok=False)
    elif (output/"session"/"checkpoint.bin").exists():
        raise ValueError("Existing session: resume instead")
    ops = MeasuredOperations(root, output, budget)
    fingerprint = ops.repository.manifest["prepared_sha256"]
    if constitution is None:
        constitution = constitute(ops, names=("D1","D2","D3"),
                                  initial_size=plan.sizes[0], seed=plan.seed)
    system, master = constitution.system, constitution.master
    with ops.report.operation("TL initial transmission and work preparation"):
        messages = []
        for n in plan.sizes:
            ids = tuple(map(int, ops.repository.subset(n, plan.seed)))
            ops.report.selection(ops.repository.training_pool_size, len(ids))
            message = Message(TrainingSlice(ids, fingerprint), source="Fashion-MNIST training split")
            system.add_object(message)
            system.associate(master.id, message.id)
            messages.append(message)
        practice = Practice(operations=ref("practice_operation"))
        system.add_object(practice)
        system.associate(master.id, practice.id)
        context = "campaign-002:" + fingerprint + ":validation-shifts-v1"
        cfg = {"root": str(root), "output": str(output), "budget": asdict(budget),
               "fingerprint": fingerprint, "seed": plan.seed, "epochs": plan.epochs,
               "max_size": plan.sizes[-1], "context": context}
        works = []
        for i, disciple in enumerate(constitution.disciples):
            trial = plan.candidates()[i % len(plan.candidates())]
            req = PracticeRequest(practice, disciple.id, PracticalFramework(), configuration=dict(cfg))
            req = guide(system, master, req, Intervention(
                contents=tuple(constitution.messages) + tuple(messages) + tuple(constitution.principles),
                proposed_practice=practice))
            req = _bind_request(system, req, trial)
            req = revise_request(system, req, changes={"configuration": {"trial": trial}})
            works.append(Work(req, plan.cycles, master=master, evaluate=Evaluate(str(output), budget),
                         regulate=MasterGuidance(), decide=Decide(plan, str(output), budget, context)))
        session = Session(output/"session", system, tuple(works), Resources())
    session.save()
    (output/"plan.json").write_text(json.dumps({"plan": asdict(plan), "budget": asdict(budget),
                                             "fingerprint": fingerprint}, indent=2))
    return session


def _initialize(root, output, plan, budget):
    return prepare_tl(root, output, plan, budget)


def run_tl(root, output, plan=None, budget=None, *, max_runs=None, resume=False):
    """New run or authorized trusted continuation. Default never evaluates test."""
    root, output = Path(root).resolve(), Path(output).resolve()
    if output == root or output in root.parents or (root/"conventional_s01") in (output, *output.parents):
        raise ValueError("Use a separate TL output directory")
    if max_runs is not None and max_runs < 1:
        raise ValueError("Positive run limit required")
    t0, c0 = perf_counter(), process_time()
    if resume:
        if plan is not None or budget is not None:
            raise ValueError("Resume with the persisted plan and budget")
        session = Session.load(output/"session", trusted=True)
        settings = json.loads((output/"plan.json").read_text())
        budget = ResourceBudget(**settings["budget"])
        if session.pending and Path(_settings(session.pending[0].next_instance)["root"]) != root:
            raise ValueError("Dataset root changed; explicit migration required")
    else:
        plan, budget = plan or Plan(), budget or ResourceBudget()
        session = _initialize(root, output, plan, budget)
    reports = session.run(max_runs=max_runs, max_workers=1)
    # Selection only over measured validation, including an individual fallback.
    actors = tuple(a for a in session.system.actors if isinstance(a, Disciple))
    checked = tuple(dict(record, disciple_id=actor.id) for actor in actors
                    for record in validation_history(session.system, actor.id))
    selected = _rank(checked)[0] if checked else None
    if selected is not None:
        session.set_solution(selected["model_file"], note="Best observed validation accuracy, macro F1, CPU tie-break; not final scientific qualification")
        session.save()
    ledger = ExperimentReport(output/"ledger.json", budget)
    ledger.storage(output)
    last_errors = session.sessions[-1]["errors"] if session.sessions else ()
    result = {"status": "pending" if session.pending else ("stopped_with_error" if last_errors else "finished"),
              "test_evaluated": False, "selected": selected, "activities": checked,
              "composition_examination": composition_examination(checked),
              "objects": {kind.__name__: sum(len(session.system.objects_for(actor.id, kind)) for actor in actors)
                          for kind in (Message, Principle, Value, Virtue, Capacity, Competence, LivedExperience, Practice)},
              "unique_training_originals": len(ledger.state["original_ids"]),
              "practice_lineages": [practice_lineage(session.system, p)
                                    for actor in actors for p in session.system.objects_for(actor.id, Practice)],
              "ledger": {k: v for k,v in ledger.state.items() if k not in ("events", "original_ids")},
              "invocation_wall_seconds": perf_counter()-t0, "invocation_cpu_seconds": process_time()-c0,
              "session": session.report()}
    (output/"summary.json").write_text(json.dumps(result, indent=2))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--sizes", type=int, nargs="+", default=[1000,3000,5000])
    parser.add_argument("--kinds", nargs="+", default=list(FAMILIES[:5]))
    parser.add_argument("--cycles", type=int, default=12)
    parser.add_argument("--seed", type=int, default=0)
    parser.add_argument("--max-runs", type=int)
    parser.add_argument("--resume", action="store_true")
    parser.add_argument("--accuracy-threshold", type=float)
    parser.add_argument("--robustness-threshold", type=float)
    args = parser.parse_args()
    plan = None if args.resume else Plan(tuple(args.sizes), tuple(args.kinds), args.seed, args.cycles,
                  accuracy_threshold=args.accuracy_threshold, robustness_threshold=args.robustness_threshold)
    result = run_tl(args.root, args.output, plan, max_runs=args.max_runs, resume=args.resume)
    print(json.dumps({k: result[k] for k in ("status","selected","objects","ledger")}, indent=2))
    if result["status"] == "stopped_with_error":
        raise SystemExit(1)


if __name__ == "__main__":
    # Import under canonical name so checkpoints work in another process.
    from experiments.campaign_002.campaign import main as canonical_main
    canonical_main()
