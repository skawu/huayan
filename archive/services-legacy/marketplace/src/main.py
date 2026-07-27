"""
Huayan Model Marketplace Service — FastAPI application entry point.

Usage
-----
Direct:
    python -m src.main

Or via uvicorn:
    uvicorn src.main:app --host 0.0.0.0 --port 8084
"""

from __future__ import annotations

import logging
import signal
import sys

import uvicorn
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from src.config import settings
from src.api.routes import router

# ── logging ───────────────────────────────────────────────────────

logging.basicConfig(
    level=getattr(logging, settings.log_level.upper(), logging.INFO),
    format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    datefmt="%Y-%m-%dT%H:%M:%S",
)
logger = logging.getLogger(__name__)

# ── FastAPI app ───────────────────────────────────────────────────

app = FastAPI(
    title="Huayan Model Marketplace Service",
    version="0.7.1.0",
    description="Model marketplace for publishing, listing, and downloading ML models on the Huayan platform.",
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(router)


# ── lifecycle events ──────────────────────────────────────────────

@app.on_event("startup")
async def startup() -> None:
    logger.info(
        "Huayan Model Marketplace Service starting — %s:%s",
        settings.host,
        settings.port,
    )
    from src.storage.local_storage import _ensure_storage_dirs
    _ensure_storage_dirs()


@app.on_event("shutdown")
async def shutdown() -> None:
    logger.info("Shutting down Huayan Model Marketplace Service")


# ── direct entry point ────────────────────────────────────────────

def main() -> None:
    uvicorn.run(
        "src.main:app",
        host=settings.host,
        port=settings.port,
        log_level=settings.log_level.lower(),
        reload=False,
    )


if __name__ == "__main__":
    main()
