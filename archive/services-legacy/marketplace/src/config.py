"""
Huayan Model Marketplace Service — Environment-based configuration.

All settings are read from environment variables with sensible defaults
for local development (marketplace service on port 8084).
"""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path


@dataclass(frozen=True)
class Settings:
    # ── Marketplace REST API ──
    host: str = field(default_factory=lambda: os.getenv("MARKET_HOST", "0.0.0.0"))
    port: int = field(
        default_factory=lambda: int(os.getenv("MARKET_PORT", "8084"))
    )

    # ── Model storage ──
    model_storage_path: str = field(
        default_factory=lambda: os.getenv(
            "MODEL_STORAGE_PATH",
            str(Path(__file__).resolve().parent.parent / "models"),
        )
    )

    # ── Logging ──
    log_level: str = field(
        default_factory=lambda: os.getenv("MARKET_LOG_LEVEL", "INFO")
    )

    # ── AI service (for direct model push) ──
    ai_service_url: str = field(
        default_factory=lambda: os.getenv(
            "AI_SERVICE_URL", "http://localhost:8083"
        )
    )


settings = Settings()
