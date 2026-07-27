"""
Huayan History Service — FastAPI application entry point.

Time-series data persistence service with TDengine backend and
JSON file fallback. Consumes MQTT telemetry and provides REST API
for historical data queries.

Usage:
    python -m src.main

Or via uvicorn:
    uvicorn src.main:app --host 0.0.0.0 --port 8086
"""

from __future__ import annotations

import logging
import signal
import sys
from contextlib import asynccontextmanager

import uvicorn
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from src.config import settings
from src.api.routes import router
from src.mqtt_client import history_mqtt

# ── logging ───────────────────────────────────────────────────────

logging.basicConfig(
    level=getattr(logging, settings.log_level.upper(), logging.INFO),
    format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    datefmt="%Y-%m-%dT%H:%M:%S",
)
logger = logging.getLogger(__name__)


# ── lifespan ───────────────────────────────────────────────────────

@asynccontextmanager
async def lifespan(application: FastAPI):
    logger.info(
        "Huayan History Service starting — %s:%s",
        settings.history_host,
        settings.history_port,
    )
    logger.info(
        "Mock mode: %s  |  MQTT: %s:%s  |  Data dir: %s",
        settings.mock_mode,
        settings.mqtt_broker,
        settings.mqtt_port,
        settings.data_dir,
    )
    history_mqtt.start()
    yield
    logger.info("Shutting down Huayan History Service")
    from src.tstorage import storage
    storage.flush()
    history_mqtt.stop()


# ── FastAPI app ───────────────────────────────────────────────────

app = FastAPI(
    title="Huayan History Service",
    version="0.5.3.0",
    description=(
        "Time-series data persistence and query service "
        "for Huayan platform. MQTT telemetry ingestion, "
        "TDengine storage, REST query API."
    ),
    lifespan=lifespan,
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(router)


# ── direct entry point ────────────────────────────────────────────

def main() -> None:
    uvicorn.run(
        "src.main:app",
        host=settings.history_host,
        port=settings.history_port,
        log_level=settings.log_level.lower(),
        reload=False,
    )


if __name__ == "__main__":
    main()
