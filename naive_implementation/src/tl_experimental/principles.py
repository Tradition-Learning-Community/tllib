"""Optional computational means, not scientific qualification or automatic guidance."""
from .objects import Principle


def mobilize_principle(principle, operation, *args, **kwargs):
    """Invoke a chosen means with the formal content; the actor chooses its use."""
    if not isinstance(principle, Principle):
        raise TypeError("Expected Principle")
    if not callable(operation):
        raise TypeError("Expected explicit operation")
    return operation(principle.knowledge, *args, **kwargs)


def discover_principles(method, *args, **kwargs):
    """Run a supplied investigation returning explicit candidate Principles.

    The caller supplies observations/acquisitions and evidence in support.
    Register through the existing practice discovery protocol, then examine.
    """
    if not callable(method):
        raise TypeError("Expected discovery method")
    candidates = tuple(method(*args, **kwargs))
    if any(not isinstance(p, Principle) for p in candidates):
        raise TypeError("Discovery must return explicit Principle candidates")
    if len({p.id for p in candidates}) != len(candidates):
        raise ValueError("Duplicate candidate identity")
    return candidates
