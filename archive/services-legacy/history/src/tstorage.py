"""
Time-series storage layer for the Huayan History Service.

Supports two backends:
  - TDengine (taos-ws-py): production-grade time-series database
  - JSON file fallback: for local dev/testing without TDengine

When ``settings.mock_mode`` is True (default), JSON file storage is used.
Batch writes are buffered and flushed periodically for performance.
"""

from __future__ import annotations

import json
import logging
import os
import re
import threading
import time
from collections import defaultdict
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Optional

from src.config import settings

logger = logging.getLogger(__name__)

# ── input validation ─────────────────────────────────────────────
# Tag components must match [a-zA-Z0-9_]+ to prevent SQL/table injection
_SAFE_TAG_RE = re.compile(r"^[a-zA-Z0-9_]+$")
# Timestamp strings must only contain digits, hyphens, spaces, colons, dots
_SAFE_TS_RE = re.compile(r"^[\d\- :.]+$")


def _sanitize_tag_path(tag_name: str) -> str:
    """Sanitize tag_name for use as a safe filesystem path component.

    Replaces ``/`` with ``_`` and rejects path-traversal patterns.
    Raises ``ValueError`` if the tag_name is unsafe.
    """
    if not tag_name or "\x00" in tag_name:
        raise ValueError("tag_name must not be empty or contain null bytes")
    if ".." in tag_name:
        raise ValueError("tag_name must not contain '..' (path traversal)")
    safe = tag_name.replace("/", "_")
    # Extra guard: after sanitization, ensure no directory traversal possible
    safe_basename = os.path.basename(safe)
    if safe != safe_basename:
        raise ValueError(f"tag_name resolved to unsafe path: {safe!r}")
    if not safe:
        raise ValueError("tag_name must not be empty after sanitization")
    return safe


