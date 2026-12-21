"""Read-only experimental reporting at safe points; no inferred scientific scores."""
import csv
import json
import os
import tempfile
from pathlib import Path
from collections import Counter


def _observation_payload(value):
    """Export JSON-compatible observations without coercing opaque scientific values."""
    try:
        return {"payload_available": True, "observation": json.loads(
            json.dumps(value, ensure_ascii=False, allow_nan=False))}
    except (TypeError, ValueError, OverflowError):
        return {"payload_available": False}


def snapshot(session):
    if session.running:
        raise RuntimeError("Report at a realization boundary or inspect a saved checkpoint")
    system = session.system
    report = session.report()
    report["journal_error"] = system.journal_error
    report["objects"] = [{"id": o.id, "kind": type(o).__name__} for o in system.objects]
    report["associations"] = [{"actor": a.actor_id, "object": a.object_id}
                              for a in system.associations]
    report["retired_associations"] = [
        {"actor": identifier, "object": a.object_id}
        for identifier in getattr(system, "_retired_actors", {})
        for a in system.historical_associations(identifier)]
    report["relations"] = [{"source": r.source_id, "target": t}
                           for r in system.relations for t in r.target_ids]
    report["events"] = [{"operation": e.operation, "subjects": list(e.subjects),
                         "timestamp": e.timestamp} for e in system.history]
    report["observations"] = [
        {k: v for k, v in o.items() if k != "observation"} |
        {"payload_type": type(o["observation"]).__name__} |
        _observation_payload(o["observation"])
        for o in system.observations]
    report["contributions"] = [
        {"reference": a.id, "authors": list(a.authors), "activity": a.activity,
         "integrated": a.id in session.tradition.integrated,
         "integration_scopes": list(session.tradition.integration_scopes(a.id))}
        for a in session.tradition.corpus]
    report["contributions"].extend(session.tradition.object_contributions)
    report["community_participations"] = [{"community": key, "participants": list(members)}
                                           for key, members in system.community_participants.items()]
    report["collaborations"] = [
        {k: list(v) if isinstance(v, tuple) else v for k, v in record.items()}
        for record in system.collaborations]
    report["heritage_examinations"] = [
        {"reference": ref, "scope": record.get("scope"), **record}
        for ref, records in session.tradition.examinations.items() for record in records]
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
    payload = json.dumps(report, ensure_ascii=False, indent=2, allow_nan=False)
    fd, temporary = tempfile.mkstemp(dir=root)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as stream:
            stream.write(payload)
        os.replace(temporary, root / "report.json")
    finally:
        Path(temporary).unlink(missing_ok=True)
    for name in ("participants", "objects", "associations", "retired_associations", "relations", "events",
                 "observations", "contributions", "heritage_examinations", "heritage_uses", "community_participations",
                 "collaborations", "results", "sessions"):
        rows = report.get(name, [])
        fields = sorted({key for row in rows for key in row})
        with (root / (name + ".csv")).open("w", newline="", encoding="utf-8") as stream:
            if fields:
                writer = csv.DictWriter(stream, fieldnames=fields)
                writer.writeheader()
                writer.writerows({k: json.dumps(v, ensure_ascii=False) if isinstance(v, (dict, list, tuple))
                                  else v for k, v in row.items()} for row in rows)
    return root


def compare_reports(reports, metric):
    """Keep individual measurements and experiment labels; no pooled scientific verdict."""
    return [{"experiment": label, "system": report["system_id"],
             "activity": row["id"], "disciple": row["disciple"],
             "practice": row["practice"], "value": row["metrics"][metric]}
            for label, report in reports.items() for row in report["results"]
            if row["status"] == "completed" and metric in row["metrics"]]

