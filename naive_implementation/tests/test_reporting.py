import json
from tl_experimental import Disciple, Mission, Problem, TLSystem, Session
from tl_experimental.reporting import snapshot, export_report, select_results, summarize_results


def test_reporting_exports(tmp_path):
    d = Disciple("D")
    session = Session(tmp_path / "session", TLSystem(Mission("E"), Problem("P"), disciples=[d]))
    report = snapshot(session)
    assert report["participants"][0]["id"] == d.id
    assert report["events"]
    assert select_results(report, disciple=d.id) == []
    assert summarize_results([])["statuses"] == {}
    root = export_report(report, tmp_path / "report")
    assert json.loads((root / "report.json").read_text()) == report
    assert d.id in (root / "participants.csv").read_text()
