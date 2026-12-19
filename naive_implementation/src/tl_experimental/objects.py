from dataclasses import dataclass, field
from uuid import uuid4
from typing import Any

@dataclass(frozen=True)
class _Object:
    content: Any
    id: str = field(default_factory=lambda: str(uuid4()))

class Message(_Object): pass
class Principle(_Object): pass
class Value(_Object): pass
class Virtue(_Object): pass
class Capacity(_Object): pass
class Competence(_Object): pass
class Practice(_Object): pass
class LivedExperience(_Object): pass
