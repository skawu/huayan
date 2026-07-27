"""
Shared fixtures for Huayan microservice API contract tests.

Uses Playwright's APIRequestContext to make HTTP requests to
service endpoints. All services use FastAPI with /api/v1/ prefix.

Service ports:
  - AI Service:      8000
  - History Service: 8001
  - Marketplace:     8002
"""

from __future__ import annotations

import logging
from typing import Generator

import pytest
from playwright.sync_api import APIRequestContext, APIResponse, sync_playwright

logger = logging.getLogger(__name__)

# ── Service base URLs ──────────────────────────────────────────────

AI_SERVICE_URL = "http://localhost:8000"
HISTORY_SERVICE_URL = "http://localhost:8001"
MARKETPLACE_SERVICE_URL = "http://localhost:8002"

REQUEST_TIMEOUT = 5000  # 5 seconds


# ── helpers ────────────────────────────────────────────────────────


def _check_service_alive(url: str) -> bool:
    """Quick connectivity check — returns True if the service responds."""
    try:
        with sync_playwright() as pw:
            ctx = pw.request.new_context(base_url=url, timeout=REQUEST_TIMEOUT)
            resp = ctx.get("/api/v1/health")
            return resp.ok
    except Exception as exc:
        logger.warning("Service at %s is not available: %s", url, exc)
        return False


# ── session-scoped fixtures ────────────────────────────────────────


@pytest.fixture(scope="session")
def playwright_instance() -> Generator:
    """Single Playwright instance for the whole session."""
    with sync_playwright() as pw:
        yield pw


@pytest.fixture(scope="session")
def ai_request_context(playwright_instance) -> Generator[APIRequestContext, None, None]:
    """Playwright APIRequestContext pointed at the AI service."""
    ctx = playwright_instance.request.new_context(
        base_url=AI_SERVICE_URL,
        timeout=REQUEST_TIMEOUT,
        extra_http_headers={"Content-Type": "application/json"},
    )
    yield ctx
    ctx.dispose()


@pytest.fixture(scope="session")
def history_request_context(playwright_instance) -> Generator[APIRequestContext, None, None]:
    """Playwright APIRequestContext pointed at the History service."""
    ctx = playwright_instance.request.new_context(
        base_url=HISTORY_SERVICE_URL,
        timeout=REQUEST_TIMEOUT,
        extra_http_headers={"Content-Type": "application/json"},
    )
    yield ctx
    ctx.dispose()


@pytest.fixture(scope="session")
def marketplace_request_context(playwright_instance) -> Generator[APIRequestContext, None, None]:
    """Playwright APIRequestContext pointed at the Marketplace service."""
    ctx = playwright_instance.request.new_context(
        base_url=MARKETPLACE_SERVICE_URL,
        timeout=REQUEST_TIMEOUT,
        extra_http_headers={"Content-Type": "application/json"},
    )
    yield ctx
    ctx.dispose()


# ── test-level fixtures ────────────────────────────────────────────


@pytest.fixture
def ai_alive(ai_request_context: APIRequestContext) -> bool:
    """Check if the AI service is reachable before running tests."""
    return _check_service_alive(AI_SERVICE_URL)


@pytest.fixture
def history_alive(history_request_context: APIRequestContext) -> bool:
    """Check if the History service is reachable before running tests."""
    return _check_service_alive(HISTORY_SERVICE_URL)


@pytest.fixture
def marketplace_alive(marketplace_request_context: APIRequestContext) -> bool:
    """Check if the Marketplace service is reachable before running tests."""
    return _check_service_alive(MARKETPLACE_SERVICE_URL)


# ── custom skip marker ─────────────────────────────────────────────


def service_unavailable(service_name: str):
    """Return a pytest skip reason when a service is not running."""
    pytest.skip(f"{service_name} is not running — skipping test")
