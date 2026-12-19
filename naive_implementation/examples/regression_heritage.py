"""Small regression example: produce, examine and reuse numerical content."""
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np

from tl_experimental import (
    Budget, Disciple, Master, Mission, OperationRef, PracticalFramework,
    Practice, PracticeInstance, Problem, Resources, TLSystem, Tradition,
    Workspace, realize,
)


def run(root):
    root = Path(root)
    master, producer, successor = Master("M"), Disciple("D1"), Disciple("D2")
    system = TLSystem(Mission("Estimate a relation"), Problem("Unknown response"),
                      master=master, disciples=[producer, successor])
    system.relate(master.id, [producer.id, successor.id])
    practice = Practice(operations=OperationRef("tl_experimental.learning", "fit_predict"),
                        model=OperationRef("sklearn.linear_model", "LinearRegression"))
    system.add_object(practice)
    tradition = Tradition(root / "heritage")
    frame = PracticalFramework(("x_train", "y_train", "x_eval"))
    training = Resources()
    observations = {"x_train": [[0], [1], [2]], "y_train": [1, 3, 5]}
    proposals = [[3], [4], [5]]
    for name, value in {**observations, "x_eval": proposals}.items():
        training.add(name, value)

    with Workspace(root / "work") as workspace:
        first = realize(system, PracticeInstance(practice, producer.id, frame),
                        training, Budget())
        if first.status != "completed":
            raise RuntimeError(first.error)
        # A deliberate production: new pairs estimated at previously unlabelled inputs.
        # They are predictions, not independent observations or the model checkpoint.
        path = workspace.temp / "estimated_pairs.npz"
        np.savez(path, x=proposals, y=first.output["predictions"])
        artifact = tradition.preserve(system, first, path, format="npz",
                                      dependencies=frame.resources,
                                      purpose="Estimated response pairs on unlabelled inputs")

        def examine(item):
            with np.load(tradition.resolve(item.id), allow_pickle=False) as content:
                x, y = content["x"], content["y"]
                # Illustrative study: increasing response, finite compatible pairs.
                accepted = (x.shape == (len(y), 1) and np.isfinite(x).all()
                            and np.isfinite(y).all() and (np.diff(y) > 0).all())
            return {"accepted": bool(accepted), "reason": "finite increasing pairs"}

        tradition.examine(system, artifact.id, master, examine)
        tradition.integrate(system, artifact.id)
        tradition.save()

    # The producer and its runtime inputs are no longer needed.
    system.remove_actor(producer.id)
    for name in frame.resources:
        training.remove(name)
    del first, training
    restored = Tradition.load(tradition.root)
    reuse = Resources()
    with np.load(restored.resolve(artifact.id, integrated_only=True), allow_pickle=False) as pairs:
        reuse.add("x_train", pairs["x"])
        reuse.add("y_train", pairs["y"])
    # Distinct evaluation inputs; neither their responses nor the original
    # observations are provided to the successor.
    reuse.add("x_eval", [[6], [7]])
    second = realize(system, PracticeInstance(practice, successor.id, frame),
                     reuse, Budget())
    return system, restored, artifact, second


if __name__ == "__main__":
    with TemporaryDirectory(prefix="tl-regression-") as directory:
        _, _, artifact, result = run(directory)
        if result.status != "completed":
            raise RuntimeError(result.error)
        print("Reused artifact:", artifact.id)
        print("Successor predictions:", result.output["predictions"])
