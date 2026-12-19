"""Bounded local cycles using existing operation adapters and explicit policies."""
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from dataclasses import dataclass, field
from .execution import realize
from .guidance import guide, Intervention


@dataclass(frozen=True)
class Work:
    instance: object
    cycles: int
    master: object = None
    evaluate: object = None
    regulate: object = None


@dataclass
class WorkReport:
    disciple_id: str
    results: list = field(default_factory=list)
    examinations: list = field(default_factory=list)
    error: str | None = None


def run_works(system, works, resources, budget, *, max_workers=2):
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
    with ThreadPoolExecutor(max_workers=max_workers) as pool:
        def submit(i):
            pending[pool.submit(realize, system, instances[i], resources, budget)] = i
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
                    if result.status != "completed":
                        report.error = result.error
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
                    system._record("work_failed", report.disciple_id)
    return reports
