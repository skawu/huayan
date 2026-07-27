"""
Huayan V0.5.x — Python service E2E test fixtures.

Shared setup for AI, History, Marketplace, and MES service E2E tests.
Uses FastAPI TestClient — no running infrastructure required.
"""
from __future__ import annotations

import importlib.util
import sys
from pathlib import Path
from unittest.mock import AsyncMock, MagicMock, patch

import pytest


# ── Service module loader ────────────────────────────────────────────────

_LOADED_SERVICE_MODULES: dict[str, object] = {}


def _project_root() -> Path:
    """Return the Huayan repository root."""
    return Path(__file__).resolve().parents[3]


def load_service_main(service_dir: str) -> object:
    """Load a service's ``main.py`` by absolute file path.

    Returns the loaded module (which contains ``app``, ``storage``, etc.).

    The loader bypasses Python's module name resolution, avoiding the PEP 420
    namespace-package collision between the project root ``src/`` (C++ sources)
    and service ``src`` packages.
    """
    if service_dir in _LOADED_SERVICE_MODULES:
        return _LOADED_SERVICE_MODULES[service_dir]

    root = _project_root()
    main_path = root / "services" / service_dir / "src" / "main.py"

    # Put the service root on sys.path so internal imports
    # (``from src.config import settings``) resolve correctly.
    svc_root = str(root / "services" / service_dir)
    if svc_root not in sys.path:
        sys.path.insert(0, svc_root)

    # Remove the project root from sys.path — its ``src/`` directory
    # shadows the service ``src`` package as a PEP 420 namespace package.
    sys.path = [p for p in sys.path if p != str(root)]

    # Purge any cached ``src`` namespace package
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

    _LOADED_SERVICE_MODULES[service_dir] = mod
    return mod


# ── Mock factories ────────────────────────────────────────────────────


@pytest.fixture
def mock_success_response():
    """Return a standard success dict."""
    return {"success": True}


@pytest.fixture
def mock_error_response():
    """Return a standard error dict."""
    return {"success": False, "error": "test error", "code": 500}
