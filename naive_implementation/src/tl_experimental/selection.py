"""Reusable local selection policies; no scientific qualification."""
from itertools import islice
from math import ceil
from .objects import Message


def available(system, actor, kind):
    ids = {a.object_id for a in system.associations if a.actor_id == actor.id}
    return tuple(obj for obj in system.objects if obj.id in ids and isinstance(obj, kind))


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
