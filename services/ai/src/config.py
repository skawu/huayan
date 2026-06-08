"""
Huayan AI Service — Environment-based configuration.

All settings are read from environment variables with sensible defaults
for local development (MQTT on localhost:1883, AI service on port 8083).
"""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path


@dataclass(frozen=True)
class Settings:
    # ── AI REST API ──
    ai_host: str = field(default_factory=lambda: os.getenv("AI_HOST", "0.0.0.0"))
    ai_port: int = field(
        default_factory=lambda: int(os.getenv("AI_PORT", "8083"))
    )

    # ── MQTT ──
    mqtt_broker: str = field(
        default_factory=lambda: os.getenv("MQTT_BROKER", "localhost")
    )
    mqtt_port: int = field(
        default_factory=lambda: int(os.getenv("MQTT_PORT", "1883"))
    )
    mqtt_client_id: str = field(
        default_factory=lambda: os.getenv("MQTT_CLIENT_ID", "huayan-ai-service")
    )

    # ── Model ──
    model_dir: str = field(
        default_factory=lambda: os.getenv(
            "MODEL_DIR",
            str(Path(__file__).resolve().parent.parent / "models"),
        )
    )

    # ── MQTT Topics ──
    predict_topic_prefix: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_PREDICT_TOPIC", "_sys/huayan/ai/predict"
        )
    )
    result_topic_prefix: str = field(
        default_factory=lambda: os.getenv(
            "MQTT_RESULT_TOPIC", "_sys/huayan/ai/result"
        )
    )

    # ── Logging ──
    log_level: str = field(
        default_factory=lambda: os.getenv("AI_LOG_LEVEL", "INFO")
    )


settings = Settings()