class JsonStorage:
    """JSON file-based time-series storage for development/testing.

    Data is organized as one JSON file per tag per day:
        {data_dir}/{tag_name}/{YYYY-MM-DD}.json

    Each file contains a JSON array of records:
        [{ts, value, quality}, ...]

    Write-ahead buffer: records are buffered and flushed in batches.
    Atomic writes: data is written to a temp file then renamed.
    """

    def __init__(self, data_dir: str) -> None:
        self._data_dir = Path(data_dir)
        self._data_dir.mkdir(parents=True, exist_ok=True)
        self._lock = threading.Lock()

        # Write buffer: {tag_name: [(ts_iso, value, quality), ...]}
        self._buffer: dict[str, list[dict[str, Any]]] = defaultdict(list)
        self._buffer_size = 0
        self._batch_size = settings.batch_size
        self._last_flush = time.monotonic()

        # Stats
        self._flush_count = 0
        self._total_records = 0

    def write(self, tag_name: str, value: float, quality: int = 0,
              ts: Optional[str] = None) -> None:
        """Write a single data point to the buffer.

        Args:
            tag_name: Full tag identifier (e.g. "GasMonitoring/Sensor01/CH4")
            value: Numeric value
            quality: 0=Good, 1=Bad, 2=Uncertain
            ts: ISO 8601 timestamp string (auto-generated if None)
        """
        if ts is None:
            ts = datetime.now(timezone.utc).isoformat()

        record = {"ts": ts, "value": value, "quality": quality}

        with self._lock:
            self._buffer[tag_name].append(record)
            self._buffer_size += 1
            self._total_records += 1

            # Auto-flush if buffer exceeds batch size or interval
            elapsed = time.monotonic() - self._last_flush
            if (self._buffer_size >= self._batch_size or
                    elapsed >= self._batch_interval_ms / 1000.0):
                self._flush_locked()

    def _flush_locked(self) -> None:
        """Flush all buffered records to disk. Must hold self._lock."""
        if self._buffer_size == 0:
            return

        per_file: dict[str, dict[str, list[dict[str, Any]]]] = defaultdict(
            lambda: defaultdict(list)
        )

        for tag_name, records in self._buffer.items():
            for rec in records:
                # Parse date from timestamp (YYYY-MM-DD)
                ts = rec["ts"]
                date_str = ts[:10]  # "2026-06-06"
                safe_tag = _sanitize_tag_path(tag_name)
                file_key = f"{safe_tag}/{date_str}.json"
                per_file[file_key][safe_tag].append(rec)

        for file_key, tag_data in per_file.items():
            file_path = self._data_dir / file_key
            file_path.parent.mkdir(parents=True, exist_ok=True)

            # Read existing data if any
            existing: list[dict[str, Any]] = []
            if file_path.exists():
                try:
                    existing = json.loads(file_path.read_text())
                except (json.JSONDecodeError, IOError):
                    existing = []

            # Append new records
            existing.extend(tag_data.get(file_key.split("/")[0], []))

            # Atomic write
            tmp_path = file_path.with_suffix(".json.tmp")
            tmp_path.write_text(json.dumps(existing, indent=2))
            tmp_path.rename(file_path)

        self._buffer.clear()
        self._buffer_size = 0
        self._last_flush = time.monotonic()
        self._flush_count += 1

    def flush(self) -> None:
        """Force flush all buffered records to disk."""
        with self._lock:
            self._flush_locked()

    def query(self, tag_name: str, from_ts: str, to_ts: str,
              limit: int = 1000) -> list[dict[str, Any]]:
        """Query time-series data for a single tag.

        Args:
            tag_name: Tag identifier
            from_ts: Start timestamp (ISO 8601)
            to_ts: End timestamp (ISO 8601)
            limit: Maximum records to return

        Returns:
            List of {ts, value, quality} records sorted by timestamp
        """
        results: list[dict[str, Any]] = []
        safe_tag = _sanitize_tag_path(tag_name)
        tag_dir = self._data_dir / safe_tag

        if not tag_dir.exists():
            return []

        # Determine date range
        from_date = from_ts[:10]
        to_date = to_ts[:10]

        for json_file in sorted(tag_dir.glob("*.json")):
            if json_file.suffix != ".json":
                continue
            file_date = json_file.stem  # "2026-06-06"
            if file_date < from_date or file_date > to_date:
                continue

            try:
                records = json.loads(json_file.read_text())
            except (json.JSONDecodeError, IOError):
                continue

            for rec in records:
                if from_ts <= rec["ts"] <= to_ts:
                    results.append(rec)

        # Sort by timestamp, apply limit
        results.sort(key=lambda r: r["ts"])
        return results[-limit:] if len(results) > limit else results

    def query_multi(self, tag_names: list[str], from_ts: str, to_ts: str,
                    limit: int = 1000) -> dict[str, list[dict[str, Any]]]:
        """Query time-series data for multiple tags.

        Returns:
            {tag_name: [{ts, value, quality}, ...]}
        """
        result: dict[str, list[dict[str, Any]]] = {}
        for tag_name in tag_names:
            data = self.query(tag_name, from_ts, to_ts, limit)
            result[tag_name] = data
        return result

    @property
    def stats(self) -> dict[str, Any]:
        return {
            "backend": "json",
            "total_records": self._total_records,
            "buffer_size": self._buffer_size,
            "flush_count": self._flush_count,
        }


