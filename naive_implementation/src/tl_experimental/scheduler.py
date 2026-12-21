"""Bounded local cycles using existing operation adapters and explicit policies."""
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from dataclasses import dataclass, field, replace
from uuid import uuid4
import traceback
from .execution import realize, observe_result
from .resources import BudgetExhausted
from .guidance import guide, Intervention


@dataclass(frozen=True)
class Work:
    instance: object
    cycles: int
    master: object = None
    evaluate: object = None
    regulate: object = None
    select: object = None
    resources: object = None
    decide: object = None
    failure_decision: object = None


@dataclass
class WorkReport:
    disciple_id: str
    results: list = field(default_factory=list)
    examinations: list = field(default_factory=list)
    error: str | None = None
    error_type: str | None = None
    traceback: str | None = None
    next_instance: object = None
    remaining_cycles: int = 0
    work: Work | None = None
    prepared: bool = False
    stop_reason: str | None = None


class _PauseRequested(RuntimeError):
    pass


def _realize_if_running(system, instance, resources, budget, pause):
    if pause is not None and pause.is_set():
        raise _PauseRequested()
    return realize(system, instance, resources, budget)


def run_works(system, works, resources, budget, *, max_workers=2, executor_factory=ThreadPoolExecutor, pause=None,
              on_completed=None, resume_reports=None):
    """Schedule local cycles; a coordinator policy may return newly recruited works.

    Per-work resources are optional. Newly offered works share the same budget
    and existing bounded executor; no global generation barrier is introduced.
    """
    works = list(works)
    if max_workers < 1 or any(w.cycles < 1 for w in works):
        raise ValueError("Positive worker and cycle counts required")
    ids = [w.instance.disciple_id for w in works]
    if len(set(ids)) != len(ids):
        raise ValueError("One active work per Disciple in this scheduler")
    known_ids = set(ids)
    prior = resume_reports or {}
    if not set(prior) <= known_ids:
        raise ValueError("Unknown resumed work")
    reports = []
    instances = []
    for work, actor_id in zip(works, ids):
        report = prior.get(actor_id)
        if report is None:
            report = WorkReport(actor_id, work=work)
        elif (report.work is not work or report.error is not None or report.next_instance is None
              or report.remaining_cycles != work.cycles - len(report.results)
              or report.remaining_cycles < 1):
            raise ValueError("Expected a pending report for this work")
        reports.append(report)
        instances.append(report.next_instance or work.instance)
    pending = {}
    with executor_factory(max_workers=max_workers) as pool:
        def submit(i):
            report, work = reports[i], works[i]
            report.next_instance = instances[i]
            report.remaining_cycles = work.cycles - len(report.results)
            report.stop_reason = None
            if pause is not None and pause.is_set():
                report.stop_reason = "paused"
                return
            try:
                if not report.prepared:
                    if work.select:
                        instances[i] = work.select(system, instances[i], report)
                        system._record("local_selection", report.disciple_id, instances[i].id)
                    if instances[i].disciple_id != report.disciple_id:
                        raise ValueError("Selection cannot change the Disciple")
                    report.prepared = True
                report.next_instance = instances[i]
                local_resources = resources if work.resources is None else work.resources
                pending[pool.submit(_realize_if_running, system, instances[i], local_resources,
                                    budget, pause)] = i
            except Exception as exc:
                report.error = str(exc)
                report.error_type = f'{type(exc).__module__}.{type(exc).__qualname__}'
                report.traceback = traceback.format_exc()
        def add_works(new_works):
            new_works = tuple(new_works or ())
            new_ids = [w.instance.disciple_id for w in new_works]
            if (any(w.cycles < 1 for w in new_works) or len(set(new_ids)) != len(new_ids)
                    or known_ids.intersection(new_ids)):
                raise ValueError("Distinct new Disciples and positive cycles required")
            for work, actor_id in zip(new_works, new_ids):
                known_ids.add(actor_id)
                works.append(work)
                instances.append(work.instance)
                reports.append(WorkReport(actor_id, work=work))
                submit(len(works) - 1)

        for i in range(len(works)):
            submit(i)
        while pending:
            done, _ = wait(pending, return_when=FIRST_COMPLETED)
            for future in done:
                i = pending.pop(future)
                w, report = works[i], reports[i]
                try:
                    try:
                        result = future.result()
                    except (BudgetExhausted, _PauseRequested) as exc:
                        report.stop_reason = "budget" if isinstance(exc, BudgetExhausted) else "paused"
                        # No operation began. Retain the prepared next instance.
                        continue
                    report.results.append(result)
                    report.prepared = False
                    report.remaining_cycles = 0
                    report.next_instance = None
                    if result.status != "completed":
                        report.error = result.error
                        report.error_type = result.error_type
                        report.traceback = result.traceback
                        report.examinations.append(None)
                        # The Master may regulate, and the Disciple may retain
                        # a negative lesson and choose a different next request.
                        intervention = w.regulate(result, None) if w.regulate else Intervention()
                        if not isinstance(intervention, Intervention):
                            raise TypeError("Regulation must return Intervention")
                        changed = bool(intervention.contents or intervention.changes
                                       or intervention.proposed_practice is not None)
                        if changed:
                            instances[i] = guide(system, w.master, instances[i], intervention)
                        choice = None
                        if w.failure_decision is not None:
                            choice = w.failure_decision(system, instances[i], result)
                            if choice is not None:
                                from .execution import PracticeRequest
                                if not isinstance(choice, PracticeRequest) or choice.disciple_id != report.disciple_id:
                                    raise ValueError("Failure decision must retain the Disciple")
                                instances[i] = replace(choice, id=str(uuid4()))
                                system._record("disciple_recovery_selected", report.disciple_id,
                                               result.instance_id, instances[i].practice.id)
                        if (changed or choice is not None) and not intervention.stop and len(report.results) < w.cycles:
                            report.error = report.error_type = report.traceback = None
                            submit(i)
                        continue
                    report.error = report.error_type = report.traceback = None
                    examination = observe_result(system, result, w.evaluate) if w.evaluate else None
                    report.examinations.append(examination)
                    if w.evaluate:
                        system._record("work_examined", result.instance_id)
                    intervention = w.regulate(result, examination) if w.regulate else Intervention()
                    if not isinstance(intervention, Intervention):
                        raise TypeError("Regulation must return Intervention")
                    if w.regulate:
                        system._record("regulation_proposed", result.instance_id)
                    if intervention.contents or intervention.changes or intervention.proposed_practice is not None:
                        instances[i] = guide(system, w.master, instances[i], intervention)
                    else:
                        old = instances[i]
                        instances[i] = replace(old, id=str(uuid4()))
                    if w.regulate and (intervention.contents or intervention.changes
                                       or intervention.proposed_practice is not None):
                        system._record("regulation_applied", result.instance_id, instances[i].id)
                    stop = intervention.stop
                    if w.decide is not None:
                        # A local policy can decide the next request or stop.
                        # It receives the observation and the proposed next context.
                        choice = w.decide(system, instances[i], result, examination)
                        if choice is None:
                            stop = True
                            system._record("disciple_stop_requested", report.disciple_id, result.instance_id)
                        else:
                            from .execution import PracticeRequest
                            if not isinstance(choice, PracticeRequest) or choice.disciple_id != report.disciple_id:
                                raise ValueError("Local decision must retain the Disciple")
                            instances[i] = replace(choice, id=str(uuid4()))
                            system._record("disciple_next_selected", report.disciple_id, result.instance_id,
                                           instances[i].practice.id)
                    if stop:
                        report.stop_reason = "regulation" if intervention.stop else "local_decision"
                        if intervention.stop:
                            system._record("regulation_stop_requested", result.instance_id)
                    if on_completed is not None:
                        add_works(on_completed(system, result, report))
                    if not stop and len(report.results) < w.cycles:
                        submit(i)
                except Exception as exc:
                    report.error = f"{type(exc).__name__}: {exc}"
                    report.error_type = f"{type(exc).__module__}.{type(exc).__qualname__}"
                    report.traceback = traceback.format_exc()
                    system._record("work_failed", report.disciple_id)
    return reports
