"""
Huayan V0.5.x — Marketplace Service E2E contract tests.

Validates marketplace service REST API contracts: health, model CRUD,
publish, download, and delete endpoints. Uses FastAPI TestClient with
mocked storage backend.
"""
from __future__ import annotations

import json
import io
from unittest.mock import MagicMock, patch

import pytest
from fastapi.testclient import TestClient


@pytest.fixture
def client():
    """Create TestClient with mocked storage."""
    from service_loader import load_service_main
    app_mod = load_service_main("marketplace")

    app_mod.local_storage = MagicMock()
    app_mod.local_storage.list_models.return_value = []

    # For get_model — default to None (404).
    app_mod.local_storage.get_model.return_value = None

    return TestClient(app_mod.app)


class TestMarketplaceHealthE2E:
    """Health endpoint contract."""

    def test_health_returns_200(self, client):
        resp = client.get("/api/v1/health")
        assert resp.status_code == 200

    def test_health_has_required_fields(self, client):
        resp = client.get("/api/v1/health")
        body = resp.json()
        for field in ("status", "service", "version", "models_published"):
            assert field in body, f"Missing: {field}"

    def test_health_service_name(self, client):
        resp = client.get("/api/v1/health")
        assert resp.json()["service"] == "huayan-marketplace"


class TestMarketplaceModelE2E:
    """Model CRUD: list, get, delete contract shapes."""

    def test_list_models_returns_200(self, client):
        resp = client.get("/api/v1/models")
        assert resp.status_code == 200

    def test_list_models_response_structure(self, client):
        resp = client.get("/api/v1/models")
        body = resp.json()
        assert "models" in body
        assert "total" in body
        assert isinstance(body["models"], list)

    def test_get_nonexistent_model_returns_404(self, client):
        from service_loader import load_service_main
        app_mod = load_service_main("marketplace")
        app_mod.local_storage.get_model.return_value = None
        resp = client.get("/api/v1/models/nonexistent-id")
        assert resp.status_code == 404

    def test_delete_nonexistent_model_returns_404(self, client):
        from service_loader import load_service_main
        app_mod = load_service_main("marketplace")
        app_mod.local_storage.delete_model.return_value = False
        resp = client.delete("/api/v1/models/nonexistent-id")
        assert resp.status_code == 404


class TestMarketplacePublishE2E:
    """Publish endpoint: upload, validation, contract."""

    def test_publish_without_file_returns_422(self, client):
        resp = client.post("/api/v1/models/publish")
        # FastAPI requires multipart file.
        assert resp.status_code == 422

    def test_publish_with_empty_file_returns_400(self, client):
        from service_loader import load_service_main
        app_mod = load_service_main("marketplace")
        app_mod.local_storage.publish_model.return_value = {
            "id": "model-1", "name": "test", "version": "1.0"
        }
        resp = client.post(
            "/api/v1/models/publish",
            files={"file": ("model.pkl", b"", "application/octet-stream")},
            data={"name": "test", "version": "1.0"},
        )
        assert resp.status_code == 400

    def test_publish_success_structure(self, client):
        from service_loader import load_service_main
        app_mod = load_service_main("marketplace")
        app_mod.local_storage.publish_model.return_value = {
            "id": "model-1", "name": "test-model", "version": "1.0"
        }
        resp = client.post(
            "/api/v1/models/publish",
            files={"file": ("model.pkl", b"not empty", "application/octet-stream")},
            data={"name": "test-model", "version": "1.0"},
        )
        assert resp.status_code == 200
        body = resp.json()
        assert body["success"] is True
        assert "model" in body
        assert body["model"]["name"] == "test-model"


class TestMarketplaceE2EWorkflow:
    """Full E2E: health → publish → list → get → delete workflow."""

    def test_e2e_publish_list_delete_workflow(self, client):
        from service_loader import load_service_main
        app_mod = load_service_main("marketplace")

        mock_model = {"id": "model-1", "name": "e2e-model", "version": "1.0"}

        # 1. Health.
        r1 = client.get("/api/v1/health")
        assert r1.status_code == 200

        # 2. List (initially empty).
        r2 = client.get("/api/v1/models")
        assert r2.status_code == 200
        assert r2.json()["total"] == 0

        # 3. Publish.
        app_mod.local_storage.publish_model.return_value = mock_model
        r3 = client.post(
            "/api/v1/models/publish",
            files={"file": ("model.pkl", b"model bytes", "application/octet-stream")},
            data={"name": "e2e-model", "version": "1.0"},
        )
        assert r3.status_code == 200
        assert r3.json()["success"] is True

        # 4. List (now has 1).
        app_mod.local_storage.list_models.return_value = [mock_model]
        r4 = client.get("/api/v1/models")
        assert r4.json()["total"] == 1

        # 5. Get by ID.
        app_mod.local_storage.get_model.return_value = mock_model
        r5 = client.get("/api/v1/models/model-1")
        assert r5.status_code == 200
        assert r5.json()["model"]["id"] == "model-1"

        # 6. Delete.
        app_mod.local_storage.delete_model.return_value = True
        r6 = client.delete("/api/v1/models/model-1")
        assert r6.status_code == 200
        assert r6.json()["success"] is True
