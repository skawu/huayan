"""
REST API routes for Huayan MES Integration Service.

Endpoints
---------
- GET  /api/v1/health                          — Health check
- POST /api/v1/orders                          — Receive production order from MES
- GET  /api/v1/orders                          — List production orders
- POST /api/v1/quality/results                 — Receive quality inspection results from MES
- GET  /api/v1/quality/results                 — List quality results
- POST /api/v1/devices/report                  — Report device status to MES (triggered by Huayan)
- GET  /api/v1/device-status                   — Get latest device statuses
- POST /api/v1/mappings                        — Create/update a Tag↔MES field mapping
- GET  /api/v1/mappings                        — List all mappings
- DELETE /api/v1/mappings/{tag_name}           — Delete a mapping
- POST /api/v1/test-connection                 — Test MES endpoint reachability
"""

from __future__ import annotations

import logging
from datetime import datetime, timezone
from typing import Any

from fastapi import APIRouter, HTTPException, Query

from src.config import settings
from src.gateway.mes_gateway import mes_gateway
from src.mapping.tag_mapper import tag_mapper

logger = logging.getLogger(__name__)

router = APIRouter(prefix="/api/v1")

# ── In-memory stores (ephemeral — no DB in V0.7.2.0) ────────────

_orders: list[dict[str, Any]] = []
_quality_results: list[dict[str, Any]] = []
_device_statuses: dict[str, dict[str, Any]] = {}


# ── health ─────────────────────────────────────────────────────────


@router.get("/health")
async def health() -> dict[str, Any]:
    return {
        "status": "ok",
        "service": "huayan-mes-integration",
        "version": "0.7.2.0",
        "orders_received": len(_orders),
        "quality_results_received": len(_quality_results),
        "devices_tracked": len(_device_statuses),
        "mappings_count": len(tag_mapper.list_mappings()),
    }


# ── production orders (MES → Huayan) ──────────────────────────────


@router.post("/orders")
async def receive_order(payload: dict[str, Any]) -> dict[str, Any]:
    """Receive a production order from MES.

    Expected payload (ISA-95 minimal fields):
    {
        "order_id": str,
        "product_code": str,
        "quantity": number,
        "unit": str (default "pcs"),
        "status": str (e.g. "released", "in_progress", "completed"),
        "due_date": str (ISO 8601, optional),
        "description": str (optional)
    }
    """
    required = ["order_id", "product_code", "quantity"]
    for field in required:
        if field not in payload:
            raise HTTPException(
                status_code=400,
                detail=f"Missing required field: '{field}'",
            )

    record = {
        **payload,
        "received_at": datetime.now(timezone.utc).isoformat(),
        "huayan_status": "received",
    }
    _orders.append(record)

    logger.info("Received order %s for product %s", payload["order_id"], payload["product_code"])

    # Optionally forward to MES as acknowledgement
    if mes_gateway.configured:
        mes_gateway.acknowledge_order(payload["order_id"])

    return {"success": True, "order": record}


@router.get("/orders")
async def list_orders(
    status: str | None = Query(None, description="Filter by order status"),
) -> dict[str, Any]:
    if status:
        filtered = [o for o in _orders if o.get("status") == status]
    else:
        filtered = _orders
    return {"orders": filtered, "total": len(filtered)}


# ── quality results (MES → Huayan) ─────────────────────────────────


@router.post("/quality/results")
async def receive_quality_result(payload: dict[str, Any]) -> dict[str, Any]:
    """Receive quality inspection result from MES.

    Expected payload:
    {
        "result_id": str,
        "order_id": str,
        "product_code": str,
        "inspection_type": str (e.g. "dimension", "weight", "visual"),
        "result": str ("pass" | "fail" | "rework"),
        "measured_value": float (optional),
        "tolerance_min": float (optional),
        "tolerance_max": float (optional),
        "inspected_by": str (optional),
        "inspected_at": str (ISO 8601, optional),
        "notes": str (optional)
    }
    """
    required = ["result_id", "order_id", "product_code", "inspection_type", "result"]
    for field in required:
        if field not in payload:
            raise HTTPException(
                status_code=400,
                detail=f"Missing required field: '{field}'",
            )

    if payload["result"] not in ("pass", "fail", "rework"):
        raise HTTPException(
            status_code=400,
            detail=f"Invalid result value: '{payload['result']}'. Must be one of: pass, fail, rework",
        )

    record = {
        **payload,
        "received_at": datetime.now(timezone.utc).isoformat(),
    }
    _quality_results.append(record)

    logger.info(
        "Received quality result %s for order %s: %s",
        payload["result_id"],
        payload["order_id"],
        payload["result"],
    )
    return {"success": True, "result": record}


