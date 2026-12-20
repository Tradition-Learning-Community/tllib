from dataclasses import dataclass, field
from uuid import uuid4

@dataclass(frozen=True)
class Master:
    name: str
    id: str = field(default_factory=lambda: str(uuid4()))

@dataclass(frozen=True)
class Disciple:
    name: str
    id: str = field(default_factory=lambda: str(uuid4()))

@dataclass(frozen=True)
class Community:
    """Scientific entity with explicit experimental participation; no collective qualification."""
    name: str
    id: str = field(default_factory=lambda: str(uuid4()))

