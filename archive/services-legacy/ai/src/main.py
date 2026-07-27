"""
Huayan AI Service — FastAPI application entry point.

Usage
-----
Direct:
    python -m src.main

Or via uvicorn:
    uvicorn src.main:app --host 0.0.0.0 --port 8083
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
from src.mqtt.mqtt_client import ai_mqtt_client

# ── logging ───────────────────────────────────────────────────────

logging.basicConfig(
    level=getattr(logging, settings.log_level.upper(), logging.INFO),
    format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    datefmt="%Y-%m-%dT%H:%M:%S",
)
logger = logging.getLogger(__name__)

# ── FastAPI app ───────────────────────────────────────────────────

app = FastAPI(
    title="Huayan AI Service",
    version="0.7.0.0",
    description="Model-driven inference service with MQTT integration for Huayan platform.",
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
        "Huayan AI Service starting — %s:%s",
        settings.ai_host,
        settings.ai_port,
    )
    ai_mqtt_client.start()


@app.on_event("shutdown")
async def shutdown() -> None:
    logger.info("Shutting down Huayan AI Service")
    ai_mqtt_client.stop()


# ── direct entry point ────────────────────────────────────────────

def main() -> None:
    uvicorn.run(
        "src.main:app",
        host=settings.ai_host,
        port=settings.ai_port,
        log_level=settings.log_level.lower(),
        reload=False,
    )


if __name__ == "__main__":
    main()
