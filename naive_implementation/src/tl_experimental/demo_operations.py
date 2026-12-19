"""Small deterministic operations for technical tests, not TL evidence."""
def mean(data, config):
    values = data["observations"]
    return sum(values) / len(values) + config.get("offset", 0)


def fail(data, config):
    raise ValueError("Demonstration failure")
