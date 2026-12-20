"""Reusable local selection policies; no scientific qualification."""
from itertools import islice
from math import ceil
from .objects import Message


def available(system, actor, kind):
    return system.objects_for(actor.id, kind)


def batches(message, *, size=None, fraction=None):
    if not isinstance(message, Message):
        raise TypeError("Expected Message")
    if (size is None) == (fraction is None):
        raise ValueError("Specify size or fraction")
    if fraction is not None:
        if not 0 < fraction <= 1:
            raise ValueError("Invalid fraction")
        size = max(1, ceil(len(message.content) * fraction))
    if not isinstance(size, int) or size < 1:
        raise ValueError("Positive integer batch size required")
    rows = iter(message.content)
    while chunk := tuple(islice(rows, size)):
        yield Message(chunk, source=message.id)


def select(message, predicate):
    """Select row-oriented content using an application predicate."""
    return _derived(message, (row for row in message.content if predicate(row)))


def _derived(message, rows):
    if not isinstance(message, Message):
        raise TypeError("Expected Message")
    return Message(tuple(rows), source=message.id)


def group_by(message, key):
    """Partition rows by a caller-defined hashable key, preserving row order."""
    if not isinstance(message, Message):
        raise TypeError("Expected Message")
    groups = {}
    for row in message.content:
        groups.setdefault(key(row), []).append(row)
    return {k: _derived(message, rows) for k, rows in groups.items()}


def sort(message, key, *, reverse=False):
    return _derived(message, sorted(message.content, key=key, reverse=reverse))


def shuffle(message, *, seed=None):
    from random import Random
    rows = list(message.content)
    Random(seed).shuffle(rows)
    return _derived(message, rows)


def sample(message, size, *, seed=None):
    """Sample without replacement; never silently duplicate observations."""
    from random import Random
    return _derived(message, Random(seed).sample(list(message.content), size))


def transform(message, operation):
    """Apply a supplied row operation; caller preserves observation provenance."""
    return _derived(message, (operation(row) for row in message.content))
