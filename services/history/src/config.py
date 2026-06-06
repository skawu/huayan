"""
Huayan History Service — Environment-based configuration.

All settings are read from environment variables with sensible defaults
for local development (MQTT on localhost:1883, history service on port 8086).
TDengine connection is optional — when unavailable, JSON file persistence
is used as a fallback.
"""

from __future__ import annotations

import os
from dataclasses import dataclass, field


@dataclass(frozen=True)
class Settings:
    # ── History REST API ──
    history_host: str = field(
        default_factory=lambda: os.getenv("HISTORY_HOST", "0.0.0.0")
    )
    history_port: int = field(
        default_factory=lambda: int(os.getenv("HISTORY_PORT", "8086"))
    )

    # ── MQTT ──
    mqtt_broker: str = field(
        default_factory=lambda: os.getenv("MQTT_BROKER", "localhost")
    )
    mqtt_port: int = field(
        default_factory=lambda: int(os.getenv("MQTT_PORT", "1883"))
    )
    mqtt_client_id: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_CLIENT_ID", "huayan-history-service"
        )
    )

    # ── MQTT Topics ──
    telemetry_topic: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_TELEMETRY_TOPIC", "huayan/v1/tags/#"
        )
    )
    rpc_request_topic: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_RPC_REQUEST_TOPIC", "_sys/history/request"
        )
    )
    rpc_response_topic: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_RPC_RESPONSE_TOPIC", "_sys/history/response"
        )
    )
    discovery_topic: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_DISCOVERY_TOPIC", "_sys/discovery/history-service"
        )
    )
    health_topic: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_HEALTH_TOPIC", "_sys/health/history-service"
        )
    )

    # ── TDengine ──
    tdengine_host: str = field(
        default_factory=lambda: os.getenv("TDENGINE_HOST", "localhost")
    )
    tdengine_port: int = field(
        default_factory=lambda: int(os.getenv("TDENGINE_PORT", "6041"))
    )
    tdengine_user: str = field(
        default_factory=lambda: os.getenv("TDENGINE_USER", "root")
    )
    tdengine_password: str = field(
        default_factory=lambda: os.getenv("TDENGINE_PASSWORD", "taosdata")
    )
    tdengine_database: str = field(
        default_factory=lambda: os.getenv("TDENGINE_DATABASE", "huayan_history")
    )

    # ── Storage ──
    data_dir: str = field(
        default_factory=lambda: os.getenv(
            "HISTORY_DATA_DIR",
            os.path.join(os.path.dirname(__file__), "..", "data"),
        )
    )
    mock_mode: bool = field(
        default_factory=lambda: os.getenv("HISTORY_MOCK_MODE", "true").lower()
        in ("1", "true", "yes")
    )

    # ── Buffer ──
    batch_size: int = field(
        default_factory=lambda: int(os.getenv("HISTORY_BATCH_SIZE", "100"))
    )
    batch_interval_ms: int = field(
        default_factory=lambda: int(os.getenv("HISTORY_BATCH_INTERVAL_MS", "100"))
    )

    # ── Logging ──
    log_level: str = field(
        default_factory=lambda: os.getenv("HISTORY_LOG_LEVEL", "INFO")
    )


settings = Settings()
