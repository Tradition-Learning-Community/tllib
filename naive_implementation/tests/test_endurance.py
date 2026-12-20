import pytest

from examples.endurance import run


@pytest.mark.parametrize("seed,rounds", [(42, 4), (17, 12), (91, 25)])
def test_global_endurance(tmp_path, seed, rounds):
    actual = run(tmp_path / "interrupted", seed=seed, rounds=rounds)
    reference = run(tmp_path / "continuous", seed=seed, rounds=rounds, interrupt=False)
    report = actual["report"]
    assert actual["killed"] != 0
    assert actual["predictions"] == pytest.approx(reference["predictions"], abs=1e-12)
    assert actual["original_training_count"] == 0
    assert actual["synthetic_training_count"] == 20
    assert max(actual["pooled_delta"].values()) < 1e-12
    assert actual["rejected"] == 4
    assert report["totals"]["runs"] == 4 * rounds + 3
    assert report["totals"]["failed"] == 1
    assert report["totals"]["completed"] == 4 * rounds + 2
    assert not report["pending"]
    result_ids = [r["id"] for r in report["results"]]
    started = [e["subjects"][0] for e in report["events"] if e["operation"] == "practice_started"]
    assert len(started) == len(set(started)) == len(result_ids) == len(set(result_ids))
    assert set(started) == set(result_ids)
    assert any(e["operation"] == "session_reconciled" for e in report["events"])
    assert len(report["collaborations"]) == 2
    assert len([r for r in report["contributions"] if r["derived_from"]]) == 2
    assert len(report["heritage_examinations"]) == 11
    assert sum(e["decision"] is None for e in report["heritage_examinations"]) == 1
    assert len(report["heritage_uses"]) == 8
    assert report["totals"]["runs"] == sum(s["cost"]["runs"] for s in report["sessions"])
    assert report["totals"]["cpu_seconds"] == pytest.approx(sum(s["cost"]["cpu_seconds"] for s in report["sessions"]))
    assert report["totals"]["wall_seconds"] == pytest.approx(sum(s["cost"]["wall_seconds"] for s in report["sessions"]))
