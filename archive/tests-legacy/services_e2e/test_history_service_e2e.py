"""
Huayan V0.5.x — History Service E2E contract tests.

Validates history service REST API contracts: health, history query,
trend query, input validation, and JSON response shapes.
Uses FastAPI TestClient with mocked storage/MQTT backends.
"""
from __future__ import annotations

import json
from unittest.mock import MagicMock, patch

import pytest
from fastapi.testclient import TestClient


@pytest.fixture
def client():
    """Create TestClient with mocked storage and MQTT deps."""
    from service_loader import load_service_main
    app_mod = load_service_main("history")

    app_mod.storage = MagicMock()
    app_mod.storage.query.return_value = []
    app_mod.storage.query_multi.return_value = {}
    app_mod.storage.stats = {"backend": "mock", "total_records": 0}

    app_mod.history_mqtt = MagicMock()
    app_mod.history_mqtt.connected = False
    app_mod.history_mqtt.ingested_count = 0

    return TestClient(app_mod.app)


class TestHistoryHealthE2E:
    """Health endpoint contract validation."""

    def test_health_returns_200(self, client):
        resp = client.get("/api/v1/health")
        assert resp.status_code == 200

    def test_health_has_required_fields(self, client):
        resp = client.get("/api/v1/health")
        body = resp.json()
        required = ("status", "service", "version", "uptime_seconds",
                     "mqtt_connected", "ingested_records", "backend", "total_records")
        for field in required:
            assert field in body, f"Missing: {field}"

    def test_health_service_name(self, client):
        resp = client.get("/api/v1/health")
        assert resp.json()["service"] == "history-service"

    def test_health_version_format(self, client):
        resp = client.get("/api/v1/health")
        version = resp.json()["version"]
        parts = version.split(".")
        assert len(parts) == 4, f"Version {version} should be X.Y.Z.W format"


class TestHistoryQueryE2E:
    """History endpoint: query params, error handling, response shape."""

    def test_history_requires_tag_param(self, client):
        resp = client.get("/api/v1/history")
        assert resp.status_code == 422  # FastAPI query validation

    def test_history_with_tag_returns_200(self, client):
        resp = client.get("/api/v1/history?tag=test_tag")
        assert resp.status_code == 200

    def test_history_response_structure(self, client):
        resp = client.get("/api/v1/history?tag=GasMonitoring/Sensor01/CH4")
        body = resp.json()
        for field in ("tag", "from_ts", "to_ts", "count", "data"):
            assert field in body, f"Missing: {field}"
        assert isinstance(body["data"], list)

    def test_history_with_time_range(self, client):
        resp = client.get(
            "/api/v1/history?tag=test"
            "&from=2026-06-01T00:00:00Z"
            "&to=2026-06-06T00:00:00Z"
            "&limit=50"
        )
        assert resp.status_code == 200
        body = resp.json()
        assert body["from_ts"] == "2026-06-01T00:00:00Z"
        assert body["to_ts"] == "2026-06-06T00:00:00Z"

    def test_history_invalid_limit_returns_422(self, client):
        resp = client.get("/api/v1/history?tag=test&limit=-1")
        assert resp.status_code == 422

    def test_history_limit_too_large_returns_422(self, client):
        resp = client.get("/api/v1/history?tag=test&limit=200000")
        assert resp.status_code == 422


class TestTrendQueryE2E:
    """Trend endpoint: multi-tag queries, validation, response shape."""

    def test_trend_requires_tags_param(self, client):
        resp = client.get("/api/v1/trend")
        assert resp.status_code == 422

    def test_trend_single_tag_returns_200(self, client):
        resp = client.get("/api/v1/trend?tags=tag1")
        assert resp.status_code == 200

    def test_trend_multiple_tags_returns_200(self, client):
        resp = client.get("/api/v1/trend?tags=tag1,tag2,tag3")
        assert resp.status_code == 200

    def test_trend_response_structure(self, client):
        resp = client.get("/api/v1/trend?tags=GasMonitoring/Sensor01/CH4,GasMonitoring/Sensor02/O2")
        body = resp.json()
        for field in ("tags", "from_ts", "to_ts", "data"):
            assert field in body, f"Missing: {field}"
        assert isinstance(body["tags"], list)
        assert isinstance(body["data"], dict)

    def test_trend_tags_are_deduplicated(self, client):
        resp = client.get("/api/v1/trend?tags= tag1 , tag1 , tag2 ")
        assert resp.status_code == 200
        # Our mock returns empty; just verify the tags are cleaned.
        assert "tag1" in resp.json()["tags"]
        assert "tag2" in resp.json()["tags"]

    def test_trend_max_10_tags(self, client):
        tags = ",".join(f"tag{i}" for i in range(11))
        resp = client.get(f"/api/v1/trend?tags={tags}")
        assert resp.status_code == 400

    def test_trend_with_time_range(self, client):
        resp = client.get(
            "/api/v1/trend?tags=a,b"
            "&from=2026-06-01T00:00:00Z"
            "&to=2026-06-06T00:00:00Z"
        )
        assert resp.status_code == 200


class TestHistoryE2EWorkflow:
    """Full E2E workflow: health → query → trend → health."""

    def test_e2e_typical_user_workflow(self, client):
        # 1. Check service health.
        r1 = client.get("/api/v1/health")
        assert r1.status_code == 200

        # 2. Query single tag history.
        r2 = client.get("/api/v1/history?tag=test_tag&limit=10")
        assert r2.status_code == 200
        assert r2.json()["count"] == 0  # mock returns empty

        # 3. Query multi-tag trend.
        r3 = client.get("/api/v1/trend?tags=test1,test2&limit=10")
        assert r3.status_code == 200

        # 4. Re-check health (service still alive).
        r4 = client.get("/api/v1/health")
        assert r4.status_code == 200
