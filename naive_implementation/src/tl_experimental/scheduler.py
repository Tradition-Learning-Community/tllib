"""Bounded local cycles using existing operation adapters and explicit policies."""
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from dataclasses import dataclass, field
import traceback
from .execution import realize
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


def run_works(system, works, resources, budget, *, max_workers=2, executor_factory=ThreadPoolExecutor, pause=None,
              on_completed=None):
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
    reports = [WorkReport(i) for i in ids]
    instances = [w.instance for w in works]
    pending = {}
    with executor_factory(max_workers=max_workers) as pool:
        def submit(i):
            report, work = reports[i], works[i]
            report.next_instance = instances[i]
            report.remaining_cycles = work.cycles - len(report.results)
            if pause is not None and pause.is_set():
                return
            try:
                if work.select:
                    instances[i] = work.select(system, instances[i], report)
                report.next_instance = instances[i]
                local_resources = resources if work.resources is None else work.resources
                pending[pool.submit(realize, system, instances[i], local_resources, budget)] = i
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
                reports.append(WorkReport(actor_id))
                submit(len(works) - 1)

        for i in range(len(works)):
            submit(i)
        while pending:
            done, _ = wait(pending, return_when=FIRST_COMPLETED)
            for future in done:
                i = pending.pop(future)
                w, report = works[i], reports[i]
                try:
                    result = future.result()
                    report.results.append(result)
                    report.remaining_cycles = 0
                    report.next_instance = None
                    if result.status != "completed":
                        report.error = result.error
                        report.error_type = result.error_type
                        report.traceback = result.traceback
                        # Explicit regulation may recover from native learning failures.
                        intervention = w.regulate(result, None) if w.regulate else Intervention(stop=True)
                        if not isinstance(intervention, Intervention):
                            raise TypeError("Regulation must return Intervention")
                        if intervention.contents or intervention.changes:
                            instances[i] = guide(system, w.master, instances[i], intervention)
                            if not intervention.stop and len(report.results) < w.cycles:
                                submit(i)
                        continue
                    examination = w.evaluate(result) if w.evaluate else None
                    report.examinations.append(examination)
                    if w.evaluate:
                        system._record("work_examined", result.instance_id)
                    intervention = w.regulate(result, examination) if w.regulate else Intervention()
                    if not isinstance(intervention, Intervention):
                        raise TypeError("Regulation must return Intervention")
                    if intervention.contents or intervention.changes:
                        instances[i] = guide(system, w.master, instances[i], intervention)
                    else:
                        from .execution import PracticeInstance
                        old = instances[i]
                        instances[i] = PracticeInstance(old.practice, old.disciple_id, old.framework, old.configuration)
                    if on_completed is not None:
                        add_works(on_completed(system, result, report))
                    if not intervention.stop and len(report.results) < w.cycles:
                        submit(i)
                except Exception as exc:
                    report.error = f"{type(exc).__name__}: {exc}"
                    report.error_type = f"{type(exc).__module__}.{type(exc).__qualname__}"
                    report.traceback = traceback.format_exc()
                    system._record("work_failed", report.disciple_id)
    return reports
