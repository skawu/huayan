"""
Huayan MES Integration Service — FastAPI application entry point.

Usage
-----
Direct:
    python -m src.main

Or via uvicorn:
    uvicorn src.main:app --host 0.0.0.0 --port 8085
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
    title="Huayan MES Integration Service",
    version="0.7.2.0",
    description="MES integration gateway — production order receiving, device status "
    "reporting, quality result exchange for Huayan platform.",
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
        "Huayan MES Integration Service starting — %s:%s",
        settings.host,
        settings.port,
    )
    from src.mapping.tag_mapper import tag_mapper
    tag_mapper.load()


@app.on_event("shutdown")
async def shutdown() -> None:
    logger.info("Shutting down Huayan MES Integration Service")
    from src.mapping.tag_mapper import tag_mapper
    tag_mapper.save()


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
