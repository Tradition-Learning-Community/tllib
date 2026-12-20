"""Experimental means for orientations, not scientific attribution."""
from dataclasses import dataclass
from .objects import Value


@dataclass(frozen=True)
class OrderedOrientation:
    appreciate: object
    compare: object

    def preference(self, a, b):
        x, y = self.appreciate(a), self.appreciate(b)
        if x is None or y is None:
            return None
        result = self.compare(x, y)
        if result not in (-1, 0, 1, None):
            raise ValueError("Expected ordered comparison or incomparability")
        return result


def develop_orientation(history, method, *, previous=None):
    """Explicit induction from situated experiences; returns a candidate Value."""
    history = tuple(history)
    if not history:
        raise ValueError("Evidence required")
    if previous is not None and not isinstance(previous, Value):
        raise TypeError("Expected previous Value")
    candidate = method(history, previous)
    if candidate is not None and not isinstance(candidate, Value):
        raise TypeError("Expected candidate Value or no proposal")
    return candidate


def compare_orientations(values, a, b):
    """Preserve individual judgments; no hidden aggregation or hierarchy."""
    return tuple((v.id, v.orientation.preference(a, b)) for v in values)
