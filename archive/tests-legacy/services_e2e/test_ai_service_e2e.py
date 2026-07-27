"""
Huayan V0.5.x — AI Service E2E contract tests.

Validates the AI service REST API contracts without running MQTT,
model loading, or marketplace downloads. Uses FastAPI TestClient.
"""
from __future__ import annotations

import json

import pytest
from fastapi.testclient import TestClient

# App import after path setup in conftest.
from service_loader import load_service_main

_mod = load_service_main("ai")
app = _mod.app

client = TestClient(app)


class TestAIHealthE2E:
    """Health endpoint: contract shape, status codes, mandatory fields."""

    def test_health_returns_200(self):
        resp = client.get("/api/v1/health")
        assert resp.status_code == 200

    def test_health_has_required_fields(self):
        resp = client.get("/api/v1/health")
        body = resp.json()
        for field in ("status", "mqtt_connected", "models_loaded"):
            assert field in body, f"Missing required field: {field}"

    def test_health_fields_have_correct_types(self):
        resp = client.get("/api/v1/health")
        body = resp.json()
        assert isinstance(body["status"], str)
        assert isinstance(body["mqtt_connected"], bool)
        assert isinstance(body["models_loaded"], int)

    def test_health_content_type_is_json(self):
        resp = client.get("/api/v1/health")
        assert resp.headers.get("content-type", "").startswith("application/json")


class TestAIPredictE2E:
    """Prediction endpoint: input validation, error handling, contract shape."""

    def test_predict_empty_features_returns_400(self):
        """Empty feature vector should be rejected."""
        resp = client.post(
            "/api/v1/predict",
            json={"features": [], "model_name": "iris_classifier"},
        )
        assert resp.status_code == 400

    def test_predict_missing_model_name_returns_422(self):
        """Missing model_name should fail Pydantic validation."""
        resp = client.post("/api/v1/predict", json={"features": [1.0, 2.0, 3.0]})
        assert resp.status_code == 422

    def test_predict_missing_features_returns_422(self):
        resp = client.post("/api/v1/predict", json={"model_name": "test"})
        assert resp.status_code == 422

    def test_predict_invalid_json_returns_422(self):
        resp = client.post("/api/v1/predict", content=b"not json",
                           headers={"Content-Type": "application/json"})
        assert resp.status_code in (400, 422)


class TestAIModelManagementE2E:
    """Model CRUD: load, list, unload contract shapes."""

    def test_list_models_returns_200(self):
        resp = client.get("/api/v1/models")
        assert resp.status_code == 200

    def test_list_models_is_array(self):
        resp = client.get("/api/v1/models")
        assert isinstance(resp.json(), list)

    def test_load_model_no_file_returns_failure(self):
        resp = client.post(
            "/api/v1/models/load",
            json={"name": "ghost_model", "path": "/nonexistent/model.pkl"},
        )
        assert resp.status_code == 200  # error handled gracefully
        body = resp.json()
        assert not body["success"]

    def test_unload_nonexistent_model(self):
        resp = client.post(
            "/api/v1/models/unload",
            json={"name": "never_loaded_model"},
        )
        body = resp.json()
        assert not body["success"]


class TestAIE2EPipeline:
    """Full E2E workflow simulation: predict, model management."""

    def test_e2e_health_then_list_then_health(self):
        """Simulate typical service startup check sequence."""
        # Client connects, checks health.
        r1 = client.get("/api/v1/health")
        assert r1.status_code == 200

        # Client fetches available models.
        r2 = client.get("/api/v1/models")
        assert r2.status_code == 200

        # Health again after operations.
        r3 = client.get("/api/v1/health")
        assert r3.status_code == 200

    def test_e2e_json_contract_consistency(self):
        """Verify all endpoints return valid JSON."""
        endpoints = [
            ("GET", "/api/v1/health"),
            ("GET", "/api/v1/models"),
        ]
        for method, path in endpoints:
            resp = client.request(method, path)
            assert resp.status_code == 200, f"{method} {path} failed"
            try:
                json.loads(resp.text)
            except json.JSONDecodeError:
                pytest.fail(f"{method} {path} returned invalid JSON")
