"""Local coordinator ownership and optimistic checkpoint revision tests."""
import subprocess
import sys
import time

import pytest

from examples.continuation import create
from tl_experimental import Session


def test_stale_coordinator_cannot_overwrite_new_checkpoint(tmp_path):
    root = tmp_path / "stale"
    original = create(root)
    original.save()
    stale = Session.load(root, trusted=True)
    original.run(max_runs=1)
    previous = original.checkpoint.read_bytes()
    with pytest.raises(RuntimeError, match="stale|changed"):
        stale.save()
    with pytest.raises(RuntimeError, match="stale|changed"):
        stale.run()
    assert original.checkpoint.read_bytes() == previous
    assert Session.inspect(root)["totals"]["runs"] == 1


def start_gated_coordinator(root):
    code = """
import sys, time
from pathlib import Path
from tl_experimental import Session
import tl_experimental.session as module
root = Path(sys.argv[1])
original = module.run_works
def gated(*args, **kwargs):
    (root / 'entered').touch()
    until = time.monotonic() + 30
    while not (root / 'release').exists():
        if time.monotonic() >= until:
            raise TimeoutError('coordinator gate')
        time.sleep(.01)
    return original(*args, **kwargs)
module.run_works = gated
Session.load(root, trusted=True).run(max_runs=1)
"""
    proc = subprocess.Popen([sys.executable, "-c", code, str(root)])
    try:
        until = time.monotonic() + 20
        while not (root / "entered").exists():
            assert proc.poll() is None
            assert time.monotonic() < until
            time.sleep(.01)
    except BaseException:
        if proc.poll() is None:
            proc.kill()
        proc.wait()
        raise
    return proc


def test_reconciliation_cannot_take_over_live_coordinator(tmp_path):
    root = tmp_path / "active"
    session = create(root)
    session.save()
    proc = start_gated_coordinator(root)
    try:
        before = session.checkpoint.read_bytes()
        with pytest.raises(RuntimeError, match="coordinator|ownership"):
            Session.reconcile(root, trusted=True, effects_checked=True,
                              note="Attempted takeover of an active process")
        with pytest.raises(RuntimeError, match="coordinator|ownership"):
            session.run()
        assert session.checkpoint.read_bytes() == before
        assert session.interruption_marker.exists()
    finally:
        (root / "release").touch()
        try:
            proc.wait(timeout=20)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
    assert proc.returncode == 0
    assert Session.inspect(root)["totals"]["runs"] == 1
    assert not session.interruption_marker.exists()


def test_two_new_coordinators_cannot_replace_initial_system(tmp_path):
    first = create(tmp_path / "new")
    second = create(first.root)
    first.save()
    with pytest.raises(RuntimeError, match="stale|changed"):
        second.save()
    assert Session.inspect(first.root)["system_id"] == first.system.id

def test_dead_coordinator_releases_os_lock_but_requires_reconciliation(tmp_path):
    root = tmp_path / "killed"
    session = create(root)
    session.save()
    proc = start_gated_coordinator(root)
    proc.kill()
    assert proc.wait(timeout=20) != 0
    assert session.interruption_marker.exists()
    assert Session.inspect(root)["totals"]["runs"] == 0
    with pytest.raises(RuntimeError, match="reconciliation"):
        Session.load(root, trusted=True).run()
    recovered = Session.reconcile(root, trusted=True, effects_checked=True,
                                  note="Gated worker killed before operation began")
    assert not recovered.interruption_marker.exists()
    recovered.run()
    assert recovered.totals["runs"] == 3
    assert len({r["id"] for r in recovered.records}) == 3
    with pytest.raises(RuntimeError, match="stale|changed"):
        session.save()
