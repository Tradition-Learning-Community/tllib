"""Small deterministic operations for technical tests, not TL evidence."""
def mean(data, config):
    values = data["observations"]
    return sum(values) / len(values) + config.get("offset", 0)


def fail(data, config):
    raise ValueError("Demonstration failure")


def informed_mean(data, config):
    result = mean(data, config)
    for content in config.get("tl_contents", ()):
        from .objects import Principle
        if isinstance(content, Principle):
            result += content.knowledge
    return result
