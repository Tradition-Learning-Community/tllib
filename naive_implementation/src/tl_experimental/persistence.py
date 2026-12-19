"""Atomic, versioned JSON practice snapshots. Load trusted local files only."""
from dataclasses import asdict, fields
from hashlib import sha256
import json
import os
from pathlib import Path
import tempfile
from .objects import Practice
from .execution import OperationRef


def _encode(value):
    if isinstance(value, OperationRef):
        return {"operation_ref": asdict(value)}
    # Tagged containers prevent collisions with user configuration keys.
    if isinstance(value, dict):
        if not all(isinstance(k, str) for k in value):
            raise TypeError("JSON keys must be strings")
        return {"mapping": {k: _encode(v) for k, v in value.items()}}
    if isinstance(value, (tuple, list)):
        return {"sequence": [_encode(v) for v in value]}
    if value is None or isinstance(value, (str, int, float, bool)):
        return value
    raise TypeError("Unsupported persistent value; use an explicit reference")


def _decode(value):
    if isinstance(value, dict):
        if "operation_ref" in value:
            return OperationRef(**value["operation_ref"])
        if "mapping" in value:
            return {k: _decode(v) for k, v in value["mapping"].items()}
        if "sequence" in value:
            return [_decode(v) for v in value["sequence"]]
        raise ValueError("Unknown encoding")
    return value


def _canonical(value):
    return json.dumps(value, sort_keys=True, allow_nan=False, ensure_ascii=False).encode("utf-8")


def _write(path, payload):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    envelope = {"payload": payload, "sha256": sha256(_canonical(payload)).hexdigest()}
    fd, temporary = tempfile.mkstemp(dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(_canonical(envelope))
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)


def save_practice(practice, path):
    payload = {"schema": 1, "kind": "practice",
               "fields": {f.name: _encode(getattr(practice, f.name)) for f in fields(practice)}}
    _write(path, payload)


def load_practice(path):
    envelope = json.loads(Path(path).read_text(encoding="utf-8"))
    payload = envelope["payload"]
    if sha256(_canonical(payload)).hexdigest() != envelope["sha256"]:
        raise ValueError("Snapshot integrity mismatch")
    if payload["schema"] != 1 or payload["kind"] != "practice":
        raise ValueError("Unsupported snapshot")
    return Practice(**{k: _decode(v) for k, v in payload["fields"].items()})


def save_journal(system, path):
    _write(path, {"schema": 1, "kind": "journal", "system_id": system.id,
                  "events": [asdict(event) for event in system.history]})
