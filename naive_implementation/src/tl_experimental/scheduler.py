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


def run_works(system, works, resources, budget, *, max_workers=2, executor_factory=ThreadPoolExecutor, pause=None):
    """Schedule one cycle per work at a time; policy callbacks run on coordinator."""
    works = list(works)
    if max_workers < 1 or any(w.cycles < 1 for w in works):
        raise ValueError("Positive worker and cycle counts required")
    ids = [w.instance.disciple_id for w in works]
    if len(set(ids)) != len(ids):
        raise ValueError("One active work per Disciple in this scheduler")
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
                pending[pool.submit(realize, system, instances[i], resources, budget)] = i
            except Exception as exc:
                report.error = str(exc)
                report.error_type = f'{type(exc).__module__}.{type(exc).__qualname__}'
                report.traceback = traceback.format_exc()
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
                    if not intervention.stop and len(report.results) < w.cycles:
                        submit(i)
                except Exception as exc:
                    report.error = f"{type(exc).__name__}: {exc}"
                    report.error_type = f"{type(exc).__module__}.{type(exc).__qualname__}"
                    report.traceback = traceback.format_exc()
                    system._record("work_failed", report.disciple_id)
    return reports