class TdengineStorage:
    """TDengine time-series storage backend.

    Uses taos-ws-py (WebSocket-based Python connector) for connecting
    to TDengine. Schema:

    Super table: tags_ts (ts TIMESTAMP, value DOUBLE, quality INT)
                  TAGS (area VARCHAR(64), device VARCHAR(64))

    Each tag creates a child table: ``tags_{area}_{device}_{tag}``
    """

    def __init__(self, host: str, port: int, user: str, password: str,
                 database: str) -> None:
        self._host = host
        self._port = port
        self._user = user
        self._password = password
        self._database = database
        self._conn: Any = None
        self._connected = False

        # Buffer for batch writes
        self._buffer: list[tuple[str, str, str, float, int]] = []
        self._lock = threading.Lock()
        self._total_records = 0

    def connect(self) -> bool:
        """Connect to TDengine and initialize schema."""
        try:
            import taosws
            dsn = f"taosws://{self._user}:{self._password}@{self._host}:{self._port}"
            self._conn = taosws.connect(dsn)

            # Create database if not exists
            self._conn.execute(
                f"CREATE DATABASE IF NOT EXISTS {self._database} "
                f"KEEP 365 DAYS 10 BLOCKS 4"
            )
            self._conn.execute(f"USE {self._database}")

            # Create super table if not exists
            self._conn.execute("""
                CREATE STABLE IF NOT EXISTS tags_ts (
                    ts TIMESTAMP,
                    value DOUBLE,
                    quality INT
                ) TAGS (
                    area VARCHAR(64),
                    device VARCHAR(64)
                )
            """)

            self._connected = True
            logger.info(
                "TDengine connected: %s:%s/%s",
                self._host, self._port, self._database,
            )
            return True
        except Exception as exc:
            logger.warning("TDengine connection failed: %s", exc)
            return False

    def disconnect(self) -> None:
        if self._conn:
            try:
                self._conn.close()
            except Exception:
                pass

    def write(self, area: str, device: str, tag: str, value: float,
              quality: int = 0) -> None:
        """Write a data point to TDengine (buffered)."""
        ts = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
        with self._lock:
            self._buffer.append((area, device, tag, ts, value, quality))
            self._total_records += 1
            if len(self._buffer) >= settings.batch_size:
                self._flush_locked()

    def _flush_locked(self) -> None:
        if not self._buffer or not self._connected:
            return
        try:
            sql = (
                f"INSERT INTO tags_ts USING tags_ts TAGS(?, ?) VALUES(?, ?, ?)"
            )
            stmt = self._conn.statement(sql)
            invalid: list[tuple[str, str, str]] = []
            for area, device, tag, ts, value, quality in self._buffer:
                if not _SAFE_TAG_RE.match(area) or not _SAFE_TAG_RE.match(device) or not _SAFE_TAG_RE.match(tag):
                    invalid.append((area, device, tag))
                    continue
                child_table = f"tags_{area}_{device}_{tag}"
                stmt.execute([area, device, ts, value, quality],
                              table=child_table)
            if invalid:
                logger.warning("Skipped %d records with unsafe tag components", len(invalid))
            logger.debug("Flushed %d records to TDengine", len(self._buffer))
            self._buffer.clear()
        except Exception as exc:
            logger.error("TDengine flush failed: %s", exc)

    def flush(self) -> None:
        with self._lock:
            self._flush_locked()

    def query(self, tag_name: str, from_ts: str, to_ts: str,
              limit: int = 1000) -> list[dict[str, Any]]:
        """Query time-series data from TDengine."""
        if not self._connected:
            return []

        parts = tag_name.split("/", 2)
        area = parts[0] if len(parts) > 0 else ""
        device = parts[1] if len(parts) > 1 else ""
        tag = parts[2] if len(parts) > 2 else ""

        if not _SAFE_TAG_RE.match(area) or not _SAFE_TAG_RE.match(device) or not _SAFE_TAG_RE.match(tag):
            logger.error(
                "Rejected tag_name with unsafe components: area=%r device=%r tag=%r",
                area, device, tag,
            )
            return []

        try:
            child_table = f"tags_{area}_{device}_{tag}"
            from_dt = from_ts.replace("T", " ").replace("Z", "")
            to_dt = to_ts.replace("T", " ").replace("Z", "")

            if not _SAFE_TS_RE.match(from_dt) or not _SAFE_TS_RE.match(to_dt):
                logger.error("Rejected unsafe timestamp: from=%r to=%r", from_dt, to_dt)
                return []

            sql = (
                f"SELECT ts, value, quality FROM {self._database}.{child_table} "
                f"WHERE ts >= ? AND ts <= ? ORDER BY ts DESC LIMIT ?"
            )
            stmt = self._conn.statement(sql)
            stmt.bind_param([from_dt, to_dt, limit])
            stmt.execute()

            rows: list[dict[str, Any]] = []
            for row in stmt:
                rows.append({
                    "ts": str(row[0]) if row[0] else "",
                    "value": float(row[1]) if row[1] is not None else 0.0,
                    "quality": int(row[2]) if row[2] is not None else 0,
                })
            rows.reverse()
            return rows
        except Exception as exc:
            logger.error("TDengine query failed for %s: %s", tag_name, exc)
            return []

    def query_multi(self, tag_names: list[str], from_ts: str, to_ts: str,
                    limit: int = 1000) -> dict[str, list[dict[str, Any]]]:
        result: dict[str, list[dict[str, Any]]] = {}
        for tag_name in tag_names:
            data = self.query(tag_name, from_ts, to_ts, limit)
            result[tag_name] = data
        return result

    @property
    def connected(self) -> bool:
        return self._connected

    @property
    def stats(self) -> dict[str, Any]:
        return {
            "backend": "tdengine",
            "connected": self._connected,
            "total_records": self._total_records,
            "buffer_size": len(self._buffer),
        }


