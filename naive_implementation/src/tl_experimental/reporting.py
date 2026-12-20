"""Read-only experimental reporting at safe points; no inferred scientific scores."""
import csv
import json
from pathlib import Path
from collections import Counter


def snapshot(session):
    if session._running:
        raise RuntimeError("Report at a realization boundary or inspect a saved checkpoint")
    system = session.system
    report = session.report()
    report["objects"] = [{"id": o.id, "kind": type(o).__name__} for o in system.objects]
    report["associations"] = [{"actor": a.actor_id, "object": a.object_id}
                              for a in system.associations]
    report["relations"] = [{"source": r.source_id, "target": t}
                           for r in system.relations for t in r.target_ids]
    report["events"] = [{"operation": e.operation, "subjects": list(e.subjects),
                         "timestamp": e.timestamp} for e in system.history]
    report["observations"] = [
        {k: v for k, v in o.items() if k != "observation"} |
        {"payload_type": type(o["observation"]).__name__}
        for o in system.observations]
    report["contributions"] = [
        {"reference": a.id, "authors": list(a.authors), "activity": a.activity,
         "integrated": a.id in session.tradition.integrated}
        for a in session.tradition.corpus]
    report["heritage_uses"] = list(session.tradition.uses)
    return report


def select_results(report, *, disciple=None, practice=None, session_id=None):
    return [r for r in report["results"]
            if (disciple is None or r["disciple"] == disciple)
            and (practice is None or r["practice"] == practice)
            and (session_id is None or r["session_id"] == session_id)]


def summarize_results(results):
    rows = list(results)
    return {"statuses": dict(Counter(r["status"] for r in rows)),
            "wall_seconds_sum": sum(r["wall_seconds"] for r in rows),
            "thread_cpu_seconds_sum": sum(r["cpu_seconds"] for r in rows)}


def export_report(report, directory):
    root = Path(directory)
    root.mkdir(parents=True, exist_ok=True)
    (root / "report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2,
                                                 allow_nan=False), encoding="utf-8")
    for name in ("participants", "objects", "associations", "relations", "events",
                 "observations", "contributions", "heritage_uses", "results", "sessions"):
        rows = report.get(name, [])
        fields = sorted({key for row in rows for key in row})
        with (root / (name + ".csv")).open("w", newline="", encoding="utf-8") as stream:
            if fields:
                writer = csv.DictWriter(stream, fieldnames=fields)
                writer.writeheader()
                writer.writerows({k: json.dumps(v, ensure_ascii=False) if isinstance(v, (dict, list, tuple))
                                  else v for k, v in row.items()} for row in rows)
    return root
