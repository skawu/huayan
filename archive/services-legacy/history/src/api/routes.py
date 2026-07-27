"""
REST API routes for Huayan History Service.

Endpoints:
- GET  /api/v1/health                  — Health check with stats
- GET  /api/v1/history?tag=...         — Single tag time-series query
- GET  /api/v1/trend?tags=...          — Multi-tag query for Trend charts
"""

from __future__ import annotations

import logging
import time
from datetime import datetime, timezone
from typing import Any, Optional

from fastapi import APIRouter, HTTPException, Query
from pydantic import BaseModel, Field

from src.config import settings
from src.tstorage import storage
from src.mqtt_client import history_mqtt

logger = logging.getLogger(__name__)

router = APIRouter(prefix="/api/v1")

# Service start time for uptime calculation
_start_time = time.monotonic()


# ── helpers ───────────────────────────────────────────────────────

def _hours_ago_iso(hours: int) -> str:
    """Return ISO 8601 timestamp for N hours ago."""
    from datetime import timedelta
    return (datetime.now(timezone.utc) - timedelta(hours=hours)).isoformat()


# ── response models ───────────────────────────────────────────────

class HealthResponse(BaseModel):
    status: str
    service: str = "history-service"
    version: str = "0.5.3.0"
    uptime_seconds: int
    mqtt_connected: bool
    ingested_records: int
    backend: str
    total_records: int


class DataPoint(BaseModel):
    ts: str
    value: float
    quality: int = 0


class HistoryResponse(BaseModel):
    tag: str
    from_ts: str
    to_ts: str
    count: int
    data: list[dict[str, Any]]


class TrendResponse(BaseModel):
    tags: list[str]
    from_ts: str
    to_ts: str
    data: dict[str, list[dict[str, Any]]]


# ── routes ────────────────────────────────────────────────────────

@router.get("/health", response_model=HealthResponse)
async def health() -> HealthResponse:
    """Health check with service statistics."""
    st = storage.stats
    return HealthResponse(
        status="ok" if history_mqtt.connected else "degraded",
        uptime_seconds=int(time.monotonic() - _start_time),
        mqtt_connected=history_mqtt.connected,
        ingested_records=history_mqtt.ingested_count,
        backend=st.get("backend", "unknown"),
        total_records=st.get("total_records", 0),
    )


@router.get("/history", response_model=HistoryResponse)
async def query_history(
    tag: str = Query(
        ..., description="Tag name (e.g. GasMonitoring/Sensor01/CH4)"
    ),
    from_ts: Optional[str] = Query(
        default=None,
        alias="from",
        description="Start timestamp (ISO 8601)",
    ),
    to_ts: Optional[str] = Query(
        default=None,
        alias="to",
        description="End timestamp (ISO 8601)",
    ),
    limit: int = Query(
        default=1000, ge=1, le=100000, description="Max records"
    ),
) -> HistoryResponse:
    """Query historical time-series data for a single tag.

    Example:
        GET /api/v1/history?tag=test&from=2026-06-05T00:00:00Z&to=2026-06-06T00:00:00Z&limit=100
    """
    if not tag:
        raise HTTPException(
            status_code=400, detail="Tag parameter is required"
        )

    # Default time range: last 24 hours
    now = datetime.now(timezone.utc).isoformat()
    if not from_ts:
        from_ts = _hours_ago_iso(24)
    if not to_ts:
        to_ts = now

    try:
        data = storage.query(tag, from_ts, to_ts, limit)
    except Exception as exc:
        logger.exception("Query failed for tag '%s'", tag)
        raise HTTPException(status_code=500, detail=str(exc))

    return HistoryResponse(
        tag=tag,
        from_ts=from_ts,
        to_ts=to_ts,
        count=len(data),
        data=data,
    )


@router.get("/trend", response_model=TrendResponse)
async def query_trend(
    tags: str = Query(
        ..., description="Comma-separated tag names"
    ),
    from_ts: Optional[str] = Query(
        default=None,
        alias="from",
        description="Start timestamp (ISO 8601)",
    ),
    to_ts: Optional[str] = Query(
        default=None,
        alias="to",
        description="End timestamp (ISO 8601)",
    ),
    limit: int = Query(
        default=1000, ge=1, le=100000, description="Max records per tag"
    ),
) -> TrendResponse:
    """Query time-series data for multiple tags (for Trend charts).

    Example:
        GET /api/v1/trend?tags=tag1,tag2&from=2026-06-05T00:00:00Z&to=2026-06-06T00:00:00Z
    """
    tag_list = [t.strip() for t in tags.split(",") if t.strip()]
    if not tag_list:
        raise HTTPException(
            status_code=400, detail="At least one tag is required"
        )
    if len(tag_list) > 10:
        raise HTTPException(
            status_code=400, detail="Maximum 10 tags per trend query"
        )

    now = datetime.now(timezone.utc).isoformat()
    if not from_ts:
        from_ts = _hours_ago_iso(24)
    if not to_ts:
        to_ts = now

    try:
        data = storage.query_multi(tag_list, from_ts, to_ts, limit)
    except Exception as exc:
        logger.exception("Trend query failed for tags %s", tags)
        raise HTTPException(status_code=500, detail=str(exc))

    return TrendResponse(
        tags=tag_list,
        from_ts=from_ts,
        to_ts=to_ts,
        data=data,
    )
