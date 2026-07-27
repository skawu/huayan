"""
Playwright API contract tests for Huayan History Service.

Endpoints tested:
  - GET /api/v1/health              — Health check with stats
  - GET /api/v1/history?tag=...     — Single tag time-series query
  - GET /api/v1/trend?tags=...      — Multi-tag query for Trend charts

Schema reference: services/history/src/api/routes.py
"""

from __future__ import annotations

import pytest
from playwright.sync_api import APIRequestContext


# ── health ─────────────────────────────────────────────────────────


class TestHistoryHealth:
    """GET /api/v1/health — health check with stats."""

    def test_health_status_ok(self, history_request_context: APIRequestContext, history_alive: bool):
        """7. Validate health endpoint returns 200 with stats."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/health")
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        # Schema validation
        assert body["service"] == "history-service"
        assert isinstance(body["version"], str)
        assert isinstance(body["uptime_seconds"], int) or isinstance(body["uptime_seconds"], float)
        assert isinstance(body["mqtt_connected"], bool)
        assert isinstance(body["ingested_records"], int)
        assert isinstance(body["backend"], str)
        assert isinstance(body["total_records"], int)
        assert body["status"] in ("ok", "degraded")

    def test_health_returns_version(self, history_request_context: APIRequestContext, history_alive: bool):
        """8. Verify version is a non-empty semver string."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/health")
        assert resp.status == 200
        body = resp.json()
        assert len(body["version"]) > 0
        assert body["uptime_seconds"] >= 0


# ── history ────────────────────────────────────────────────────────


class TestHistoryQuery:
    """GET /api/v1/history?tag=... — single tag time-series query."""

    def test_history_with_valid_tag(self, history_request_context: APIRequestContext, history_alive: bool):
        """9. Query history with a valid tag returns 200."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/history", params={
            "tag": "test",
            "limit": 10,
        })
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        assert body["tag"] == "test"
        assert isinstance(body["from_ts"], str)
        assert isinstance(body["to_ts"], str)
        assert isinstance(body["count"], int)
        assert isinstance(body["data"], list)
        assert body["count"] >= 0
        assert body["count"] == len(body["data"])

        # Validate data point structure if present
        for dp in body["data"]:
            assert "ts" in dp
            assert "value" in dp

    def test_history_with_missing_tag_returns_400(self, history_request_context: APIRequestContext, history_alive: bool):
        """10. Missing tag parameter should return 400."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/history")
        assert resp.status == 400, f"Expected 400, got {resp.status}"

    def test_history_with_time_range(self, history_request_context: APIRequestContext, history_alive: bool):
        """11. Query history within a specific time range."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/history", params={
            "tag": "test",
            "from": "2026-06-05T00:00:00Z",
            "to": "2026-06-06T00:00:00Z",
            "limit": 100,
        })
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()
        assert body["count"] >= 0
        assert body["data"] is not None


# ── trend ──────────────────────────────────────────────────────────


class TestHistoryTrend:
    """GET /api/v1/trend?tags=... — multi-tag trend query."""

    def test_trend_with_single_tag(self, history_request_context: APIRequestContext, history_alive: bool):
        """12. Trend query with a single tag returns 200."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/trend", params={
            "tags": "sensor01",
            "limit": 10,
        })
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        assert isinstance(body["tags"], list)
        assert "sensor01" in body["tags"]
        assert isinstance(body["from_ts"], str)
        assert isinstance(body["to_ts"], str)
        assert isinstance(body["data"], dict)
        # Data keys should match the requested tags
        for tag in body["tags"]:
            assert tag in body["data"]

    def test_trend_with_multiple_tags(self, history_request_context: APIRequestContext, history_alive: bool):
        """13. Trend query with multiple comma-separated tags."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/trend", params={
            "tags": "sensor01,sensor02",
            "limit": 10,
        })
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()
        assert len(body["tags"]) == 2
        assert "sensor01" in body["tags"]
        assert "sensor02" in body["tags"]

        # Each tag should have data entries
        for tag in body["tags"]:
            assert tag in body["data"]
            for dp in body["data"][tag]:
                assert "ts" in dp
                assert "value" in dp

    def test_trend_missing_tags_returns_400(self, history_request_context: APIRequestContext, history_alive: bool):
        """14. Missing tags parameter should return 400."""
        if not history_alive:
            pytest.skip("History Service is not running")

        resp = history_request_context.get("/api/v1/trend")
        assert resp.status == 400, f"Expected 400, got {resp.status}"
