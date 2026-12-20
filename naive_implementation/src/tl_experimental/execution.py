"""Local practice realization. No scientific qualification is inferred."""
from dataclasses import dataclass, field
from importlib import import_module, metadata
from time import perf_counter, thread_time
from uuid import uuid4
from copy import deepcopy
from types import MappingProxyType
import traceback
from .devices import select_device
from .entities import Disciple
from .objects import Practice, OBJECT_TYPES
from .resources import Resources, Budget


@dataclass(frozen=True)
class OperationRef:
    module: str
    name: str
    distribution: str | None = None
    version: str | None = None

    def __call__(self, *args, **kwargs):
        return self.resolve()(*args, **kwargs)

    def resolve(self):
        if self.version is not None:
            if not self.distribution or metadata.version(self.distribution) != self.version:
                raise RuntimeError("Operation dependency version mismatch")
        if self.module == "__main__" or "<locals>" in self.name:
            raise ValueError("Operation must be importable in another process")
        obj = import_module(self.module)
        for part in self.name.split("."):
            obj = getattr(obj, part)
        if not callable(obj):
            raise TypeError("Operation is not callable")
        return obj


@dataclass(frozen=True)
class ComponentFactory:
    operation: OperationRef
    args: tuple = ()
    kwargs: dict = field(default_factory=dict)

    def build(self):
        return self.operation(*deepcopy(self.args), **deepcopy(self.kwargs))


@dataclass(frozen=True)
class ComponentResource:
    name: str


def resolve_component(component, resources):
    if isinstance(component, ComponentFactory):
        return component.build()
    if isinstance(component, ComponentResource):
        return resources.access(component.name)
    if isinstance(component, OperationRef):
        return component.resolve()
    return deepcopy(component)


@dataclass(frozen=True)
class PracticalFramework:
    resources: tuple[str, ...] = ()
    conditions: tuple[OperationRef, ...] = ()
    id: str = field(default_factory=lambda: str(uuid4()))


@dataclass(frozen=True)
class ObjectBinding:
    """Explicit contextual use of an associated TL object.

    The adapter receives (object, resources, configuration) and returns a
    configuration patch, or None to decline. It must not mutate its inputs.
    Applying a patch is not a proof of acquisition or mastery.
    """
    object_id: str
    operation: OperationRef


_RESERVED = frozenset(("tl_contents", "tl_associated_contents"))


def _resolve_bindings(bindings, selected):
    selected_ids = {obj.id for obj in selected}
    seen = set()
    resolved = []
    for binding in bindings:
        if not isinstance(binding, ObjectBinding) or not isinstance(binding.operation, OperationRef):
            raise TypeError("Expected ObjectBinding with explicit operation reference")
        if binding.object_id not in selected_ids or binding.object_id in seen:
            raise ValueError("Bindings must identify distinct selected objects")
        seen.add(binding.object_id)
        resolved.append((binding.object_id, binding.operation.resolve()))
    return tuple(resolved)


@dataclass(frozen=True)
class PracticeRequest:
    """Technical execution context, retained across scheduling and continuation."""
    practice: Practice
    disciple_id: str
    framework: PracticalFramework
    configuration: dict = field(default_factory=dict)
    id: str = field(default_factory=lambda: str(uuid4()))
    object_ids: tuple[str, ...] = ()
    bindings: tuple[ObjectBinding, ...] = ()


# Compatibility name; not a second class or scientific object.
PracticeInstance = PracticeRequest


@dataclass(frozen=True)
class RunResult:
    instance_id: str
    status: str
    output: object
    wall_seconds: float
    cpu_seconds: float
    error: str | None = None
    practice_id: str | None = None
    disciple_id: str | None = None
    error_type: str | None = None
    traceback: str | None = None


