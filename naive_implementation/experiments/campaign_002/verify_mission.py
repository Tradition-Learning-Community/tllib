"""Run with installed tl_experimental: python verify_mission.py prepared.npz."""
import sys
import pickle
import numpy as np
from functools import partial
from .mission import build_mission, brightness, Classification


def constant_candidate(x):
    return 0


def verify(path):
    mission = build_mission()
    with np.load(path) as data:
        ids = data["train_indices"]
        labels = data["labels"]
        ids = np.concatenate([ids[labels[ids] == k][:10] for k in range(10)])
        assert len(ids) == 100
        images = data["images"][ids]
        for i, x in zip(ids, images):
            mission.population.register(x, True, f"training:{i}")
        values = np.stack([np.concatenate(mission.characterize(x)) for x in images])
        assert values.shape == (100, 81)
        assert np.isfinite(values).all()
        assert all(mission.membership(x) is True for x in images)
        assert mission.membership(np.zeros((28, 28))) is None
        assert mission.membership(np.zeros(28)) is False
        restored = pickle.loads(pickle.dumps(mission))
        assert np.array_equal(np.concatenate(restored.characterize(images[0])), values[0])
        assert mission.examine(constant_candidate, images[0], partial(brightness, factor=.8)) == (True,)
        work = Classification(tuple(range(10)))
        assert work.agreement(images, labels[ids], constant_candidate) == .1
        assert len(work.partition(images, constant_candidate)[0]) == 100
    print("100 training observations; 8100 finite values; membership, persistence and candidate examination checked.")
    print("Constant candidate is a technical control, not a learned solution.")


if __name__ == "__main__":
    verify(sys.argv[1])
