"""
REST API routes for Huayan AI Service.

Endpoints
---------
- GET  /api/v1/health                   — Health check
- POST /api/v1/predict                  — Input features → prediction
- POST /api/v1/models/load              — Load a model from disk
- POST /api/v1/models/from-marketplace  — Load a model from marketplace
- POST /api/v1/models/unload            — Unload a model by name
- GET  /api/v1/models                   — List loaded models
"""

from __future__ import annotations

import logging
from datetime import datetime, timezone
from typing import Any

from fastapi import APIRouter, HTTPException
from pydantic import BaseModel, Field

from src.ml.model_manager import model_manager
from src.mqtt.mqtt_client import ai_mqtt_client
from src.mqtt.tag_mapper import tag_mapper
from src.marketplace_client import marketplace_client

logger = logging.getLogger(__name__)

router = APIRouter(prefix="/api/v1")


# ── request / response models ─────────────────────────────────────

class PredictRequest(BaseModel):
    features: list[float] = Field(
        ..., description="Feature vector for the model",
    )
    model_name: str = Field(
        default="iris_classifier", description="Model to use for prediction",
    )


class PredictResponse(BaseModel):
    prediction: int
    probabilities: list[float]
    model: str
    timestamp: str


class LoadModelRequest(BaseModel):
    name: str = Field(..., description="Name to register the model under")
    path: str = Field(..., description="Filesystem path to the model file")


class LoadModelResponse(BaseModel):
    success: bool
    model: dict[str, Any] | None = None
    error: str | None = None


class FromMarketplaceRequest(BaseModel):
    marketplace_id: str = Field(
        ..., description="Model ID on the marketplace",
    )
    name: str = Field(
        default="", description="Name to register locally (defaults to marketplace name)",
    )


class UnloadModelRequest(BaseModel):
    name: str = Field(..., description="Name of the model to unload")


class UnloadModelResponse(BaseModel):
    success: bool
    error: str | None = None


class ModelsListItem(BaseModel):
    name: str
    path: str | None
    loaded_at: str


class HealthResponse(BaseModel):
    status: str
    uptime: str | None = None
    mqtt_connected: bool
    models_loaded: int


# ── routes ────────────────────────────────────────────────────────

@router.get("/health", response_model=HealthResponse)
async def health() -> HealthResponse:
    return HealthResponse(
        status="ok",
        mqtt_connected=ai_mqtt_client.connected,
        models_loaded=len(model_manager.list_models()),
    )


@router.post("/predict", response_model=PredictResponse)
async def predict(req: PredictRequest) -> PredictResponse:
    model_rec = model_manager.get(req.model_name)
    if model_rec is None:
        raise HTTPException(
            status_code=404,
            detail=f"Model '{req.model_name}' not loaded",
        )

    if not req.features:
        raise HTTPException(status_code=400, detail="Empty feature vector")

    try:
        pred, proba = model_rec.predict(req.features)
    except Exception as exc:
        raise HTTPException(status_code=500, detail=str(exc))

    return PredictResponse(
        prediction=pred,
        probabilities=proba,
        model=req.model_name,
        timestamp=datetime.now(timezone.utc).isoformat(),
    )


@router.post("/models/load", response_model=LoadModelResponse)
async def load_model(req: LoadModelRequest) -> LoadModelResponse:
    rec = model_manager.load(req.name, req.path)
    if rec is None:
        return LoadModelResponse(
            success=False,
            error=f"Failed to load model '{req.name}' from {req.path}",
        )
    return LoadModelResponse(
        success=True,
        model={
            "name": rec.name,
            "path": rec.path,
            "loaded_at": rec.loaded_at,
        },
    )


@router.post("/models/from-marketplace", response_model=LoadModelResponse)
async def load_model_from_marketplace(
    req: FromMarketplaceRequest,
) -> LoadModelResponse:
    """Download a model from the marketplace and load it into the model manager."""
    try:
        tmp_path, meta = marketplace_client.download_to_temp(req.marketplace_id)
    except ValueError as exc:
        return LoadModelResponse(success=False, error=str(exc))
    except Exception as exc:
        logger.exception("Failed to download from marketplace")
        return LoadModelResponse(
            success=False,
            error=f"Marketplace download failed: {exc}",
        )

    name = req.name or meta.get("name", req.marketplace_id)
    rec = model_manager.load(name, str(tmp_path))
    if rec is None:
        return LoadModelResponse(
            success=False,
            error=f"Failed to load marketplace model '{name}'",
        )
    return LoadModelResponse(
        success=True,
        model={
            "name": rec.name,
            "path": rec.path,
            "loaded_at": rec.loaded_at,
            "marketplace_id": req.marketplace_id,
        },
    )


@router.post("/models/unload", response_model=UnloadModelResponse)
async def unload_model(req: UnloadModelRequest) -> UnloadModelResponse:
    ok = model_manager.unload(req.name)
    if not ok:
        return UnloadModelResponse(
            success=False,
            error=f"Model '{req.name}' not found or is protected",
        )
    return UnloadModelResponse(success=True)


@router.get("/models", response_model=list[ModelsListItem])
async def list_models() -> list[ModelsListItem]:
    return [ModelsListItem(**m) for m in model_manager.list_models()]