def realize(system, instance, resources: Resources, budget: Budget):
    """Execute a prepared request; use run_practice for direct execution."""
    if not any(isinstance(a, Disciple) and a.id == instance.disciple_id for a in system.actors):
        raise ValueError("Unknown Disciple")
    if not any(p is instance.practice for p in system.objects):
        raise ValueError("Practice must be registered")
    # Explicit selection; neither association nor invocation proves mastery.
    identifiers = tuple(instance.object_ids)
    if len(set(identifiers)) != len(identifiers):
        raise ValueError("Duplicate object selection")
    available = {obj.id: obj for obj in system.objects_for(instance.disciple_id)}
    if not set(identifiers) <= available.keys():
        raise ValueError("Selected content must be associated with the Disciple")
    from .guidance import Transmission
    offered = {a.object_id for a in system.associations
               if a.actor_id == instance.disciple_id
               and isinstance(a.context, Transmission)
               and a.context.disciple_id == instance.disciple_id
               and a.context.object_id == a.object_id}
    transmitted = tuple(i for i in identifiers if i in offered)
    selected = tuple(deepcopy(available[i]) for i in identifiers)
    bindings = _resolve_bindings(getattr(instance, "bindings", ()), selected)
    ref = instance.practice.operations
    if not isinstance(ref, OperationRef):
        raise TypeError("Explicit importable operation required")
    operation = ref.resolve()
    data = {name: resources.access(name) for name in instance.framework.resources}
    config = deepcopy(instance.practice.configuration or {})
    if {"tl_contents", "tl_associated_contents"} & (config.keys() | instance.configuration.keys()):
        raise ValueError("Reserved TL object configuration key")
    config.update(deepcopy(instance.configuration))
    # Optional components are passed explicitly to the operation adapter.
    for name in ("model", "algorithm", "criterion", "optimizer", "methods"):
        component = getattr(instance.practice, name)
        if component is not None:
            config[name] = resolve_component(component, resources)
    if selected:
        config["tl_associated_contents"] = selected
    if transmitted:
        by_id = {obj.id: obj for obj in selected}
        config["tl_contents"] = tuple(by_id[i] for i in dict.fromkeys(transmitted))
    if 'backend' in config:
        config['device'] = select_device(config['backend'])
    conditions = instance.practice.conditions
    if conditions is None:
        conditions = ()
    elif isinstance(conditions, OperationRef):
        conditions = (conditions,)
    elif not isinstance(conditions, (tuple, list)):
        raise TypeError("Practice conditions must be explicit operation references")
    checks = (*instance.framework.conditions, *conditions)
    for condition in checks:
        if not isinstance(condition, OperationRef):
            raise TypeError("Explicit condition operation required")
        if not bindings and not condition.resolve()(data, config):
            raise ValueError("Developer condition not satisfied")
    # A prepared request identifies one occurrence; scheduler creates a new ID
    # for each subsequent cycle. Reject replay to keep activity provenance unique.
    system._validate_identifier(instance.id)
    with system._lock:
        if any(e.operation == "practice_started" and e.subjects[0] == instance.id
               for e in system.history):
            raise ValueError("Practice request already started; prepare a new occurrence")
        budget.reserve()
        start, cpu = perf_counter(), thread_time()
        system._record("practice_started", instance.id, instance.disciple_id, instance.practice.id)
    for obj in selected:
        system._record("object_mobilization_requested", instance.id, instance.disciple_id, obj.id)
    error_type = trace = None
    try:
        by_id = {obj.id: obj for obj in selected}
        for identifier, adapter in bindings:
            patch = adapter(by_id[identifier], MappingProxyType(data), MappingProxyType(config))
            if patch is None:
                continue
            if not isinstance(patch, dict) or any(not isinstance(k, str) for k in patch):
                raise TypeError("Object binding must return a configuration dictionary or None")
            if _RESERVED.intersection(patch):
                raise ValueError("Object binding cannot replace reserved TL content")
            if patch:
                config.update(patch)
                system._record("object_binding_applied", instance.id, instance.disciple_id, identifier)
        if bindings:
            if "backend" in config:
                config["device"] = select_device(config["backend"])
            # Conditions see the actual configuration; rejected preparation is a
            # counted failed attempt because binding operations have already run.
            for condition in checks:
                if not condition.resolve()(data, config):
                    raise ValueError("Developer condition not satisfied")
        output = operation(data, config)
        used = ()
        # An adapter may explicitly identify which selected contents it used.
        if isinstance(output, dict) and "tl_used_objects" in output:
            declared = output["tl_used_objects"]
            if not isinstance(declared, (list, tuple)) or any(not isinstance(i, str) for i in declared):
                raise TypeError("Reported use must be a list or tuple of object IDs")
            used = tuple(declared)
            if not set(used) <= set(identifiers):
                raise ValueError("Reported use must refer to selected objects")
        # Validate the entire declared batch before registering any object.
        # A transformation revises a selected and reportedly used object,
        # retaining its identity in history; the successor has a fresh ID.
        discoveries, transformations = (), ()
        if isinstance(output, dict):
            if "tl_discoveries" in output:
                declared = output["tl_discoveries"]
                if not isinstance(declared, (list, tuple)):
                    raise TypeError("Discoveries must be a list or tuple of TL objects")
                discoveries = tuple(declared)
                if any(not isinstance(obj, OBJECT_TYPES) for obj in discoveries):
                    raise TypeError("Discoveries must be explicit TL object instances")
            if "tl_transformations" in output:
                declared = output["tl_transformations"]
                if not isinstance(declared, (list, tuple)):
                    raise TypeError("Transformations must be a list or tuple of (previous ID, object)")
                transformations = tuple(declared)
                for item in transformations:
                    if (not isinstance(item, (list, tuple)) or len(item) != 2
                            or not isinstance(item[0], str)
                            or not isinstance(item[1], OBJECT_TYPES)):
                        raise TypeError("Expected (previous ID, TL object)")
                    previous, successor = item
                    if previous not in used:
                        raise ValueError("Transformation predecessor must be selected and reportedly used")
                    if type(available[previous]) is not type(successor):
                        raise TypeError("A successor must retain the fundamental object type")
        if discoveries or transformations:
            with system._lock:
                if instance.disciple_id not in system._actors:
                    raise ValueError("Producing Disciple no longer registered")
                associated = {obj.id for obj in system.objects_for(instance.disciple_id)}
                if any(previous not in associated for previous, _ in transformations):
                    raise ValueError("Transformation predecessor no longer associated")
                ids = [obj.id for obj in discoveries] + [obj.id for _, obj in transformations]
                for identifier in ids:
                    system._validate_identifier(identifier)
                if len(set(ids)) != len(ids) or any(
                    identifier in system._objects or identifier in system._actors
                    or system._historical_actor_id(identifier) for identifier in ids
                ):
                    raise ValueError("Production identity already registered")
                for obj in discoveries:
                    system.register_acquisition(instance.disciple_id, obj, context=instance.id)
                    system._record("object_discovered", instance.id, instance.disciple_id, obj.id)
                for previous, obj in transformations:
                    system.transform_acquisition(instance.disciple_id, previous, obj)
                    system._record("object_transformed", instance.id, instance.disciple_id,
                                   previous, obj.id)
        for identifier in dict.fromkeys(used):
            system._record("object_use_reported", instance.id, instance.disciple_id, identifier)
        status, error = "completed", None
    except Exception as exc:
        output, status, error = None, "failed", f"{type(exc).__name__}: {exc}"
        error_type = f"{type(exc).__module__}.{type(exc).__qualname__}"
        trace = traceback.format_exc()
    result = RunResult(instance.id, status, output, perf_counter()-start, thread_time()-cpu, error, instance.practice.id, instance.disciple_id, error_type, trace)
    budget.account(result)
    system._record("practice_" + status, instance.id)
    return result


def run_practice(system, practice, disciple, resources, budget, *, framework=None,
                 configuration=None, object_ids=(), bindings=(), evaluate=None):
    """Execute a Practice directly without requiring callers to build a request."""
    if not isinstance(disciple, Disciple) or not any(a is disciple for a in system.actors):
        raise ValueError("Registered Disciple required")
    result = realize(system, PracticeRequest(
        practice, disciple.id, framework if framework is not None else PracticalFramework(),
        {} if configuration is None else configuration, object_ids=tuple(object_ids), bindings=tuple(bindings),
    ), resources, budget)
    if evaluate is not None and result.status == "completed":
        observe_result(system, result, evaluate)
    return result


def observe_result(system, result, evaluate, *, object_id=None):
    """Run an explicit examination and retain its attributed result."""
    if not system.has_completed(result):
        raise ValueError("Recorded completed activity required")
    if not callable(evaluate):
        raise TypeError("Explicit evaluation operation required")
    examination = evaluate(result)
    system.record_observation(result, examination, object_id=object_id)
    return examination

