"""
Huayan V0.5.x — MES Integration Service E2E contract tests.

Validates MES service REST API contracts: health, production orders,
quality results, device status reporting, tag mappings, and connection
test. Uses FastAPI TestClient with mocked MES gateway backend.
"""
from __future__ import annotations

import json
from unittest.mock import AsyncMock, MagicMock, patch

import pytest
from fastapi.testclient import TestClient


@pytest.fixture
def client():
    """Create TestClient with mocked MES gateway and tag mapper."""
    from service_loader import load_service_main
    app_mod = load_service_main("integration/mes")

    app_mod.mes_gateway = MagicMock()
    app_mod.mes_gateway.configured = False
    app_mod.mes_gateway.acknowledge_order = MagicMock()
    app_mod.mes_gateway.report_device_status = MagicMock()
    app_mod.mes_gateway.test_connection = AsyncMock(
        return_value=(True, "Connection successful")
    )

    app_mod.tag_mapper = MagicMock()
    app_mod.tag_mapper.list_mappings.return_value = []
    app_mod.tag_mapper.set_mapping = MagicMock()
    app_mod.tag_mapper.save = MagicMock()
    app_mod.tag_mapper.delete_mapping.return_value = True

    # In-memory stores (initialized here for test isolation).
    app_mod._orders: dict = {}
    app_mod._quality_results: dict = {}
    app_mod._device_statuses: dict = {}

    return TestClient(app_mod.app)


class TestMESHealthE2E:
    def test_health_returns_200(self, client):
        resp = client.get("/api/v1/health")
        assert resp.status_code == 200

    def test_health_has_required_fields(self, client):
        resp = client.get("/api/v1/health")
        body = resp.json()
        for field in ("status", "service", "version"):
            assert field in body, f"Missing: {field}"

    def test_health_service_name(self, client):
        resp = client.get("/api/v1/health")
        assert resp.json()["service"] == "huayan-mes-integration"


class TestMESOrdersE2E:
    """Production order: receive, list, validation."""

    def test_receive_order_missing_fields_returns_400(self, client):
        resp = client.post("/api/v1/orders", json={"product_code": "P001"})
        assert resp.status_code == 400

    def test_receive_order_minimal_returns_200(self, client):
        resp = client.post("/api/v1/orders", json={
            "order_id": "ORD-001",
            "product_code": "P001",
            "quantity": 100,
        })
        assert resp.status_code == 200
        assert resp.json()["success"] is True

    def test_list_orders_returns_array(self, client):
        # First create an order.
        client.post("/api/v1/orders", json={
            "order_id": "ORD-001", "product_code": "P001", "quantity": 50
        })
        resp = client.get("/api/v1/orders")
        assert resp.status_code == 200
        body = resp.json()
        assert "orders" in body
        assert body["total"] == 1

    def test_filter_orders_by_status(self, client):
        client.post("/api/v1/orders", json={
            "order_id": "ORD-001", "product_code": "P001",
            "quantity": 100, "status": "released"
        })
        resp = client.get("/api/v1/orders?status=released")
        assert resp.status_code == 200
        assert resp.json()["total"] == 1

        resp = client.get("/api/v1/orders?status=completed")
        assert resp.json()["total"] == 0


class TestMESQualityE2E:
    def test_receive_quality_missing_fields_returns_400(self, client):
        resp = client.post("/api/v1/quality/results", json={"result_id": "Q001"})
        assert resp.status_code == 400

    def test_receive_quality_invalid_result_returns_400(self, client):
        resp = client.post("/api/v1/quality/results", json={
            "result_id": "Q001", "order_id": "O001",
            "product_code": "P001", "inspection_type": "visual",
            "result": "invalid_status",
        })
        assert resp.status_code == 400

    def test_receive_quality_valid_returns_200(self, client):
        resp = client.post("/api/v1/quality/results", json={
            "result_id": "Q001", "order_id": "O001",
            "product_code": "P001", "inspection_type": "visual",
            "result": "pass",
        })
        assert resp.status_code == 200
        assert resp.json()["success"] is True

    def test_list_quality_after_insert(self, client):
        client.post("/api/v1/quality/results", json={
            "result_id": "Q001", "order_id": "O001",
            "product_code": "P001", "inspection_type": "dimension",
            "result": "pass",
        })
        resp = client.get("/api/v1/quality/results")
        assert resp.status_code == 200
        assert resp.json()["total"] == 1

    def test_filter_quality_by_order(self, client):
        client.post("/api/v1/quality/results", json={
            "result_id": "Q001", "order_id": "O001",
            "product_code": "P001", "inspection_type": "visual",
            "result": "pass",
        })
        resp = client.get("/api/v1/quality/results?order_id=O999")
        assert resp.json()["total"] == 0

        resp = client.get("/api/v1/quality/results?order_id=O001")
        assert resp.json()["total"] == 1


