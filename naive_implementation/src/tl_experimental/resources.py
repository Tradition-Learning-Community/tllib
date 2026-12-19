"""Explicit resource access; shared JSON data is exposed as immutable views."""
from dataclasses import dataclass, field
from threading import Lock
from types import MappingProxyType
from copy import deepcopy
from time import monotonic


def freeze(value):
    if isinstance(value, dict):
        return MappingProxyType({k: freeze(v) for k, v in value.items()})
    if isinstance(value, (list, tuple)):
        return tuple(freeze(v) for v in value)
    if value is None or isinstance(value, (str, int, float, bool)):
        return value
    raise TypeError("Shared data must be JSON-compatible")


class Resources:
    def __init__(self):
        self._data = {}

    def add(self, name, value, *, shared=False):
        if name in self._data:
            raise ValueError("Duplicate resource")
        if shared:
            freeze(value)
        self._data[name] = (deepcopy(value), shared)

    def remove(self, name):
        """Release a runtime resource at a safe point."""
        del self._data[name]

    def access(self, name):
        value, shared = self._data[name]
        return freeze(value) if shared else deepcopy(value)


class BudgetExhausted(RuntimeError):
    """A run was not started because the session budget is exhausted."""


@dataclass
class Budget:
    max_runs: int | None = None
    max_duration: float | None = 3600
    runs: int = field(default=0, init=False)
    completed: int = field(default=0, init=False)
    failed: int = field(default=0, init=False)
    wall_seconds: float = field(default=0, init=False)
    cpu_seconds: float = field(default=0, init=False)
    _start: float = field(default_factory=monotonic, init=False, repr=False)
    _lock: Lock = field(default_factory=Lock, init=False, repr=False)

    def __post_init__(self):
        if self.max_runs is not None and self.max_runs < 0:
            raise ValueError("Negative run budget")
        if self.max_duration is not None and self.max_duration < 0:
            raise ValueError("Negative duration budget")

    def reserve(self):
        with self._lock:
            if self.max_runs is not None and self.runs >= self.max_runs:
                raise BudgetExhausted("Run budget exhausted")
            if self.max_duration is not None and monotonic() - self._start >= self.max_duration:
                raise BudgetExhausted("Duration budget exhausted")
            self.runs += 1

    def account(self, result):
        with self._lock:
            if result.status == "completed":
                self.completed += 1
            else:
                self.failed += 1
            self.wall_seconds += result.wall_seconds
            self.cpu_seconds += result.cpu_seconds

    def snapshot(self):
        with self._lock:
            return {name: getattr(self, name) for name in
                    ("runs", "completed", "failed", "wall_seconds", "cpu_seconds")}
