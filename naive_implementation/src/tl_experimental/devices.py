"""Backend-specific automatic device selection, not a global hardware mandate."""
from importlib import import_module


def select_device(backend):
    if backend == "torch":
        torch = import_module("torch")
        return "cuda" if torch.cuda.is_available() else "cpu"
    if backend == "tensorflow":
        tf = import_module("tensorflow")
        if tf.config.list_logical_devices("GPU"):
            return "/GPU:0"
        if tf.config.list_logical_devices("TPU"):
            return "/TPU:0"
        return "/CPU:0"
    if backend == "jax":
        jax = import_module("jax")
        devices = jax.devices()
        return next((d for d in devices if d.platform == "gpu"),
                    next((d for d in devices if d.platform == "tpu"), devices[0]))
    if backend in ("python", "sklearn", "numpy", "scipy"):
        return "cpu"
    raise ValueError("Unknown numerical backend")
