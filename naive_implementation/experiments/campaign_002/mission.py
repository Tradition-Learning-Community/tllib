"""Campaign 002: visual domain and open classification enterprise."""
from dataclasses import dataclass, field
from functools import partial
import hashlib
import numpy as np
from scipy import ndimage as ndi
from tl_experimental import Mission


def image(x):
    x = np.asarray(x)
    if x.ndim not in (2, 3) or min(x.shape[:2]) < 4 or (
            x.ndim == 3 and x.shape[2] not in (1, 3)):
        raise ValueError("Expected image")
    x = x.astype(float) / 255 if x.dtype == np.uint8 else x.astype(float)
    if not np.isfinite(x).all() or x.min() < 0 or x.max() > 1:
        raise ValueError("Expected normalized image or uint8")
    return x


def foreground(x):
    # Fashion-MNIST black-background adapter, not a universal segmentation.
    x = image(x)
    b = (x if x.ndim == 2 else x.max(axis=2)) > 0
    if not b.any():
        raise ValueError("Nonempty foreground required")
    return b


def crop(b):
    r, c = np.where(b)
    return b[r.min():r.max()+1, c.min():c.max()+1]


def geometry(x):
    b = foreground(x)
    q = crop(b)
    h, w = q.shape
    return np.array([b.mean(), w/h, 1-np.mean(q != q[:, ::-1])])


def structure(x):
    q = crop(foreground(x))
    return np.concatenate([np.interp(np.linspace(0, 1, 28),
        np.linspace(0, 1, len(v)), v) for v in (q.mean(0), q.mean(1))])


def topology(x):
    b = foreground(x)
    fg = ndi.generate_binary_structure(2, 1)
    bg = ndi.generate_binary_structure(2, 2)
    holes = ndi.binary_fill_holes(b, structure=bg) & ~b
    return np.array([ndi.label(b, structure=fg)[1],
                     ndi.label(holes, structure=bg)[1]])


def appearance(x):
    x = image(x)
    b = foreground(x)
    gray = x if x.ndim == 2 else x.mean(axis=2)
    return np.array([gray[b].mean(), gray[b].std(),
        np.abs(ndi.sobel(gray, axis=0))[b].mean(),
        np.abs(ndi.sobel(gray, axis=1))[b].mean()])


def composition(x):
    q = crop(foreground(x))
    h, w = q.shape
    rr, cc = np.arange(h)*4//h, np.arange(w)*4//w
    return np.array([q[np.ix_(rr == i, cc == j)].mean()
        if (rr == i).any() and (cc == j).any() else 0.
        for i in range(4) for j in range(4)])


@dataclass
class ImagePopulation:
    evidence: dict = field(default_factory=dict)

    @staticmethod
    def key(x):
        x = image(x)
        return x.shape, hashlib.sha256(x.astype("<f8").tobytes()).hexdigest()

    def register(self, x, belongs, source):
        if type(belongs) is not bool or not source:
            raise ValueError("Explicit evidence required")
        key = self.key(x)
        if key in self.evidence and self.evidence[key][0] != belongs:
            raise ValueError("Conflicting evidence")
        self.evidence[key] = (belongs, source)

    def membership(self, x):
        try:
            key = self.key(x)
        except (ValueError, TypeError):
            return False
        return self.evidence.get(key, (None, None))[0]


@dataclass(frozen=True)
class Classification:
    # None leaves the mission category set open; work may supply categories.
    categories: tuple | None = None

    def partition(self, images, candidate):
        groups = {}
        for i, x in enumerate(images):
            k = candidate(image(x))
            if self.categories is not None and k not in self.categories:
                raise ValueError("Candidate outside work categories")
            groups.setdefault(k, []).append(i)
        return {k: np.asarray(v, dtype=int) for k, v in groups.items()}

    def agreement(self, images, labels, candidate):
        if len(images) != len(labels) or not len(images):
            raise ValueError("Aligned nonempty sample required")
        return float(np.mean([candidate(image(x)) == y for x, y in zip(images, labels)]))


def brightness(x, factor):
    if not 0 < factor <= 1:
        raise ValueError("Expected positive attenuation without clipping")
    return image(x) * factor


def color_invariance(candidate, x, transform):
    # Caller supplies a transformation judged category-preserving.
    return np.array_equal(candidate(image(x)), candidate(image(transform(image(x)))))


def build_mission(population=None):
    if population is None:
        population = ImagePopulation()
    mission = Mission().define_domain(population).define_enterprise(Classification())
    for operator in (geometry, structure, topology, appearance, composition):
        mission = mission.add_property(operator)
    return mission.add_constraint(color_invariance)