class Storage:
    """Unified storage layer with automatic fallback.

    When TDengine is unavailable or mock mode is enabled,
    falls back to JSON file storage.
    """

    def __init__(self) -> None:
        self._json = JsonStorage(settings.data_dir)
        self._tdengine: Optional[TdengineStorage] = None
        self._backend: str = "json"

        if not settings.mock_mode:
            self._try_tdengine()

    def _try_tdengine(self) -> None:
        td = TdengineStorage(
            host=settings.tdengine_host,
            port=settings.tdengine_port,
            user=settings.tdengine_user,
            password=settings.tdengine_password,
            database=settings.tdengine_database,
        )
        if td.connect():
            self._tdengine = td
            self._backend = "tdengine"
            logger.info("Storage backend: TDengine")
        else:
            logger.info(
                "TDengine unavailable — falling back to JSON file storage"
            )
            self._backend = "json"

    def write(self, tag_name: str, value: float, quality: int = 0) -> None:
        """Write a data point using the active backend.

        For TDengine, the tag_name is parsed as area/device/tag for
        child table creation.
        """
        if self._tdengine and self._backend == "tdengine":
            parts = tag_name.split("/", 2)
            area = parts[0] if len(parts) > 0 else ""
            device = parts[1] if len(parts) > 1 else ""
            tag = parts[2] if len(parts) > 2 else ""
            self._tdengine.write(area, device, tag, value, quality)
        else:
            self._json.write(tag_name, value, quality)

    def flush(self) -> None:
        if self._tdengine:
            self._tdengine.flush()
        self._json.flush()

    def query(self, tag_name: str, from_ts: str, to_ts: str,
              limit: int = 1000) -> list[dict[str, Any]]:
        if self._tdengine and self._backend == "tdengine":
            return self._tdengine.query(tag_name, from_ts, to_ts, limit)
        return self._json.query(tag_name, from_ts, to_ts, limit)

    def query_multi(self, tag_names: list[str], from_ts: str, to_ts: str,
                    limit: int = 1000) -> dict[str, list[dict[str, Any]]]:
        if self._tdengine and self._backend == "tdengine":
            return self._tdengine.query_multi(tag_names, from_ts, to_ts, limit)
        return self._json.query_multi(tag_names, from_ts, to_ts, limit)

    @property
    def stats(self) -> dict[str, Any]:
        if self._tdengine and self._backend == "tdengine":
            return self._tdengine.stats
        return self._json.stats


# Singleton
storage = Storage()
