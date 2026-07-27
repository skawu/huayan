"""
MES Gateway — HTTP REST + JSON protocol adapter for MES integration.

Provides a single concrete MES adapter implementation that communicates
with an external MES system via REST API calls.

Usage
-----
    from src.gateway.mes_gateway import mes_gateway

    # Acknowledge an order
    mes_gateway.acknowledge_order("ORD-001")

    # Report device status
    mes_gateway.report_device_status({"device_id": "PUMP-01", "status": "online"})
"""

from __future__ import annotations

import logging
from datetime import datetime, timezone
from typing import Any

import httpx

from src.config import settings

logger = logging.getLogger(__name__)


class MesGateway:
    """MES protocol adapter for HTTP REST + JSON communication.

    This is the **single reference MES implementation** in Huayan V0.7.2.0.
    Future versions may add alternative protocol adapters (OPC UA, Modbus,
    vendor-specific SOAP, etc.) as separate gateway classes.
    """

    def __init__(self) -> None:
        self._client: httpx.AsyncClient | None = None

    # ── lifecycle ──────────────────────────────────────────────────

    def _get_client(self) -> httpx.AsyncClient:
        if self._client is None:
            self._client = httpx.AsyncClient(
                timeout=httpx.Timeout(15.0),
                verify=False,  # TLS verification disabled for V0.7.2 (simple HTTP)
            )
        return self._client

    async def close(self) -> None:
        if self._client:
            await self._client.aclose()
            self._client = None

    # ── properties ─────────────────────────────────────────────────

    @property
    def configured(self) -> bool:
        return bool(settings.mes_endpoint_url)

    def _headers(self, api_key_override: str | None = None) -> dict[str, str]:
        headers: dict[str, str] = {
            "Content-Type": "application/json",
            "Accept": "application/json",
        }
        key = api_key_override or settings.mes_api_key
        if key:
            headers["X-API-Key"] = key
        return headers

    # ── outbound operations ────────────────────────────────────────

    async def acknowledge_order(self, order_id: str) -> bool:
        """Send order acknowledgment to MES."""
        if not self.configured:
            logger.warning("MES not configured — skipping ack for order %s", order_id)
            return False

        url = f"{settings.mes_endpoint_url}/api/orders/{order_id}/ack"
        payload = {
            "order_id": order_id,
            "acknowledged_at": datetime.now(timezone.utc).isoformat(),
            "status": "received",
        }

        try:
            client = self._get_client()
            resp = await client.post(url, json=payload, headers=self._headers())
            resp.raise_for_status()
            logger.info("Order %s acknowledged by MES", order_id)
            return True
        except httpx.HTTPStatusError as exc:
            logger.error("MES ack failed for %s: HTTP %s", order_id, exc.response.status_code)
        except httpx.RequestError as exc:
            logger.error("MES ack request error for %s: %s", order_id, exc)
        return False

    async def report_device_status(self, status_data: dict[str, Any]) -> bool:
        """Push device status report to MES."""
        if not self.configured:
            logger.warning("MES not configured — skipping device status report")
            return False

        url = f"{settings.mes_endpoint_url}/api/devices/status"

        try:
            client = self._get_client()
            resp = await client.post(url, json=status_data, headers=self._headers())
            resp.raise_for_status()
            device_id = status_data.get("device_id", "unknown")
            logger.info("Device status reported to MES: %s", device_id)
            return True
        except httpx.HTTPStatusError as exc:
            logger.error(
                "MES device status report failed: HTTP %s", exc.response.status_code,
            )
        except httpx.RequestError as exc:
            logger.error("MES device status request error: %s", exc)
        return False

    async def test_connection(
        self,
        endpoint_override: str | None = None,
        api_key_override: str | None = None,
    ) -> tuple[bool, str]:
        """Test MES endpoint reachability.

        Returns (reachable: bool, message: str).
        """
        endpoint = endpoint_override or settings.mes_endpoint_url
        if not endpoint:
            return False, "MES endpoint URL is not configured"

        # Try a GET to the base health endpoint (common MES convention)
        test_url = f"{endpoint.rstrip('/')}/api/health"
        headers = self._headers(api_key_override)

        try:
            client = self._get_client()
            resp = await client.get(test_url, headers=headers, timeout=httpx.Timeout(10.0))
            if resp.is_success:
                return True, f"MES reachable at {test_url} (HTTP {resp.status_code})"
            return False, (
                f"MES responded with HTTP {resp.status_code} at {test_url}"
            )
        except httpx.RequestError as exc:
            return False, f"MES unreachable at {test_url}: {exc}"


# Singleton instance
mes_gateway = MesGateway()
