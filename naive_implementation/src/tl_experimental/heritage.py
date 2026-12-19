"""Experimental heritage references, explicit examination and integration."""
from dataclasses import dataclass, field, asdict
from pathlib import Path
from uuid import uuid4
from hashlib import sha256
from copy import deepcopy
import json
import shutil
import tempfile
import os
from .persistence import _write, _canonical, _encode, _decode
from .objects import OBJECT_TYPES
from .execution import RunResult


@dataclass(frozen=True)
class Artifact:
    authors: tuple
    activity: str
    support: str
    digest: str
    format: str
    dependencies: tuple = ()
    id: str = field(default_factory=lambda: str(uuid4()))
    practice_id: str | None = None
    purpose: str | None = None


class Tradition:
    """Partial computational support, not a scientific qualification."""
    def __init__(self, root):
        self.root = Path(root)
        self.root.mkdir(parents=True, exist_ok=True)
        self.id = str(uuid4())
        self._artifacts = {}
        self._examinations = {}
        self._integrated = {}
        self._objects = {}

    @property
    def corpus(self):
        return tuple(self._artifacts.values())

    @property
    def integrated(self):
        return tuple(self._integrated)

    def preserve(self, system, result, path, *, format, dependencies=(), purpose=None):
        """Submit an explicitly selected production, not every output of training."""
        if not isinstance(result, RunResult) or result.status != "completed":
            raise ValueError("Completed realization required")
        if not any(a.id == result.disciple_id for a in system.actors):
            raise ValueError("Registered producing Disciple required")
        events = {(e.operation, e.subjects) for e in system.history}
        if (("practice_started", (result.instance_id, result.disciple_id, result.practice_id)) not in events
                or ("practice_completed", (result.instance_id,)) not in events):
            raise ValueError("Realization not recorded in this system")
        authors = (result.disciple_id,)
        source = Path(path)
        with tempfile.NamedTemporaryFile(dir=self.root, delete=False) as stream:
            temporary = Path(stream.name)
        try:
            shutil.copyfile(source, temporary)
            with temporary.open("rb") as stream:
                digest = _digest(stream)
            target = self.root / digest
            os.replace(temporary, target)
        finally:
            temporary.unlink(missing_ok=True)
        artifact = Artifact(authors, result.instance_id, digest, digest, format,
                            tuple(dependencies), practice_id=result.practice_id,
                            purpose=purpose)
        self._artifacts[artifact.id] = artifact
        system._record("artifact_preserved", artifact.id, *authors)
        return artifact

    def preserve_value(self, system, result, value, *, dependencies=(), purpose=None):
        """Submit small structured content using the existing persistence codec."""
        with tempfile.TemporaryDirectory(prefix="tl-artifact-") as directory:
            path = Path(directory) / "content.json"
            path.write_bytes(_canonical(_encode(value)))
            return self.preserve(system, result, path, format="tl-json",
                                 dependencies=dependencies, purpose=purpose)

    def value(self, reference, *, integrated_only=True):
        """Restore structured content; native files still use resolve()."""
        if self._artifacts[reference].format != "tl-json":
            raise ValueError("Expected structured artifact")
        path = self.resolve(reference, integrated_only=integrated_only)
        return _decode(json.loads(path.read_text(encoding="utf-8")))

    def preserve_object(self, system, obj, *, authors, activity):
        authors = tuple(authors)
        if not isinstance(obj, OBJECT_TYPES) or not any(o is obj for o in system.objects):
            raise ValueError("Registered TL object required")
        if not authors or not set(authors) <= {a.id for a in system.actors} or not activity:
            raise ValueError("Authors and activity required")
        if obj.id in self._objects:
            raise ValueError("Object snapshot already preserved; use a new identity")
        self._objects[obj.id] = {"type": type(obj).__name__,
                                 "fields": {k: _encode(v) for k,v in vars(obj).items()},
                                 "authors": authors, "activity": activity}
        system._record("heritage_object_preserved", obj.id, *authors)
        return obj.id

    def examine(self, system, reference, examiner, policy):
        if examiner.id not in {a.id for a in system.actors}:
            raise ValueError("Registered examiner required")
        item = self._artifacts.get(reference) or self._objects[reference]
        decision = policy(deepcopy(item))
        if not isinstance(decision, dict) or type(decision.get("accepted")) is not bool:
            raise ValueError("Explicit experimental decision required")
        record = {"examiner": examiner.id, "decision": deepcopy(decision)}
        _canonical(record)
        self._examinations.setdefault(reference, []).append(record)
        system._record("heritage_examined", reference, examiner.id)
        return deepcopy(record)

    def integrate(self, system, reference):
        records = self._examinations.get(reference, [])
        if not records or not records[-1]["decision"]["accepted"]:
            raise ValueError("Accepted examination required")
        if reference in self._artifacts:
            self.resolve(reference)
        self._integrated[reference] = deepcopy(records[-1])
        system._record("heritage_integrated_experimentally", reference)

    def resolve(self, reference, *, integrated_only=False):
        """Read candidates for examination, or integrated content for reuse."""
        if integrated_only and reference not in self._integrated:
            raise ValueError("Integrated artifact required for reuse")
        artifact = self._artifacts[reference]
        path = self.root / artifact.digest
        with path.open("rb") as stream:
            if _digest(stream) != artifact.digest:
                raise ValueError("Artifact integrity mismatch")
        return path

    def object(self, reference):
        record = self._objects[reference]
        cls = next(t for t in OBJECT_TYPES if t.__name__ == record["type"])
        return cls(**{k: _decode(v) for k,v in record["fields"].items()})

    def save(self):
        _write(self.root / "manifest.json", {"schema": 1, "kind": "heritage",
            "id": self.id, "artifacts": [asdict(a) for a in self.corpus],
            "objects": self._objects, "examinations": self._examinations,
            "integrated": self._integrated})

    @classmethod
    def load(cls, root):
        result = cls(root)
        envelope = json.loads((result.root / "manifest.json").read_text())
        payload = envelope["payload"]
        if sha256(_canonical(payload)).hexdigest() != envelope["sha256"]:
            raise ValueError("Manifest integrity mismatch")
        if payload["schema"] != 1 or payload["kind"] != "heritage":
            raise ValueError("Unsupported heritage")
        result.id = payload["id"]
        for item in payload["artifacts"]:
            a = Artifact(**{**item, "authors": tuple(item["authors"]),
                            "dependencies": tuple(item["dependencies"])})
            if len(a.digest) != 64 or any(c not in "0123456789abcdef" for c in a.digest):
                raise ValueError("Invalid digest")
            result._artifacts[a.id] = a
        result._objects = payload["objects"]
        result._examinations = payload["examinations"]
        result._integrated = payload["integrated"]
        return result


def _digest(stream):
    h = sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        h.update(chunk)
    return h.hexdigest()
