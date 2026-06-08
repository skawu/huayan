"""
Marketplace client for the AI inference service.

Provides a simple client to download models from the Huayan Model Marketplace
and load them into the local model manager.
"""

from __future__ import annotations

import json
import logging
import tempfile
from pathlib import Path
from typing import Any

from src.config import settings

logger = logging.getLogger(__name__)


class MarketplaceClient:
    """HTTP client for interacting with the model marketplace service."""

    def __init__(self, base_url: str | None = None) -> None:
        self.base_url = (base_url or "http://localhost:8084").rstrip("/")

    # ── internal request helper ────────────────────────────────────

    def _request(
        self,
        method: str,
        path: str,
        headers: dict[str, str] | None = None,
    ) -> dict[str, Any] | bytes:
        import urllib.error
        import urllib.request

        url = f"{self.base_url}{path}"
        req = urllib.request.Request(url, headers=headers or {}, method=method)
        try:
            with urllib.request.urlopen(req) as resp:
                data = resp.read()
                # If JSON content, parse it
                ctype = resp.headers.get("Content-Type", "")
                if "application/json" in ctype or path == "/api/v1/models":
                    return json.loads(data.decode("utf-8"))
                return data
        except urllib.error.HTTPError as e:
            body = e.read().decode("utf-8")
            logger.error("Marketplace HTTP %s: %s", e.code, body)
            raise
        except urllib.error.URLError as e:
            logger.error("Marketplace connection error: %s", e.reason)
            raise

    # ── public API ─────────────────────────────────────────────────

    def list_models(self) -> list[dict[str, Any]]:
        """List models available on the marketplace."""
        result = self._request("GET", "/api/v1/models")
        if isinstance(result, dict):
            return result.get("models", [])
        return []

    def get_model(self, model_id: str) -> dict[str, Any] | None:
        """Get metadata for a single model by ID."""
        try:
            result = self._request("GET", f"/api/v1/models/{model_id}")
            if isinstance(result, dict):
                return result.get("model")
            return None
        except Exception:
            return None

    def download_to_path(self, model_id: str, dest: str | Path) -> Path:
        """Download a model file from marketplace to a local path.

        Returns the path to the downloaded file.
        """
        dest_path = Path(dest)
        data = self._request("GET", f"/api/v1/models/{model_id}/download")
        if isinstance(data, dict):
            raise RuntimeError(
                f"Expected binary data, got JSON: {data}"
            )
        dest_path.write_bytes(data)
        logger.info(
            "Downloaded model '%s' to %s (%d bytes)",
            model_id,
            dest_path,
            len(data),
        )
        return dest_path

    def download_to_temp(self, model_id: str) -> tuple[Path, dict[str, Any]]:
        """Download a model to a temporary file and return (path, metadata)."""
        meta = self.get_model(model_id)
        if meta is None:
            raise ValueError(f"Model '{model_id}' not found on marketplace")

        suffix = Path(meta.get("filename", "model.pkl")).suffix or ".pkl"
        fd, tmp_path = tempfile.mkstemp(suffix=suffix)
        import os
        os.close(fd)

        downloaded = self.download_to_path(model_id, tmp_path)
        return downloaded, meta


# Singleton
marketplace_client = MarketplaceClient()