@router.get("/quality/results")
async def list_quality_results(
    order_id: str | None = Query(None, description="Filter by order ID"),
) -> dict[str, Any]:
    if order_id:
        filtered = [r for r in _quality_results if r.get("order_id") == order_id]
    else:
        filtered = _quality_results
    return {"results": filtered, "total": len(filtered)}


# ── device status reporting (Huayan → MES) ────────────────────────


@router.post("/devices/report")
async def report_device_status(payload: dict[str, Any]) -> dict[str, Any]:
    """Report device status to MES (triggered by Huayan runtime).

    Expected payload:
    {
        "device_id": str,
        "device_name": str (optional),
        "status": str ("online" | "offline" | "alarm" | "maintenance"),
        "timestamp": str (ISO 8601, optional — defaults to now),
        "tags": { "tag_name": value, ... } (optional)
    }
    """
    required = ["device_id", "status"]
    for field in required:
        if field not in payload:
            raise HTTPException(
                status_code=400,
                detail=f"Missing required field: '{field}'",
            )

    valid_statuses = {"online", "offline", "alarm", "maintenance"}
    if payload["status"] not in valid_statuses:
        raise HTTPException(
            status_code=400,
            detail=f"Invalid status: '{payload['status']}'. Must be one of: {valid_statuses}",
        )

    record = {
        **payload,
        "timestamp": payload.get("timestamp", datetime.now(timezone.utc).isoformat()),
    }
    _device_statuses[payload["device_id"]] = record

    # Forward to MES if configured
    if mes_gateway.configured:
        mes_gateway.report_device_status(record)

    logger.info("Device %s status: %s", payload["device_id"], payload["status"])
    return {"success": True, "device_status": record}


@router.get("/device-status")
async def list_device_status(
    device_id: str | None = Query(None, description="Filter by device ID"),
) -> dict[str, Any]:
    if device_id:
        entry = _device_statuses.get(device_id)
        devices = [entry] if entry else []
    else:
        devices = list(_device_statuses.values())
    return {"devices": devices, "total": len(devices)}


# ── tag mapping CRUD ──────────────────────────────────────────────


@router.post("/mappings")
async def create_mapping(payload: dict[str, Any]) -> dict[str, Any]:
    """Create or update a Tag ↔ MES field mapping.

    Expected payload:
    {
        "tag_name": str (e.g. "Temperature_Sensor_01"),
        "mes_field": str (e.g. "ProcessTemperature"),
        "data_type": str ("float" | "int" | "string" | "bool", default "float"),
        "description": str (optional)
    }
    """
    required = ["tag_name", "mes_field"]
    for field in required:
        if field not in payload:
            raise HTTPException(
                status_code=400,
                detail=f"Missing required field: '{field}'",
            )

    tag_mapper.set_mapping(
        tag_name=payload["tag_name"],
        mes_field=payload["mes_field"],
        data_type=payload.get("data_type", "float"),
        description=payload.get("description", ""),
    )
    tag_mapper.save()

    logger.info("Mapping created: %s ↔ %s", payload["tag_name"], payload["mes_field"])
    return {
        "success": True,
        "mapping": {
            "tag_name": payload["tag_name"],
            "mes_field": payload["mes_field"],
            "data_type": payload.get("data_type", "float"),
            "description": payload.get("description", ""),
        },
    }


@router.get("/mappings")
async def list_mappings() -> dict[str, Any]:
    mappings = tag_mapper.list_mappings()
    return {"mappings": mappings, "total": len(mappings)}


@router.delete("/mappings/{tag_name:path}")
async def delete_mapping(tag_name: str) -> dict[str, Any]:
    ok = tag_mapper.delete_mapping(tag_name)
    if not ok:
        raise HTTPException(
            status_code=404,
            detail=f"Mapping for tag '{tag_name}' not found",
        )
    tag_mapper.save()
    return {"success": True, "deleted_tag": tag_name}


# ── connection test ────────────────────────────────────────────────


@router.post("/test-connection")
async def test_connection(payload: dict[str, Any]) -> dict[str, Any]:
    """Test MES endpoint reachability.

    Expected payload:
    {
        "endpoint_url": str (optional, defaults to config),
        "api_key": str (optional, defaults to config)
    }
    """
    endpoint = payload.get("endpoint_url", "")
    api_key = payload.get("api_key", "")

    reachable, message = await mes_gateway.test_connection(
        endpoint_override=endpoint or None,
        api_key_override=api_key or None,
    )

    return {
        "success": reachable,
        "reachable": reachable,
        "message": message,
        "endpoint_tested": endpoint or settings.mes_endpoint_url or "(not configured)",
    }
