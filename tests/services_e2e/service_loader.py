"""
Helper to load Huayan service FastAPI apps for E2E contract tests.

Avoids the PEP 420 namespace-package collision between the project root
``src/`` (C++ sources) and service ``src`` packages by loading modules
via absolute file path. Each call modifies ``sys.path`` temporarily and
restores it afterwards to avoid state pollution between test files.
"""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path


def _project_root() -> Path:
    """Return the Huayan repository root."""
    return Path(__file__).resolve().parents[2]


_LOADED: dict[str, object] = {}


def load_service_main(service_dir: str) -> object:
    """Load a service's ``main.py`` by absolute file path.

    Returns the loaded module (which contains ``app``, ``storage``, etc.).

    The loader registers the service root on ``sys.path`` so its internal
    imports (``from src.config import settings``) resolve correctly,
    removes the project root to avoid the ``src/`` namespace shadowing,
    and purges any cached ``src`` namespace package.

    ``sys.path`` is restored to its original state after loading to
    prevent state pollution between test files.
    """
    if service_dir in _LOADED:
        return _LOADED[service_dir]

    root = _project_root()
    main_path = root / "services" / service_dir / "src" / "main.py"

    # Save original state so we can restore it
    original_path = list(sys.path)
    project_root_str = str(root)

    # Register service root so ``from src.xxx import yyy`` works inside main.py
    svc_root = str(root / "services" / service_dir)
    sys.path.insert(0, svc_root)

    # Remove project root to avoid the ``src/`` namespace shadowing
    sys.path = [p for p in sys.path if p != project_root_str]

    # Purge any stale ``src`` namespace package cached from root ``src/``
    sys.modules.pop("src", None)
    for k in list(sys.modules):
        if k.startswith("src."):
            del sys.modules[k]

    spec = importlib.util.spec_from_file_location(
        f"huayan_service_{service_dir.replace('/', '_')}",
        str(main_path),
    )
    mod = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = mod
    spec.loader.exec_module(mod)

    # Restore sys.path to avoid polluting subsequent test files
    sys.path[:] = original_path

    _LOADED[service_dir] = mod
    return mod
