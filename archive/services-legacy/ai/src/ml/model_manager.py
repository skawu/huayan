"""
Model lifecycle management.

Provides a registry of loaded models (keyed by name) with load / unload /
list / predict operations.  The demo iris model is pre-loaded at startup.
"""

from __future__ import annotations

import logging
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import joblib
import numpy as np
import numpy.typing as npt

from src.config import settings
from src.ml.demo_model import demo_model, MODEL_NAME

logger = logging.getLogger(__name__)


class ModelRecord:
    """Holds metadata and the actual model object."""

    def __init__(self, name: str, model: Any, path: str | None = None) -> None:
        self.name = name
        self.model = model
        self.path = path
        self.loaded_at = datetime.now(timezone.utc).isoformat()

    def predict(self, features: npt.ArrayLike) -> tuple[int, list[float]]:
        arr = np.asarray(features, dtype=np.float64).reshape(1, -1)
        pred: int = int(self.model.predict(arr)[0])
        proba: list[float] = self.model.predict_proba(arr)[0].tolist()
        return pred, proba


class ModelManager:
    """Thread-safe (for sync predict calls) model registry."""

    def __init__(self) -> None:
        self._models: dict[str, ModelRecord] = {}
        self._preload_demo()

    # ── public API ────────────────────────────────────────────────

    def list_models(self) -> list[dict[str, Any]]:
        return [
            {
                "name": rec.name,
                "path": rec.path,
                "loaded_at": rec.loaded_at,
            }
            for rec in self._models.values()
        ]

    def get(self, name: str) -> ModelRecord | None:
        return self._models.get(name)

    def load(self, name: str, path: str) -> ModelRecord | None:
        """Load a model from *path* and register it as *name*."""
        if name in self._models:
            logger.warning("Model '%s' already loaded — refusing duplicate", name)
            return None

        resolved = Path(path)
        if not resolved.exists():
            logger.error("Model file not found: %s", resolved)
            return None

        try:
            model_obj = joblib.load(resolved)
            # Basic sanity — must have predict / predict_proba
            if not callable(getattr(model_obj, "predict", None)):
                logger.error("Object at %s has no predict() method", resolved)
                return None
            rec = ModelRecord(name, model_obj, str(resolved))
            self._models[name] = rec
            logger.info("Model '%s' loaded from %s", name, resolved)
            return rec
        except Exception:
            logger.exception("Failed to load model from %s", resolved)
            return None

    def unload(self, name: str) -> bool:
        if name not in self._models:
            return False
        # Never unload the built-in demo model
        if name == MODEL_NAME:
            logger.warning("Cannot unload built-in demo model '%s'", name)
            return False
        del self._models[name]
        logger.info("Model '%s' unloaded", name)
        return True

    # ── internals ─────────────────────────────────────────────────

    def _preload_demo(self) -> None:
        self._models[MODEL_NAME] = ModelRecord(
            MODEL_NAME, demo_model, path=None
        )
        logger.info("Demo model '%s' pre-loaded", MODEL_NAME)


# Singleton
model_manager = ModelManager()
