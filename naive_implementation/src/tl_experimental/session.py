"""Local, cooperative continuation at realization boundaries (trusted checkpoints)."""
from contextlib import contextmanager
from hashlib import sha256
from importlib.metadata import PackageNotFoundError, version
from math import isfinite
from numbers import Real
from pathlib import Path
from time import perf_counter
import errno
import json
import os
import pickle
import sys
import tempfile
from uuid import uuid4

from .execution import OperationRef
from .heritage import Tradition
from .persistence import _canonical
from .resources import Budget, Resources
from .scheduler import WorkReport, run_works


@contextmanager
def _coordinator(root):
    """Non-blocking local OS lock, automatically released on process death.

    The lock file is permanent: unlinking it could create two independent locks.
    It is not a persistent indication of interruption (execution.pending is).
    """
    root = Path(root).resolve()
    root.mkdir(parents=True, exist_ok=True)
    with (root / "coordinator.lock").open("a+b") as stream:
        try:
            if os.name == "posix":
                import fcntl
                fcntl.flock(stream.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            elif os.name == "nt":
                import msvcrt
                # Lock a byte even if the file is empty (supported by msvcrt).
                stream.seek(0)
                msvcrt.locking(stream.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                raise RuntimeError("Local coordinator locking is unsupported on this platform")
        except OSError as exc:
            if exc.errno in (errno.EACCES, errno.EAGAIN, errno.EDEADLK):
                raise RuntimeError("Another coordinator owns this session directory") from exc
            raise
        yield


def _digest_payload(stream, metadata):
    digest = sha256(_canonical(metadata))
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        digest.update(chunk)
    return digest.hexdigest()


def _versions():
    versions = {"python": sys.version.split()[0]}
    for name in ("numpy", "scikit-learn", "torch"):
        try:
            versions[name] = version(name)
        except PackageNotFoundError:
            pass
    return versions


def _check_policy(policy):
    if policy is None or isinstance(policy, OperationRef):
        return
    module = getattr(policy, "__module__", type(policy).__module__)
    name = getattr(policy, "__qualname__", type(policy).__qualname__)
    if module == "__main__" or "<locals>" in name or "<lambda>" in name:
        raise TypeError("Persistent policies must be importable; use OperationRef")


def _write_checkpoint(path, session):
    """One atomic file: readable JSON header, then the native Python state."""
    metadata = {"schema": 1, "kind": "tl-experimental-session",
                "report": session.report(), "versions": _versions()}
    placeholder = _canonical({**metadata, "sha256": "0" * 64}) + b"\n"
    fd, temporary = tempfile.mkstemp(dir=path.parent)
    try:
        with os.fdopen(fd, "w+b") as stream:
            stream.write(placeholder)
            offset = stream.tell()
            try:
                pickle.dump(session, stream, protocol=pickle.HIGHEST_PROTOCOL)
            except (AttributeError, TypeError, pickle.PicklingError) as exc:
                raise TypeError("Checkpoint requires serializable state and importable policies") from exc
            stream.seek(offset)
            digest = _digest_payload(stream, metadata)
            stream.seek(0)
            stream.write(_canonical({**metadata, "sha256": digest}) + b"\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        return digest
    finally:
        Path(temporary).unlink(missing_ok=True)


def _read_checkpoint(root, *, deserialize=False, revision_only=False):
    with (Path(root) / "checkpoint.bin").open("rb") as stream:
        metadata = json.loads(stream.readline())
        digest = metadata.pop("sha256")
        if metadata.get("schema") != 1 or metadata.get("kind") != "tl-experimental-session":
            raise ValueError("Unsupported session checkpoint")
        offset = stream.tell()
        if _digest_payload(stream, metadata) != digest:
            raise ValueError("Session checkpoint integrity mismatch")
        if revision_only:
            return digest
        if not deserialize:
            return metadata["report"]
        stream.seek(offset)
        # This branch is deliberately reachable only via load(trusted=True).
        session = pickle.load(stream)
        return session, digest


def _result_summary(result, *, verbose=False):
    summary = {"id": result.instance_id, "disciple": result.disciple_id,
               "practice": result.practice_id, "status": result.status,
               "wall_seconds": result.wall_seconds, "cpu_seconds": result.cpu_seconds}
    output = result.output
    metrics = {}
    if isinstance(output, dict):
        if isinstance(output.get("metrics"), dict):
            metrics.update(output["metrics"])
        if "score" in output:
            metrics["score"] = output["score"]
    elif isinstance(output, Real):
        metrics["value"] = output
    summary["metrics"] = {k: float(v) for k, v in metrics.items()
                          if isinstance(k, str) and isinstance(v, Real) and isfinite(v)}
    if result.error:
        summary["error"] = result.error
        summary["error_type"] = result.error_type
        if verbose:
            summary["traceback"] = result.traceback
    return summary


class Session:
    """One continuing system, with many bounded execution sessions."""

    def __init__(self, root, system, works=(), resources=None, *, tradition=None, on_completed=None):
        self.root = Path(root).resolve()
        if self.checkpoint.exists():
            raise FileExistsError("Use Session.load to continue this experiment")
        self.root.mkdir(parents=True, exist_ok=True)
        self.system = system
        self.resources = resources if resources is not None else Resources()
        self.tradition = tradition if tradition is not None else Tradition(self.root / "heritage")
        self.tradition.root = self.tradition.root.resolve()
        self._local_heritage = self.tradition.root == self.root / "heritage"
        self.on_completed = on_completed
        self.pending = []
        self.latest = {}  # latest successful result per (Disciple, Practice), including model
        self.records = []  # lightweight results per session, not all past model checkpoints
        self.sessions = []
        self.totals = {**Budget().snapshot(), "session_elapsed_seconds": 0.0}
        self.solution = None
        self.solution_note = ""
        self._running = False
        self._uncertain = False
        self._checkpoint_revision = None
        self.queue(*works)

    @property
    def running(self):
        return self._running

    @property
    def checkpoint(self):
        return self.root / "checkpoint.bin"

    @property
    def interruption_marker(self):
        return self.root / "execution.pending"

    def queue(self, *works):
        """Add independent work between sessions, including after a solution."""
        if self._running:
            raise RuntimeError("Use the coordinator policy during execution")
        ids = [w.instance.disciple_id for w in works]
        if (len(set(ids)) != len(ids) or set(ids).intersection(r.disciple_id for r in self.pending)
                or any(w.cycles < 1 for w in works)):
            raise ValueError("Distinct pending Disciples and positive cycles required")
        self.pending.extend(WorkReport(w.instance.disciple_id, work=w,
                                       next_instance=w.instance, remaining_cycles=w.cycles)
                            for w in works)

    def set_solution(self, value, *, note=""):
        """Record an explicitly proposed/assessed solution; never terminate automatically."""
        if self._running:
            raise RuntimeError("Record the solution at a safe point")
        self.solution = value
        self.solution_note = str(note)
        self.system._record("solution_recorded", self.system.id, "present" if value is not None else "absent")

    def run(self, *, max_runs=None, max_duration=3600, max_workers=2, pause=None):
        """Execute only pending cycles and checkpoint once the workers have drained."""
        with _coordinator(self.root):
            self._require_current_checkpoint()
            return self._run_owned(max_runs=max_runs, max_duration=max_duration,
                                   max_workers=max_workers, pause=pause)

    def _run_owned(self, *, max_runs, max_duration, max_workers, pause):
        if self._running:
            raise RuntimeError("Session already executing")
        if getattr(self, "_uncertain", False) or self.interruption_marker.exists():
            raise RuntimeError("Interrupted session requires explicit reconciliation")
        if not self.pending:
            return []
        # Establish a recoverable initial point before computation.
        self._save_boundary(marker_owned=False)
        budget = Budget(max_runs=max_runs, max_duration=max_duration)
        identifier = str(uuid4())
        previous = {r.disciple_id: len(r.results) for r in self.pending}
        with self.interruption_marker.open("x", encoding="utf-8") as stream:
            stream.write(identifier + "\n")
            stream.flush()
            os.fsync(stream.fileno())
        self.system._record("session_started", identifier)
        self._running = True
        started = perf_counter()
        try:
            reports = run_works(self.system, [r.work for r in self.pending], self.resources,
                                budget, max_workers=max_workers, pause=pause,
                                on_completed=self.on_completed,
                                resume_reports={r.disciple_id: r for r in self.pending})
        except BaseException:
            self._uncertain = True
            self.system._record("session_interrupted", identifier)
            raise
        finally:
            self._running = False
        try:
            elapsed = perf_counter() - started
            errors = []
            for report in reports:
                for result in report.results[previous.get(report.disciple_id, 0):]:
                    self.records.append({**_result_summary(result, verbose=self.system.verbose),
                                         "session_id": identifier})
                    if result.status == "completed":
                        self.latest[(result.disciple_id, result.practice_id)] = result
                if report.error:
                    error = {"disciple": report.disciple_id, "error": report.error,
                             "type": report.error_type}
                    if self.system.verbose:
                        error["traceback"] = report.traceback
                    errors.append(error)
            self.pending = [r for r in reports if r.error is None and r.next_instance is not None
                            and r.remaining_cycles > 0]
            cost = budget.snapshot()
            for key, value in cost.items():
                self.totals[key] += value
            self.totals["session_elapsed_seconds"] += elapsed
            self.sessions.append({"id": identifier, "cost": cost, "elapsed_seconds": elapsed,
                                  "errors": errors, "pending": len(self.pending)})
            self.system._record("session_stopped", identifier)
            self._save_boundary(marker_owned=True)
            self.interruption_marker.unlink()
        except BaseException:
            self._uncertain = True
            raise
        return reports

    def report(self):
        from copy import deepcopy
        return deepcopy({"system_id": self.system.id, "structure": self.system.inspect_structure(),
                "participants": [{"id": a.id, "name": a.name, "kind": type(a).__name__,
                                  "master": self.system.is_master(a)} for a in self.system.actors],
                "cohorts": {k: list(v) for k, v in self.system.cohorts.items()},
                "generations": {k: list(v) for k, v in self.system.generations.items()},
                "filiations": [list(link) for link in self.system.filiations],
                "sessions": list(self.sessions), "totals": dict(self.totals),
                "pending": [{"disciple": r.disciple_id, "remaining_cycles": r.remaining_cycles,
                             "next_instance": r.next_instance.id, "reason": r.stop_reason}
                            for r in self.pending],
                "results": list(self.records), "solution_present": self.solution is not None,
                "solution_note": self.solution_note, "history_events": len(self.system.history),
                "artifacts": len(self.tradition.corpus), "integrated": len(self.tradition.integrated)})

    def _require_current_checkpoint(self):
        try:
            current = _read_checkpoint(self.root, revision_only=True)
        except FileNotFoundError:
            current = None
        if current != getattr(self, "_checkpoint_revision", None):
            raise RuntimeError("Session checkpoint changed; reload the stale coordinator")

    def save(self):
        with _coordinator(self.root):
            self._require_current_checkpoint()
            if getattr(self, "_uncertain", False) or self.interruption_marker.exists():
                raise RuntimeError("Cannot checkpoint unreconciled interrupted state")
            self._save_boundary(marker_owned=False)

    def _save_boundary(self, *, marker_owned):
        if self._running or any(record["status"] == "running" for record in self.system.collaborations):
            raise RuntimeError("Checkpoint only after workers and collaborations have drained")
        _check_policy(self.on_completed)
        for report in self.pending:
            for policy in (report.work.select, report.work.evaluate, report.work.regulate, getattr(report.work, 'decide', None)):
                _check_policy(policy)
        self.root.mkdir(parents=True, exist_ok=True)
        if getattr(self, "_uncertain", False):
            raise RuntimeError("Cannot checkpoint unreconciled interrupted state")
        # Serialize before modifying the public heritage manifest. The checkpoint
        # is authoritative; its manifest projection can be rebuilt by reconcile.
        fd, temporary = tempfile.mkstemp(dir=self.root)
        os.close(fd)
        candidate = Path(temporary)
        try:
            revision = _write_checkpoint(candidate, self)
            if not marker_owned:
                with self.interruption_marker.open("x", encoding="utf-8") as stream:
                    stream.write("checkpoint-publication-" + str(uuid4()) + "\n")
                    stream.flush()
                    os.fsync(stream.fileno())
            try:
                os.replace(candidate, self.checkpoint)
                self._checkpoint_revision = revision
                self.tradition.save()
                if not marker_owned:
                    self.interruption_marker.unlink()
            except BaseException:
                self._uncertain = True
                raise
        finally:
            candidate.unlink(missing_ok=True)

    @classmethod
    def reconcile(cls, root, *, trusted=False, effects_checked=False, note):
        """Recover the last committed checkpoint after explicit external-effect review.

        Call only when no worker or other process owns the session directory.
        This does not recover uncommitted computation.
        """
        if effects_checked is not True or not isinstance(note, str) or not note.strip():
            raise ValueError("Explicit effect review and reconciliation note required")
        with _coordinator(root):
            session = cls.load(root, trusted=trusted)
            if not session.interruption_marker.exists():
                raise ValueError("No persistent interruption to reconcile")
            identifier = session.interruption_marker.read_text(encoding="utf-8").strip()
            session._uncertain = False
            session.system._record("session_reconciled", identifier, note)
            session._save_boundary(marker_owned=True)
            session.interruption_marker.unlink()
            return session

    @classmethod
    def inspect(cls, root):
        """Read the checked JSON report without unpickling or running any operation."""
        return _read_checkpoint(root)

    @classmethod
    def load(cls, root, *, trusted=False):
        """Load only a trusted local checkpoint; pickle can execute arbitrary code."""
        if trusted is not True:
            raise ValueError("Loading Python state requires trusted=True")
        session, revision = _read_checkpoint(root, deserialize=True)
        if (not isinstance(session, cls) or session._running
                or any(record["status"] == "running" for record in session.system.collaborations)):
            raise ValueError("Invalid session state")
        session.root = Path(root).resolve()
        session._checkpoint_revision = revision
        if session.interruption_marker.exists():
            session._uncertain = True
        if session._local_heritage:
            session.tradition.root = session.root / "heritage"
        return session

