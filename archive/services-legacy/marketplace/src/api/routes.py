"""
REST API routes for Huayan Model Marketplace Service.

Endpoints
---------
- POST   /api/v1/models/publish        — Publish a model (multipart upload)
- GET    /api/v1/models                 — List all published models
- GET    /api/v1/models/{id}            — Get single model metadata
- GET    /api/v1/models/{id}/download   — Download model file
- DELETE /api/v1/models/{id}            — Delete a published model
- GET    /api/v1/health                 — Health check
"""

from __future__ import annotations

import logging
from typing import Any

from fastapi import APIRouter, HTTPException, UploadFile
from fastapi.responses import FileResponse

from src.storage import local_storage

logger = logging.getLogger(__name__)

router = APIRouter(prefix="/api/v1")


# ── health ─────────────────────────────────────────────────────────


@router.get("/health")
async def health() -> dict[str, Any]:
    return {
        "status": "ok",
        "service": "huayan-marketplace",
        "version": "0.7.1.0",
        "models_published": len(local_storage.list_models()),
    }


# ── publish ────────────────────────────────────────────────────────


@router.post("/models/publish")
async def publish_model(
    file: UploadFile,
    name: str = "",
    version: str = "1.0",
    description: str = "",
    input_description: str = "",
    output_description: str = "",
) -> dict[str, Any]:
    """Upload and publish a model file.

    The file is sent as ``multipart/form-data``.  Optional metadata fields
    are passed as form fields alongside the file.
    """
    if not file.filename:
        raise HTTPException(status_code=400, detail="No file provided")

    file_bytes = await file.read()
    if not file_bytes:
        raise HTTPException(status_code=400, detail="Empty file")

    meta = local_storage.publish_model(
        file.filename,
        file_bytes,
        name=name,
        version=version,
        description=description,
        input_description=input_description,
        output_description=output_description,
    )
    return {"success": True, "model": meta}


# ── list ───────────────────────────────────────────────────────────


@router.get("/models")
async def list_models() -> dict[str, Any]:
    """Return all published models with metadata."""
    models = local_storage.list_models()
    return {"models": models, "total": len(models)}


# ── get single model ───────────────────────────────────────────────


@router.get("/models/{model_id}")
async def get_model(model_id: str) -> dict[str, Any]:
    meta = local_storage.get_model(model_id)
    if meta is None:
        raise HTTPException(
            status_code=404, detail=f"Model '{model_id}' not found"
        )
    return {"model": meta}


# ── download ───────────────────────────────────────────────────────


@router.get("/models/{model_id}/download")
async def download_model(model_id: str):
    """Download the model file for *model_id*."""
    meta = local_storage.get_model(model_id)
    if meta is None:
        raise HTTPException(
            status_code=404, detail=f"Model '{model_id}' not found"
        )

    file_path = local_storage.get_model_file_path(model_id)
    if file_path is None or not file_path.exists():
        raise HTTPException(
            status_code=404,
            detail=f"Model file for '{model_id}' not found on disk",
        )

    return FileResponse(
        path=str(file_path),
        filename=meta.get("filename", "model.pkl"),
        media_type="application/octet-stream",
    )


# ── delete ─────────────────────────────────────────────────────────


@router.delete("/models/{model_id}")
async def delete_model(model_id: str) -> dict[str, Any]:
    ok = local_storage.delete_model(model_id)
    if not ok:
        raise HTTPException(
            status_code=404, detail=f"Model '{model_id}' not found"
        )
    return {"success": True, "deleted_id": model_id}
