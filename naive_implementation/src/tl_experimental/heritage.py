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
from .entities import Community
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
    source_system: str | None = None


class Tradition:
    """Partial computational support, not a scientific qualification."""
    def __init__(self, root):
        self.root = Path(root)
        self.root.mkdir(parents=True, exist_ok=True)
        self.id = str(uuid4())
        self._artifacts = {}
        self._examinations = {}
        self._integrated = {}
        self._scoped_integrated = {}
        self._objects = {}
        self._uses = []

    @property
    def corpus(self):
        return tuple(self._artifacts.values())

    @property
    def integrated(self):
        """Union for inventory; not an unscoped authorization to mobilize."""
        scopes = getattr(self, "_scoped_integrated", {})
        return tuple(dict.fromkeys((*self._integrated, *(ref for items in scopes.values() for ref in items))))

    @staticmethod
    def _validate_scope(scope):
        if scope is not None and (not isinstance(scope, str) or not scope.strip()):
            raise ValueError("Scope must be a nonempty string or None")

    def integrated_in(self, scope=None):
        """References explicitly integrated in one application-defined context."""
        self._validate_scope(scope)
        if scope is None:
            return tuple(self._integrated)
        return tuple(getattr(self, "_scoped_integrated", {}).get(scope, {}))

    def integration_scopes(self, reference):
        """Contexts of published integration, including None for unscoped."""
        scopes = [None] if reference in self._integrated else []
        scopes.extend(scope for scope, items in getattr(self, "_scoped_integrated", {}).items()
                      if reference in items)
        return tuple(scopes)

    @property
    def examinations(self):
        return deepcopy(self._examinations)

    @property
    def uses(self):
        return tuple(deepcopy(getattr(self, "_uses", [])))

    @property
    def object_contributions(self):
        """Read-only provenance projection, without decoding scientific payloads."""
        integrated = set(self.integrated)
        return tuple({"reference": key, "authors": list(item["authors"]),
                      "activity": item["activity"], "kind": item["type"],
                      "integrated": key in integrated,
                      "integration_scopes": list(self.integration_scopes(key)),
                      "derived_from": item.get("derived_from"),
                      "cohort": item.get("cohort"),
                      "input_activities": list(item.get("input_activities", ()))}
                     for key, item in self._objects.items())

    def contributions(self, *, author=None, activity=None):
        """Consult attributed productions and object snapshots, including rejected ones."""
        items = [(a.id, a.authors, a.activity) for a in self.corpus]
        items += [(key, item["authors"], item["activity"]) for key, item in self._objects.items()]
        return tuple(key for key, authors, occurrence in items
                     if (author is None or author in authors)
                     and (activity is None or activity == occurrence))

    def preserve(self, system, result, path, *, format, dependencies=(), purpose=None):
        """Submit an explicitly selected production, not every output of training."""
        if not isinstance(result, RunResult) or result.status != "completed":
            raise ValueError("Completed realization required")
        if not any(a.id == result.disciple_id for a in system.actors):
            raise ValueError("Registered producing Disciple required")
        if not system.has_completed(result):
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
                            purpose=purpose, source_system=system.id)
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

    def value(self, reference, *, integrated_only=True, scope=None):
        """Restore structured content; native files still use resolve()."""
        if self._artifacts[reference].format != "tl-json":
            raise ValueError("Expected structured artifact")
        path = self.resolve(reference, integrated_only=integrated_only, scope=scope)
        return _decode(json.loads(path.read_text(encoding="utf-8")))

    def preserve_object(self, system, obj, *, authors, activity):
        authors = tuple(authors)
        if not isinstance(obj, OBJECT_TYPES) or not any(o is obj for o in system.objects):
            raise ValueError("Registered TL object required")
        active = {a.id for a in system.actors}
        # A departed author stays attributable only for retained associations;
        # this does not make the author active again or qualify the content.
        def known_author(identifier):
            if identifier in active:
                return True
            try:
                return any(a.object_id == obj.id for a in system.historical_associations(identifier))
            except KeyError:
                return False
        if not authors or not all(known_author(a) for a in authors) or not activity:
            raise ValueError("Authors and activity required")
        if obj.id in self._objects or obj.id in self._artifacts:
            raise ValueError("Object snapshot already preserved; use a new identity")
        predecessors = {e.subjects[2] for e in system.history
                        if e.operation == "object_transformed"
                        and e.subjects[0] == activity and e.subjects[1] in authors
                        and e.subjects[3] == obj.id}
        if len(predecessors) > 1:
            raise ValueError("Ambiguous transformation provenance")
        self._objects[obj.id] = {"type": type(obj).__name__,
                                 "fields": {k: _encode(v) for k,v in vars(obj).items()},
                                 "authors": authors, "activity": activity, "source_system": system.id,
                                 "derived_from": next(iter(predecessors), None)}
        system._record("heritage_object_preserved", obj.id, *authors)
        return obj.id

    def preserve_discoveries(self, system, result):
        """Conserve the explicitly discovered objects of a recorded completed activity.

        No automatic examination, integration or scientific qualification.
        """
        return self._preserve_activity_objects(system, result, include_transformations=False)

    def preserve_productions(self, system, result):
        """Conserve discoveries and revisions attributed to a completed activity."""
        return self._preserve_activity_objects(system, result, include_transformations=True)

    def _preserve_activity_objects(self, system, result, *, include_transformations):
        if not system.has_completed(result):
            raise ValueError("Recorded completed realization required")
        operations = {"object_discovered"}
        if include_transformations:
            operations.add("object_transformed")
        identifiers = tuple(dict.fromkeys(e.subjects[-1] for e in system.history
                            if e.operation in operations
                            and e.subjects[:2] == (result.instance_id, result.disciple_id)))
        associated = {a.object_id for a in system.historical_associations(result.disciple_id)}
        objects = {o.id: o for o in system.objects if o.id in associated}
        pending = []
        for identifier in identifiers:
            obj = objects[identifier]
            if identifier in self._objects or identifier in self._artifacts:
                raise ValueError("Object snapshot already preserved")
            # Validate every encoding before committing the batch.
            _canonical({k: _encode(v) for k, v in vars(obj).items()})
            pending.append(obj)
        return tuple(self.preserve_object(system, obj, authors=(result.disciple_id,),
                                          activity=result.instance_id) for obj in pending)

    def preserve_collective_productions(self, system, result):
        """Preserve recorded joint candidates, even after a recorded author leaves."""
        record = system.recorded_collaboration(result)
        objects = {obj.id: obj for obj in system.objects}
        pending = {}
        for identifier in record["object_ids"]:
            if identifier in self._objects or identifier in self._artifacts:
                raise ValueError("Object snapshot already preserved")
            obj = objects[identifier]
            item = {"type": type(obj).__name__,
                    "fields": {k: _encode(v) for k, v in vars(obj).items()},
                    "authors": record["authors"], "activity": record["id"],
                    "source_system": system.id, "cohort": record["cohort"],
                    "input_activities": record["input_activities"], "derived_from": None}
            _canonical(item)
            pending[identifier] = item
        self._objects.update(pending)
        for identifier in pending:
            system._record("heritage_object_preserved", identifier, *record["authors"])
        return tuple(pending)

    def examine(self, system, reference, examiner, policy, *, scope=None):
        self._validate_scope(scope)
        if not any(a is examiner for a in system.actors):
            raise ValueError("Registered examiner required")
        if isinstance(examiner, Community):
            raise ValueError("Use explicit collective examination for a Community")
        item = self._artifacts.get(reference) or self._objects[reference]
        decision = policy(deepcopy(item))
        if not isinstance(decision, dict) or type(decision.get("accepted")) is not bool:
            raise ValueError("Explicit experimental decision required")
        record = {"id": str(uuid4()), "examiner": examiner.id, "decision": deepcopy(decision)}
        if scope is not None:
            record["scope"] = scope
        _canonical(record)
        self._examinations.setdefault(reference, []).append(record)
        system._record("heritage_examined", reference, examiner.id,
                       *((scope,) if scope is not None else ()))
        return deepcopy(record)

    def examine_collectively(self, system, reference, community, reviewers, decide, *, scope=None):
        """Record each supplied review, then apply an explicit experimental policy.

        No default voting rule or scientific recognition is inferred.
        Incomplete evaluations or policy errors are retained without a decision.
        """
        self._validate_scope(scope)
        if not isinstance(community, Community) or not any(a is community for a in system.actors):
            raise ValueError("Registered Community required")
        reviewers = tuple(reviewers)
        participants = system.community_participants.get(community.id)
        if participants is None:
            raise ValueError("Explicit Community participation required")
        if len(reviewers) < 2 or any(not isinstance(pair, (tuple, list)) or len(pair) != 2
                                     for pair in reviewers):
            raise ValueError("At least two explicit reviewer-protocol pairs required")
        active = {a.id: a for a in system.actors}
        ids = []
        for reviewer, protocol in reviewers:
            if (getattr(reviewer, "id", None) not in participants
                    or active.get(reviewer.id) is not reviewer or not callable(protocol)):
                raise ValueError("Active Community participant and explicit review protocol required")
            ids.append(reviewer.id)
        if len(set(ids)) != len(ids) or not callable(decide):
            raise ValueError("Distinct reviewers and explicit decision policy required")
        item = self._artifacts.get(reference) or self._objects[reference]
        record = {"id": str(uuid4()), "examiner": community.id, "participants": list(participants),
                  "reviews": [], "decision": None}
        if scope is not None:
            record["scope"] = scope
        for reviewer, protocol in reviewers:
            review = {"reviewer": reviewer.id, "decision": None}
            try:
                judgment = protocol(deepcopy(item))
                if not isinstance(judgment, dict) or type(judgment.get("accepted")) is not bool:
                    raise ValueError("Explicit experimental review required")
                _canonical(judgment)
                review["decision"] = deepcopy(judgment)
            except Exception as exc:
                review["error"] = f"{type(exc).__name__}: {exc}"
            record["reviews"].append(review)
        def unchanged():
            return (system.community_participants.get(community.id) == participants
                    and any(a is community for a in system.actors))
        if all(r["decision"] is not None for r in record["reviews"]) and unchanged():
            try:
                judgment = decide(tuple(deepcopy(record["reviews"])))
                if not isinstance(judgment, dict) or type(judgment.get("accepted")) is not bool:
                    raise ValueError("Explicit experimental collective decision required")
                _canonical(judgment)
                if not unchanged():
                    raise ValueError("Community participation changed during examination")
                record["decision"] = deepcopy(judgment)
            except Exception as exc:
                record["error"] = f"{type(exc).__name__}: {exc}"
        else:
            record["error"] = "Incomplete reviews or changed Community participation"
        _canonical(record)
        self._examinations.setdefault(reference, []).append(record)
        system._record("heritage_collectively_examined", reference, community.id, record["id"],
                       *((scope,) if scope is not None else ()))
        return deepcopy(record)

    def integrate(self, system, reference, *, scope=None, examination_id=None):
        self._validate_scope(scope)
        records = [record for record in self._examinations.get(reference, [])
                   if record.get("scope") == scope]
        if examination_id is not None and (not records or records[-1].get("id") != examination_id):
            raise ValueError("Expected latest examination in the selected scope")
        if not records or not isinstance(records[-1]["decision"], dict) or not records[-1]["decision"]["accepted"]:
            raise ValueError("Accepted examination required in the selected scope")
        if reference in self._artifacts:
            self.resolve(reference)
        if scope is None:
            target = self._integrated
        else:
            if not hasattr(self, "_scoped_integrated"):
                self._scoped_integrated = {}
            target = self._scoped_integrated.setdefault(scope, {})
        target[reference] = deepcopy(records[-1])
        system._record("heritage_integrated_experimentally", reference,
                       *((scope,) if scope is not None else ()))

    def resolve(self, reference, *, integrated_only=False, scope=None):
        """Read candidates for examination, or integrated content for reuse."""
        if integrated_only and reference not in self.integrated_in(scope):
            raise ValueError("Integrated artifact required for reuse in the selected scope")
        artifact = self._artifacts[reference]
        path = self.root / artifact.digest
        with path.open("rb") as stream:
            if _digest(stream) != artifact.digest:
                raise ValueError("Artifact integrity mismatch")
        return path

    def object(self, reference, *, integrated_only=False, scope=None):
        if integrated_only and reference not in self.integrated_in(scope):
            raise ValueError("Integrated object required for reuse in the selected scope")
        record = self._objects[reference]
        cls = next(t for t in OBJECT_TYPES if t.__name__ == record["type"])
        return cls(**{k: _decode(v) for k,v in record["fields"].items()})

    def dependencies(self, reference):
        """Inspect reachable support and object revision references."""
        if reference not in self._artifacts and reference not in self._objects:
            raise KeyError(reference)
        visited, internal, external, missing = set(), [], [], []
        pending = [reference]
        while pending:
            key = pending.pop()
            if key in visited:
                continue
            visited.add(key)
            if key in self._artifacts:
                internal.append(key)
                try:
                    self.resolve(key)
                except (OSError, ValueError):
                    missing.append(key)
                pending.extend(reversed(self._artifacts[key].dependencies))
            elif key in self._objects:
                internal.append(key)
                try:
                    if self.object(key).id != key:
                        raise ValueError("Object identity mismatch")
                except (KeyError, ValueError, TypeError, StopIteration):
                    missing.append(key)
                previous = self._objects[key].get("derived_from")
                if previous is not None:
                    pending.append(previous)
            else:
                external.append(key)
        return {"internal": tuple(internal), "external_unresolved": tuple(external),
                "missing_or_invalid": tuple(missing)}

    def verify(self):
        """Inspect stored artifacts, object snapshots and unresolved dependencies."""
        invalid, unresolved = set(), set()
        for reference in (*self._artifacts, *self._objects):
            closure = self.dependencies(reference)
            invalid.update(closure["missing_or_invalid"])
            unresolved.update(closure["external_unresolved"])
        return {"missing_or_invalid": tuple(sorted(invalid)),
                "external_unresolved": tuple(sorted(unresolved))}

    def mobilize_object(self, system, reference, actor, *, mode, scope=None):
        """Make an integrated object available; no automatic acquisition or qualification."""
        if mode not in ("internal", "reuse"):
            raise ValueError("Explicit internal inheritance or developer reuse required")
        if not any(a is actor for a in system.actors):
            raise ValueError("Registered recipient required")
        source = self._objects[reference].get("source_system")
        if source is not None and (mode == "internal") != (source == system.id):
            raise ValueError("Mode does not match source system provenance")
        obj = self.object(reference, integrated_only=True, scope=scope)
        existing = next((o for o in system.objects if o.id == obj.id), None)
        if existing is not None:
            if type(existing) is not type(obj) or _canonical(_encode(vars(existing))) != _canonical(_encode(vars(obj))):
                raise ValueError("Conflicting object snapshot")
            obj = existing
        else:
            system.add_object(obj)
        context = {"tradition": self.id, "reference": reference, "mode": mode}
        if scope is not None:
            context["scope"] = scope
        system.associate(actor.id, obj.id, context=context)
        if not hasattr(self, "_uses"):
            self._uses = []
        self._uses.append({**context, "system": system.id, "actor": actor.id})
        system._record("heritage_object_made_available", self.id, reference, actor.id,
                       *((scope,) if scope is not None else ()))
        return obj

    def save(self):
        _write(self.root / "manifest.json", {"schema": 1, "kind": "heritage",
            "id": self.id, "artifacts": [asdict(a) for a in self.corpus],
            "objects": self._objects, "examinations": self._examinations,
            "integrated": self._integrated,
            "scoped_integrated": getattr(self, "_scoped_integrated", {}),
            "uses": list(self.uses)})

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
            if a.id in result._artifacts:
                raise ValueError("Duplicate artifact reference")
            result._artifacts[a.id] = a
        result._objects = payload["objects"]
        if set(result._objects) & set(result._artifacts):
            raise ValueError("Conflicting heritage references")
        result._examinations = payload["examinations"]
        result._integrated = payload["integrated"]
        result._scoped_integrated = payload.get("scoped_integrated", {})
        result._uses = payload.get("uses", [])
        known = set(result._objects) | set(result._artifacts)
        if not set(result._integrated) <= known or not set(result._examinations) <= known:
            raise ValueError("Unknown heritage reference in manifest")
        if not isinstance(result._scoped_integrated, dict):
            raise ValueError("Invalid scoped integration records")
        for scope, records in result._scoped_integrated.items():
            result._validate_scope(scope)
            if not isinstance(records, dict) or not set(records) <= known:
                raise ValueError("Unknown scoped heritage reference in manifest")
            for ref, record in records.items():
                if (not isinstance(record, dict) or record.get("scope") != scope
                        or not isinstance(record.get("decision"), dict)
                        or record["decision"].get("accepted") is not True
                        or record not in result._examinations.get(ref, [])):
                    raise ValueError("Invalid scoped integration provenance")
        return result


def _digest(stream):
    h = sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        h.update(chunk)
    return h.hexdigest()