class TestMESDeviceStatusE2E:
    def test_report_device_missing_fields_returns_400(self, client):
        resp = client.post("/api/v1/devices/report", json={"status": "online"})
        assert resp.status_code == 400

    def test_report_device_invalid_status_returns_400(self, client):
        resp = client.post("/api/v1/devices/report", json={
            "device_id": "D001", "status": "broken"
        })
        assert resp.status_code == 400

    def test_report_device_valid_returns_200(self, client):
        resp = client.post("/api/v1/devices/report", json={
            "device_id": "D001", "status": "online",
        })
        assert resp.status_code == 200
        assert resp.json()["success"] is True

    def test_list_devices_after_report(self, client):
        client.post("/api/v1/devices/report", json={
            "device_id": "D001", "status": "online"
        })
        resp = client.get("/api/v1/device-status")
        assert resp.status_code == 200
        assert resp.json()["total"] == 1

    def test_filter_device_by_id(self, client):
        client.post("/api/v1/devices/report", json={
            "device_id": "D001", "status": "online"
        })
        resp = client.get("/api/v1/device-status?device_id=D001")
        assert resp.json()["total"] == 1

        resp = client.get("/api/v1/device-status?device_id=D999")
        assert resp.json()["total"] == 0


class TestMESMappingsE2E:
    def test_create_mapping_missing_fields_returns_400(self, client):
        resp = client.post("/api/v1/mappings", json={"tag_name": "T001"})
        assert resp.status_code == 400

    def test_create_mapping_valid_returns_200(self, client):
        resp = client.post("/api/v1/mappings", json={
            "tag_name": "Temp_Sensor_01", "mes_field": "ProcessTemp",
        })
        assert resp.status_code == 200
        assert resp.json()["success"] is True

    def test_list_mappings(self, client):
        resp = client.get("/api/v1/mappings")
        assert resp.status_code == 200
        assert "mappings" in resp.json()

    def test_delete_nonexistent_mapping_returns_404(self, client):
        from service_loader import load_service_main
        app_mod = load_service_main("integration/mes")
        app_mod.tag_mapper.delete_mapping.return_value = False
        resp = client.delete("/api/v1/mappings/nonexistent")
        assert resp.status_code == 404


class TestMESConnectionTestE2E:
    def test_test_connection_returns_200(self, client):
        resp = client.post("/api/v1/test-connection", json={})
        assert resp.status_code == 200

    def test_test_connection_response_structure(self, client):
        resp = client.post("/api/v1/test-connection", json={
            "endpoint_url": "http://mes.example.com/api",
        })
        body = resp.json()
        assert "success" in body
        assert "reachable" in body
        assert "message" in body


class TestMESE2EWorkflow:
    """Full MES integration workflow: order → quality → device → mapping."""

    def test_e2e_isa95_workflow(self, client):
        # 1. Health.
        r1 = client.get("/api/v1/health")
        assert r1.status_code == 200

        # 2. Receive production order (ISA-95 style).
        r2 = client.post("/api/v1/orders", json={
            "order_id": "PROD-2026-001", "product_code": "WIDGET-A",
            "quantity": 500, "unit": "pcs",
            "status": "released",
            "due_date": "2026-06-15T00:00:00Z",
        })
        assert r2.status_code == 200

        # 3. Report device status.
        r3 = client.post("/api/v1/devices/report", json={
            "device_id": "ASSEMBLY_LINE_1", "status": "online",
        })
        assert r3.status_code == 200

        # 4. Create tag mapping.
        r4 = client.post("/api/v1/mappings", json={
            "tag_name": "Line1_Speed", "mes_field": "ProductionRate",
        })
        assert r4.status_code == 200

        # 5. Submit quality result.
        r5 = client.post("/api/v1/quality/results", json={
            "result_id": "Q-PROD-2026-001-1", "order_id": "PROD-2026-001",
            "product_code": "WIDGET-A", "inspection_type": "dimension",
            "result": "pass", "measured_value": 10.05,
            "tolerance_min": 9.95, "tolerance_max": 10.05,
        })
        assert r5.status_code == 200

        # 6. Verify all data is present.
        assert client.get("/api/v1/orders").json()["total"] == 1
        assert client.get("/api/v1/device-status").json()["total"] == 1
        assert client.get("/api/v1/quality/results").json()["total"] == 1

        # 7. Re-check health.
        r7 = client.get("/api/v1/health")
        assert r7.status_code == 200
