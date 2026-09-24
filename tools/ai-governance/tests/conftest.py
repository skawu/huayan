"""Explicit repository-root binding for governance tests.

Production transport must never infer cwd. The test harness supplies a concrete
checkout root through the same Host environment input so legacy transport-policy
fixtures remain deterministic while exercising the root-bound public seam.
"""
from __future__ import annotations

import os
from pathlib import Path

_REPO_ROOT = Path(__file__).resolve().parents[3]
os.environ.setdefault("HUAYAN_ADS_REPO_ROOT", str(_REPO_ROOT))
