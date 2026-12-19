"""Minimal explicit separation of temporary and durable experiment files."""
from pathlib import Path
from tempfile import TemporaryDirectory


class Workspace:
    def __init__(self, root):
        self.root = Path(root)
        self.root.mkdir(parents=True, exist_ok=True)
        self._temporary = TemporaryDirectory(prefix="tl-")
        self.temp = Path(self._temporary.name)

    def close(self):
        self._temporary.cleanup()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
