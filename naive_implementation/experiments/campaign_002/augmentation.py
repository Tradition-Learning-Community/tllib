"""Campaign-specific transformations; labels retained only after explicit admission."""
from functools import partial
import numpy as np
from scipy import ndimage
from tl_experimental import derive_observations


def recolor(row, *, colors):
    x, label = row
    x = np.asarray(x)
    if x.ndim != 2 or x.dtype != np.uint8:
        raise ValueError("Expected grayscale uint8 source")
    for color in colors:
        c = np.asarray(color, dtype=float)
        if c.shape != (3,) or not np.isfinite(c).all() or (c < 0).any() or (c > 1).any() or not c.any():
            raise ValueError("Expected nonzero RGB multipliers in [0,1]")
        yield (np.rint(x[..., None]*c).astype(np.uint8), label)


def translate(row, *, shifts):
    x, label = row
    for dy, dx in shifts:
        if int(dy) != dy or int(dx) != dx:
            raise ValueError("Expected integer shifts")
        offsets = (dy, dx) + (0,)*(x.ndim-2)
        yield (ndimage.shift(x, offsets, order=0, mode="constant", cval=0), label)


def translation_admissible(knowledge, original, candidate):
    if knowledge.family != "translation":
        return False
    x, y = original
    z, k = candidate
    a = x > 0 if x.ndim == 2 else (x > 0).any(axis=-1)
    b = z > 0 if z.ndim == 2 else (z > 0).any(axis=-1)
    return bool(y == k and a.any() and a.sum() == b.sum())


def derive_translations(principle, observations, shifts):
    return derive_observations(principle, observations,
        partial(translate, shifts=tuple(shifts)), translation_admissible,
        operation_name="integer_translation_no_foreground_loss")


def derive_colors(principle, observations, colors, admissible):
    # RGB output requires compatible model and independently supplied admission.
    if principle.knowledge.family != "chromatic":
        raise ValueError("Chromatic principle required")
    return derive_observations(principle, observations,
        partial(recolor, colors=tuple(colors)), admissible,
        operation_name="grayscale_to_rgb_recolor")
