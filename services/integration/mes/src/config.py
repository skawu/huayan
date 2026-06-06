"""
Huayan MES Integration Service — Environment-based configuration.

All settings are read from environment variables with sensible defaults
for local development (service on port 8085).
"""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path


@dataclass(frozen=True)
class Settings:
    # ── MES Integration REST API ──
    host: str = field(default_factory=lambda: os.getenv("MES_HOST", "0.0.0.0"))
    port: int = field(default_factory=lambda: int(os.getenv("MES_PORT", "8085")))

    # ── MES endpoint (outbound) ──
    mes_endpoint_url: str = field(
        default_factory=lambda: os.getenv("MES_ENDPOINT_URL", "")
    )
    mes_api_key: str = field(
        default_factory=lambda: os.getenv("MES_API_KEY", "")
    )

    # ── Polling / scheduling ──
    polling_interval_sec: int = field(
        default_factory=lambda: int(os.getenv("MES_POLLING_INTERVAL", "30"))
    )

    # ── Tag mapping file ──
    tag_mapping_file: str = field(
        default_factory=lambda: os.getenv(
            "MES_TAG_MAPPING_FILE",
            str(Path(__file__).resolve().parent.parent / "data" / "tag_mappings.json"),
        )
    )

    # ── Logging ──
    log_level: str = field(
        default_factory=lambda: os.getenv("MES_LOG_LEVEL", "INFO")
    )


settings = Settings()
