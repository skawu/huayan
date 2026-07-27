"""
MQTT client for Huayan History Service.

- Subscribes to ``huayan/v1/tags/#`` for telemetry ingestion
- Parses JSON payloads, extracts tag values, writes to storage
- Handles MQTT 5.0 Request/Response RPC on ``_sys/history/request``
  and ``_sys/history/response`` topics
- Publishes service discovery heartbeat on ``_sys/discovery/history-service``
"""

from __future__ import annotations

import json
import logging
import threading
import time
from datetime import datetime, timezone
from typing import Any

import paho.mqtt.client as mqtt

from src.config import settings
from src.tstorage import storage

logger = logging.getLogger(__name__)


class HistoryMqttClient:
    """Wraps a paho-mqtt client with telemetry ingestion and RPC support."""

    def __init__(self) -> None:
        self._client = mqtt.Client(
            client_id=settings.mqtt_client_id,
            callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
        )
        self._client.on_connect = self._on_connect
        self._client.on_message = self._on_message
        self._client.on_disconnect = self._on_disconnect
        self._connected = False
        self._start_time = time.monotonic()
        self._ingested_count = 0
        self._lock = threading.Lock()

    # ── lifecycle ─────────────────────────────────────────────────

    def start(self) -> None:
        logger.info(
            "Connecting to MQTT broker at %s:%s",
            settings.mqtt_broker,
            settings.mqtt_port,
        )
        self._client.connect_async(settings.mqtt_broker, settings.mqtt_port)
        self._client.loop_start()

        # Start discovery heartbeat thread
        threading.Thread(target=self._heartbeat_loop, daemon=True).start()

        # Start flush timer thread
        threading.Thread(target=self._flush_loop, daemon=True).start()

    def stop(self) -> None:
        logger.info("Stopping MQTT client, flushing storage")
        storage.flush()
        self._client.loop_stop()
        self._client.disconnect()

    @property
    def connected(self) -> bool:
        return self._connected

    @property
    def ingested_count(self) -> int:
        return self._ingested_count

    # ── heartbeat ─────────────────────────────────────────────────

    def _heartbeat_loop(self) -> None:
        """Publish discovery heartbeat every 30 seconds."""
        while True:
            time.sleep(30)
            if not self._connected:
                continue
            try:
                payload = {
                    "name": "history-service",
                    "version": "0.5.3.0",
                    "status": "ok",
                    "timestamp": int(time.time() * 1000),
                    "health_endpoint": f"http://{settings.history_host}:{settings.history_port}/api/v1/health",
                    "stats": storage.stats,
                }
                self._client.publish(
                    settings.discovery_topic,
                    json.dumps(payload),
                    qos=1,
                )
            except Exception as exc:
                logger.warning("Heartbeat failed: %s", exc)

    def _flush_loop(self) -> None:
        """Flush storage periodically."""
        while True:
            time.sleep(max(settings.batch_interval_ms / 1000.0, 1.0))
            storage.flush()

    # ── publish helpers ───────────────────────────────────────────

    def publish(self, topic: str, payload: dict[str, Any]) -> None:
        self._client.publish(topic, json.dumps(payload), qos=1)

    # ── callbacks ─────────────────────────────────────────────────

    def _on_connect(
        self,
        _client: mqtt.Client,
        _userdata: Any,
        _flags: dict[str, Any],
        reason_code: mqtt.ReasonCode,
    ) -> None:
        if reason_code == 0:
            self._connected = True
            logger.info("MQTT connected (reason=%s)", reason_code)

            # Subscribe to telemetry
            self._client.subscribe(settings.telemetry_topic, qos=1)
            logger.info("Subscribed to %s", settings.telemetry_topic)

            # Subscribe to RPC requests
            self._client.subscribe(settings.rpc_request_topic, qos=1)
            logger.info("Subscribed to %s", settings.rpc_request_topic)

            # Subscribe to health check requests
            self._client.subscribe(settings.health_topic, qos=1)
            logger.info("Subscribed to %s", settings.health_topic)
        else:
            self._connected = False
            logger.warning("MQTT connection failed (reason=%s)", reason_code)

    def _on_disconnect(
        self,
        _client: mqtt.Client,
        _userdata: Any,
        reason_code: mqtt.ReasonCode,
    ) -> None:
        self._connected = False
        if reason_code != 0:
            logger.warning(
                "MQTT disconnected unexpectedly (reason=%s)", reason_code
            )
        else:
            logger.info("MQTT disconnected cleanly")

    def _on_message(
        self,
        _client: mqtt.Client,
        _userdata: Any,
        msg: mqtt.MQTTMessage,
    ) -> None:
        topic: str = msg.topic
        payload_bytes = msg.payload

        # Handle health check request
        if topic == settings.health_topic:
            self._handle_health_check()
            return

        # Handle RPC request
        if topic == settings.rpc_request_topic:
            self._handle_rpc_request(payload_bytes)
            return

        # Handle telemetry messages
        self._handle_telemetry(topic, payload_bytes)

    def _handle_health_check(self) -> None:
        """Respond to _sys/health/history-service with service status."""
        uptime = int(time.monotonic() - self._start_time)
        response = {
            "status": "ok" if self._connected else "degraded",
            "uptime": uptime,
            "version": "0.5.3.0",
            "timestamp": int(time.time() * 1000),
            "mqtt_connected": self._connected,
            "ingested_records": self._ingested_count,
            "stats": storage.stats,
        }
        self.publish(settings.health_topic, response)

    def _handle_rpc_request(self, payload_bytes: bytes) -> None:
        """Handle MQTT 5.0 RPC request for history queries.

        Expected payload (JSON):
            {
                "correlation_id": "abc123",
                "method": "history_query" | "trend_query",
                "params": {
                    "tag": "GasMonitoring/Sensor01/CH4",
                    "tags": ["tag1", "tag2"],  // for trend_query
                    "from": "2026-06-05T00:00:00Z",
                    "to": "2026-06-06T00:00:00Z",
                    "limit": 1000
                }
            }
        """
        try:
            req = json.loads(payload_bytes.decode("utf-8"))
        except (json.JSONDecodeError, UnicodeDecodeError) as exc:
            logger.warning("Invalid RPC request: %s", exc)
            return

        correlation_id = req.get("correlation_id", "")
        method = req.get("method", "")
        params = req.get("params", {})

        try:
            if method == "history_query":
                result = {
                    "correlation_id": correlation_id,
                    "data": storage.query(
                        params.get("tag", ""),
                        params.get("from", "1970-01-01T00:00:00Z"),
                        params.get("to", datetime.now(timezone.utc).isoformat()),
                        params.get("limit", 1000),
                    ),
                }
            elif method == "trend_query":
                result = {
                    "correlation_id": correlation_id,
                    "data": storage.query_multi(
                        params.get("tags", []),
                        params.get("from", "1970-01-01T00:00:00Z"),
                        params.get("to", datetime.now(timezone.utc).isoformat()),
                        params.get("limit", 1000),
                    ),
                }
            else:
                result = {
                    "correlation_id": correlation_id,
                    "error": f"Unknown method: {method}",
                }
        except Exception as exc:
            logger.exception("RPC execution failed")
            result = {
                "correlation_id": correlation_id,
                "error": str(exc),
            }

        self.publish(settings.rpc_response_topic, result)
        logger.debug("RPC response sent for %s", correlation_id)

    def _handle_telemetry(self, topic: str, payload_bytes: bytes) -> None:
        """Parse telemetry messages from MQTT and write to storage.

        Topic pattern: huayan/v1/tags/{area}/{device}/{tag}
        Payload (JSON): {"value": 12.5, "quality": 0, "timestamp": "..."}
        """
        # Extract tag name from topic: strip prefix "huayan/v1/tags/"
        prefix = "huayan/v1/tags/"
        if topic.startswith(prefix):
            tag_name = topic[len(prefix):]
        else:
            tag_name = topic

        try:
            data = json.loads(payload_bytes.decode("utf-8"))
        except (json.JSONDecodeError, UnicodeDecodeError):
            logger.debug("Non-JSON telemetry on %s — skipping", topic)
            return

        # Extract value (may be plain number or object)
        value: float
        if isinstance(data, (int, float)):
            value = float(data)
        elif isinstance(data, dict):
            value = float(data.get("value", data.get("v", 0.0)))
        else:
            try:
                value = float(data)
            except (TypeError, ValueError):
                logger.debug("Unparseable telemetry on %s", topic)
                return

        quality = 0
        if isinstance(data, dict):
            quality = int(data.get("quality", data.get("q", 0)))

        # Write to storage
        storage.write(tag_name, value, quality)
        with self._lock:
            self._ingested_count += 1


# Singleton
history_mqtt = HistoryMqttClient()
