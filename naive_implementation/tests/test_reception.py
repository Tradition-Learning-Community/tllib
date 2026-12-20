from tl_experimental import Disciple, Mission, Problem, TLSystem, Session
from tl_experimental.reporting import snapshot, _observation_payload


def test_detached_report_and_journal_lifecycle(tmp_path):
    d = Disciple("D")
    system = TLSystem(Mission("E"), Problem("P"), disciples=[d])
    session = Session(tmp_path / "session", system)
    session.records.append({"metrics": {"value": 2}})
    report = session.report()
    report["results"][0]["metrics"]["value"] = 99
    assert session.records[0]["metrics"]["value"] == 2
    journal = tmp_path / "events.jsonl"
    system.observe_to(journal)
    system.stop_observing()
    before = journal.read_bytes()
    system.add_actor(Disciple("Other"))
    assert journal.read_bytes() == before
    assert snapshot(session)["journal_error"] is None


def test_observation_projection():
    assert _observation_payload({"value": 2})["observation"] == {"value": 2}
    assert not _observation_payload(object())["payload_available"]
    assert not _observation_payload(float("nan"))["payload_available"]
