"""
Playwright API contract tests for Huayan Marketplace Service.

Endpoints tested:
  - GET /api/v1/health           — Health check
  - GET /api/v1/models            — List published models
  - GET /api/v1/models/{id}       — Get single model metadata

Schema reference: services/marketplace/src/api/routes.py
"""

from __future__ import annotations

import pytest
from playwright.sync_api import APIRequestContext


# ── health ─────────────────────────────────────────────────────────


class TestMarketplaceHealth:
    """GET /api/v1/health — health check."""

    def test_health_status_ok(self, marketplace_request_context: APIRequestContext, marketplace_alive: bool):
        """15. Validate health endpoint returns 200 with correct schema."""
        if not marketplace_alive:
            pytest.skip("Marketplace Service is not running")

        resp = marketplace_request_context.get("/api/v1/health")
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        assert body["status"] == "ok"
        assert body["service"] == "huayan-marketplace"
        assert isinstance(body["version"], str)
        assert isinstance(body["models_published"], int)

    def test_health_version_string(self, marketplace_request_context: APIRequestContext, marketplace_alive: bool):
        """16. Verify version is a non-empty semver string."""
        if not marketplace_alive:
            pytest.skip("Marketplace Service is not running")

        resp = marketplace_request_context.get("/api/v1/health")
        assert resp.status == 200
        body = resp.json()
        assert len(body["version"]) > 0
        assert body["models_published"] >= 0


# ── list models ────────────────────────────────────────────────────


class TestMarketplaceListModels:
    """GET /api/v1/models — list published models."""

    def test_list_models_returns_200(self, marketplace_request_context: APIRequestContext, marketplace_alive: bool):
        """17. Validate list models endpoint returns 200 with correct structure."""
        if not marketplace_alive:
            pytest.skip("Marketplace Service is not running")

        resp = marketplace_request_context.get("/api/v1/models")
        assert resp.status == 200, f"Expected 200, got {resp.status}"
        body = resp.json()

        assert "models" in body
        assert "total" in body
        assert isinstance(body["models"], list)
        assert isinstance(body["total"], int)
        assert body["total"] == len(body["models"])

    def test_list_models_item_structure(self, marketplace_request_context: APIRequestContext, marketplace_alive: bool):
        """18. Validate each model item has expected metadata fields."""
        if not marketplace_alive:
            pytest.skip("Marketplace Service is not running")

        resp = marketplace_request_context.get("/api/v1/models")
        assert resp.status == 200
        body = resp.json()

        for model in body["models"]:
            # Every model must have an id, name, and version
            assert "id" in model, f"Model missing 'id': {model}"
            assert "name" in model, f"Model missing 'name': {model}"
            assert "version" in model, f"Model missing 'version': {model}"
            assert isinstance(model["id"], str)
            assert isinstance(model["name"], str)
            assert isinstance(model["version"], str)
            # Optional fields
            if "description" in model and model["description"] is not None:
                assert isinstance(model["description"], str)
            if "filename" in model and model["filename"] is not None:
                assert isinstance(model["filename"], str)


# ── get single model ───────────────────────────────────────────────


class TestMarketplaceGetModel:
    """GET /api/v1/models/{id} — get single model metadata."""

    def test_get_nonexistent_model_returns_404(self, marketplace_request_context: APIRequestContext, marketplace_alive: bool):
        """19. Querying a non-existent model ID returns 404."""
        if not marketplace_alive:
            pytest.skip("Marketplace Service is not running")

        resp = marketplace_request_context.get("/api/v1/models/nonexistent-id-xyz")
        assert resp.status == 404, f"Expected 404, got {resp.status}"
        body = resp.json()
        assert "detail" in body

    def test_get_model_with_first_listed(self, marketplace_request_context: APIRequestContext, marketplace_alive: bool):
        """20. Fetch first model from list and verify its metadata via get-by-id."""
        if not marketplace_alive:
            pytest.skip("Marketplace Service is not running")

        # First, list models to get an ID
        list_resp = marketplace_request_context.get("/api/v1/models")
        assert list_resp.status == 200
        models = list_resp.json()["models"]

        if not models:
            pytest.skip("No published models to test with")

        model_id = models[0]["id"]
        resp = marketplace_request_context.get(f"/api/v1/models/{model_id}")
        assert resp.status == 200, f"Expected 200 for model '{model_id}', got {resp.status}"
        body = resp.json()

        assert "model" in body
        model_data = body["model"]
        assert model_data["id"] == model_id
        assert isinstance(model_data["name"], str)
        assert isinstance(model_data["version"], str)
