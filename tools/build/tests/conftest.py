"""Pytest configuration: ensure the orchestrator package is importable."""

import sys
from pathlib import Path

# tools/build must be on sys.path so `import huayan_build` resolves.
_TOOLS_BUILD = str(Path(__file__).resolve().parents[1])
if _TOOLS_BUILD not in sys.path:
    sys.path.insert(0, _TOOLS_BUILD)

REPO_ROOT = Path(__file__).resolve().parents[3]
