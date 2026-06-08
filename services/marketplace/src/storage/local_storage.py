"""
Local filesystem model storage with JSON metadata index.

Architecture
------------
Models are stored on the local filesystem at ``model_storage_path``::

    <storage_path>/
        index.json              # Metadata index (all models)
        <model_id>/
            model.pkl           # The serialised model file
            metadata.json       # Per-model metadata (redundant copy)

The ``index.json`` file is the single source of truth for model listings.
Per-model ``metadata.json`` files provide redundancy and enable safe
individual model deletion.

Thread safety is achieved via a file-level lock (fcntl) on the index file
for write operations.  Read operations are lock-free.
"""

from __future__ import annotations

import fcntl
import json
import logging
import shutil
import uuid
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from src.config import settings

logger = logging.getLogger(__name__)

# ── helpers ────────────────────────────────────────────────────────

_ID_FIELD = "id"
_NAME_FIELD = "name"
_VERSION_FIELD = "version"
_DESCRIPTION_FIELD = "description"
_INPUT_DESC_FIELD = "input_description"
_OUTPUT_DESC_FIELD = "output_description"
_FILENAME_FIELD = "filename"
_FILE_SIZE_FIELD = "file_size"
_CREATED_AT_FIELD = "created_at"
_UPDATED_AT_FIELD = "updated_at"


def _now_iso() -> str:
    return datetime.now(timezone.utc).isoformat()


def _generate_id(name: str) -> str:
    """Generate a human-readable slug from *name* with a short UUID suffix."""
    safe = "".join(c if c.isalnum() or c in ("-", "_") else "_" for c in name)
    short_id = uuid.uuid4().hex[:8]
    return f"{safe}-{short_id}"


def _ensure_storage_dirs() -> Path:
    p = Path(settings.model_storage_path)
    p.mkdir(parents=True, exist_ok=True)
    return p


def _index_path() -> Path:
    return _ensure_storage_dirs() / "index.json"


def _model_dir(model_id: str) -> Path:
    return _ensure_storage_dirs() / model_id


def _model_file(model_id: str) -> Path:
    return _model_dir(model_id) / "model.pkl"


def _model_metadata_file(model_id: str) -> Path:
    return _model_dir(model_id) / "metadata.json"


# ── index read / write (with file locking for writes) ──────────────


def _read_index() -> dict[str, Any]:
    """Read the full index.  Returns dict with list of models."""
    idx_path = _index_path()
    if not idx_path.exists():
        return {"models": []}
    try:
        raw = idx_path.read_text(encoding="utf-8")
        return json.loads(raw)
    except (json.JSONDecodeError, OSError):
        logger.exception("Failed to read index, returning empty")
        return {"models": []}


def _write_index(idx: dict[str, Any]) -> None:
    """Atomically write index under a file lock."""
    idx_path = _index_path()
    tmp = idx_path.with_suffix(".tmp")
    tmp.write_text(
        json.dumps(idx, indent=2, ensure_ascii=False), encoding="utf-8"
    )
    tmp.replace(idx_path)


def _lock_and_write_index(idx: dict[str, Any]) -> None:
    """Write index with fcntl file lock (POSIX only)."""
    idx_path = _index_path()
    with open(idx_path, "a") as fh:  # open (or create) for locking
        fcntl.flock(fh, fcntl.LOCK_EX)
        try:
            _write_index(idx)
        finally:
            fcntl.flock(fh, fcntl.LOCK_UN)


# ── public API ─────────────────────────────────────────────────────


def publish_model(
    filename: str,
    file_bytes: bytes,
    *,
    name: str = "",
    version: str = "1.0",
    description: str = "",
    input_description: str = "",
    output_description: str = "",
) -> dict[str, Any]:
    """Store a model file and add its metadata to the index.

    Returns the new model metadata dict (including generated id).
    """
    storage_root = _ensure_storage_dirs()

    # Generate model id
    model_id = _generate_id(name or Path(filename).stem)

    # Create model directory
    mod_dir = _model_dir(model_id)
    mod_dir.mkdir(parents=True, exist_ok=True)

    # Write model file
    pkl_path = _model_file(model_id)
    pkl_path.write_bytes(file_bytes)
    file_size = pkl_path.stat().st_size

    # Build metadata
    now = _now_iso()
    meta: dict[str, Any] = {
        _ID_FIELD: model_id,
        _NAME_FIELD: name or Path(filename).stem,
        _VERSION_FIELD: version,
        _DESCRIPTION_FIELD: description,
        _INPUT_DESC_FIELD: input_description,
        _OUTPUT_DESC_FIELD: output_description,
        _FILENAME_FIELD: filename,
        _FILE_SIZE_FIELD: file_size,
        _CREATED_AT_FIELD: now,
        _UPDATED_AT_FIELD: now,
    }

    # Write per-model metadata (redundant copy)
    _model_metadata_file(model_id).write_text(
        json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8"
    )

    # Update global index
    idx = _read_index()
    idx["models"].append(meta)
    _lock_and_write_index(idx)

    logger.info("Published model '%s' (id=%s, version=%s)", name, model_id, version)
    return meta


def list_models() -> list[dict[str, Any]]:
    """Return all published models (metadata only, no file content)."""
    idx = _read_index()
    return idx.get("models", [])


def get_model(model_id: str) -> dict[str, Any] | None:
    """Get metadata for a single model by id, or None if not found."""
    for m in list_models():
        if m.get(_ID_FIELD) == model_id:
            return m
    return None


def get_model_file_path(model_id: str) -> Path | None:
    """Return the filesystem path to a published model file, or None."""
    pkl = _model_file(model_id)
    return pkl if pkl.exists() else None


def delete_model(model_id: str) -> bool:
    """Remove a model from the index and delete its files.

    Returns True if the model existed and was deleted.
    """
    idx = _read_index()
    before = len(idx["models"])
    idx["models"] = [m for m in idx["models"] if m.get(_ID_FIELD) != model_id]
    if len(idx["models"]) == before:
        return False

    # Remove model directory
    mod_dir = _model_dir(model_id)
    if mod_dir.exists():
        shutil.rmtree(mod_dir)

    _lock_and_write_index(idx)
    logger.info("Deleted model id=%s", model_id)
    return True
