"""Initial knowledge supplied to M0; no structural equivalence rule supplied."""
from dataclasses import dataclass
import numpy as np
from tl_experimental import Principle


@dataclass(frozen=True)
class Invariance:
    family: str

    def examine(self, candidate, original, transformed, *, admissible):
        # Admissibility must be supplied independently of candidate agreement.
        if admissible is not True:
            return None
        return bool(np.array_equal(candidate(original), candidate(transformed)))

    def residual(self, predict, original, transformed, *, admissible):
        """Backend-native difference, retaining gradients if supported."""
        if admissible is not True:
            raise ValueError("Admissibility not established")
        a, b = predict(original), predict(transformed)
        if a.shape != b.shape:
            raise ValueError("Incompatible prediction shapes")
        return a - b


def initial_principles():
    return tuple(Principle(Invariance(family)) for family in
                 ("chromatic", "translation", "scale"))


def examine_invariance(knowledge, *args, **kwargs):
    return knowledge.examine(*args, **kwargs)


def invariance_residual(knowledge, *args, **kwargs):
    return knowledge.residual(*args, **kwargs)
