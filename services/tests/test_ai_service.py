"""
Playwright API contract tests for Huayan AI Service.

Endpoints tested:
  - GET  /api/v1/health       — Health check
  - POST /api/v1/predict      — Input features → prediction
  - GET  /api/v1/models       — List loaded models

Schema reference: services/ai/src/api/routes.py
"""

from __future__ import annotations

import pytest
from playwright.sync_api import APIRequestContext


# ── health ─────────────────────────────────────────────────────────


class TestAiHealth:
    """GET /api/v1/health — health check."""

    def test_health_status_ok(self, ai_request_context: APIRequestContext, ai_alive: bool):
        """1. Validate health endpoint returns 200 with correct schema."""
        if not ai_alive:
            pytest.skip("AI Service is not running")

        resp = ai_request_context.get("/api/v1/health")
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        # Schema validation
        assert "status" in body
        assert body["status"] == "ok" or body["status"] == "degraded"
        assert isinstance(body["mqtt_connected"], bool)
        assert isinstance(body["models_loaded"], int)

    def test_health_response_fields(self, ai_request_context: APIRequestContext, ai_alive: bool):
        """2. Verify health response has all expected fields with correct types."""
        if not ai_alive:
            pytest.skip("AI Service is not running")

        resp = ai_request_context.get("/api/v1/health")
        assert resp.status == 200
        body = resp.json()

        # uptime is optional but if present must be string
        if "uptime" in body and body["uptime"] is not None:
            assert isinstance(body["uptime"], str)

        # Type checks
        assert isinstance(body["status"], str)
        assert body["models_loaded"] >= 0


# ── predict ────────────────────────────────────────────────────────


class TestAiPredict:
    """POST /api/v1/predict — prediction endpoint."""

    def test_predict_with_valid_features(self, ai_request_context: APIRequestContext, ai_alive: bool):
        """3. Send valid feature vector to predict endpoint."""
        if not ai_alive:
            pytest.skip("AI Service is not running")

        resp = ai_request_context.post("/api/v1/predict", data={
            "features": [5.1, 3.5, 1.4, 0.2],
            "model_name": "iris_classifier",
        })
        # Note: if the model isn't loaded, the service returns 404
        if resp.status == 404:
            body = resp.json()
            assert "detail" in body
            pytest.skip(f"AI Service model not loaded: {body['detail']}")

        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        # Schema validation
        assert isinstance(body["prediction"], int)
        assert isinstance(body["probabilities"], list)
        assert len(body["probabilities"]) > 0
        assert all(isinstance(p, (int, float)) for p in body["probabilities"])
        assert isinstance(body["model"], str)
        assert isinstance(body["timestamp"], str)

    def test_predict_empty_features_returns_error(self, ai_request_context: APIRequestContext, ai_alive: bool):
        """4. Empty feature vector should return 400."""
        if not ai_alive:
            pytest.skip("AI Service is not running")

        resp = ai_request_context.post("/api/v1/predict", data={
            "features": [],
            "model_name": "iris_classifier",
        })
        assert resp.status == 400, f"Expected 400 for empty features, got {resp.status}"
        body = resp.json()
        assert "detail" in body

    def test_predict_unknown_model_returns_404(self, ai_request_context: APIRequestContext, ai_alive: bool):
        """5. Unknown model name should return 404."""
        if not ai_alive:
            pytest.skip("AI Service is not running")

        resp = ai_request_context.post("/api/v1/predict", data={
            "features": [1.0, 2.0, 3.0, 4.0],
            "model_name": "nonexistent_model_xyz",
        })
        assert resp.status == 404, f"Expected 404 for unknown model, got {resp.status}"
        body = resp.json()
        assert "detail" in body


# ── models ─────────────────────────────────────────────────────────


class TestAiModels:
    """GET /api/v1/models — list loaded models."""

    def test_list_models_returns_list(self, ai_request_context: APIRequestContext, ai_alive: bool):
        """6. Validate models endpoint returns a list."""
        if not ai_alive:
            pytest.skip("AI Service is not running")

        resp = ai_request_context.get("/api/v1/models")
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        assert isinstance(body, list)
        # Each model item should have expected fields
        for model in body:
            assert isinstance(model["name"], str)
            assert "path" in model  # can be None
            assert isinstance(model["loaded_at"], str)
