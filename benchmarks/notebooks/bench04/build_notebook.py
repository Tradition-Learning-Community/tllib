"""Regenerate the executed comparison notebook from the active measured evidence."""

import runpy
import sys
from pathlib import Path

if __name__ == "__main__":
    directory = Path(__file__).resolve().parent
    sys.argv = [sys.argv[0], "--bench", "04", "--directory", str(directory)]
    runpy.run_path(
        str(directory.parents[2] / "tools/m01_benchmark_notebooks.py"), run_name="__main__"
    )
