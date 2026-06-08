> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: EN
> Pair: docs/04-development/extending-services.md

# Extending Huayan Services Guide

This guide explains how to add new microservices to the Huayan platform. Existing services cover real-time data, project management, user authentication, AI inference, model marketplace, MES integration, and historical data scenarios.

## 1. Service Directory Structure

New microservices go under `services/`. Use the AI service as a reference template:

```
services/my-new-service/
├── Dockerfile                    # Multi-stage build
├── pyproject.toml                # Project metadata
├── requirements.txt              # Dependency declaration
└── src/
    ├── __init__.py
    ├── main.py                   # FastAPI entry + lifecycle
    ├── config.py                 # Environment variable config
    └── api/
        ├── __init__.py
        └── routes.py             # REST API routes
```

## 2. Service Template (Python FastAPI + paho-mqtt)

### 2.1 Entry Point `src/main.py`

```python
"""
Huayan MyNewService — FastAPI application entry point.
"""

from __future__ import annotations
import logging
import uvicorn
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from src.config import settings
from src.api.routes import router

logging.basicConfig(
    level=getattr(logging, settings.log_level.upper(), logging.INFO),
    format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    datefmt="%Y-%m-%dT%H:%M:%S",
)

app = FastAPI(title="Huayan MyNewService", version="0.1.0")
app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])
app.include_router(router, prefix="/api/v1")
```

### 2.2 Configuration `src/config.py`

```python
from dataclasses import dataclass, field
import os

@dataclass(frozen=True)
class Settings:
    host: str = field(default_factory=lambda: os.getenv("MY_SERVICE_HOST", "0.0.0.0"))
    port: int = field(default_factory=lambda: int(os.getenv("MY_SERVICE_PORT", "8090")))
    log_level: str = field(default_factory=lambda: os.getenv("MY_SERVICE_LOG_LEVEL", "INFO"))
    mqtt_broker: str = field(default_factory=lambda: os.getenv("MQTT_BROKER", "localhost:1883"))

settings = Settings()
```

### 2.3 MQTT Client `src/mqtt/mqtt_client.py`

```python
import json
import paho.mqtt.client as mqtt
from src.config import settings

class MyServiceMQTT:
    def __init__(self):
        self.client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        self.client.on_connect = self.on_connect
        self.client.on_message = self.on_message

    def on_connect(self, client, userdata, flags, reason_code, properties):
        logging.info(f"MQTT connected: {reason_code}")
        client.subscribe("huayan/v1/tags/#")

    def on_message(self, client, userdata, msg):
        logging.info(f"MQTT message: {msg.topic} -> {msg.payload}")

    def start(self):
        self.client.connect(settings.mqtt_broker)
        self.client.loop_start()

    def stop(self):
        self.client.loop_stop()
        self.client.disconnect()
```

## 3. Adding to docker-compose.yml

Add a new service entry in `deploy/compose/docker-compose.yml`:

```yaml
my-new-service:
  build:
    context: ../..
    dockerfile: services/my-new-service/Dockerfile
  container_name: huayan-my-new-service
  depends_on:
    mosquitto:
      condition: service_healthy
  environment:
    MY_SERVICE_PORT: "8090"
    MY_SERVICE_LOG_LEVEL: "INFO"
    MQTT_BROKER: tcp://mosquitto:1883
  ports:
    - "8090:8090"
  healthcheck:
    test: ["CMD", "python", "-c", "import urllib.request; urllib.request.urlopen('http://localhost:8090/api/v1/health')"]
    interval: 30s
    timeout: 10s
    retries: 3
    start_period: 10s
  restart: unless-stopped
  networks:
    - huayan-net
```

## 4. MQTT Topic Subscription Patterns

Huayan microservices use standardized MQTT topic conventions:

| Topic Pattern | Purpose | Example |
|---------------|---------|---------|
| `huayan/v1/tags/{area}/{device}/{tag}` | Real-time telemetry | Subscribe for live values |
| `huayan/v1/action/{area}/{device}/{tag}` | Control commands | Publish write instructions |
| `huayan/v1/action/result/{area}/{device}/{tag}` | Execution feedback | Subscribe for results |
| `_sys/discovery/{service_name}` | Service discovery heartbeat | Publish every 30s |
| `_sys/health/{service_name}` | Health query response | Respond to health requests |

## 5. Health Check Endpoint

Every microservice must implement `GET /api/v1/health`:

```python
@router.get("/health")
async def health():
    return {
        "status": "ok",
        "service": "huayan-my-new-service",
        "version": "0.1.0",
        "uptime_seconds": int(time.time() - start_time),
        "mqtt_connected": mqtt_client.is_connected(),
    }
```

## 6. Port Registration

Update the service port table in `deploy/compose/README.md` with the new service entry.

## 7. Verification

```bash
pip install -r services/my-new-service/requirements.txt
python -m services.my-new-service.src.main
curl http://localhost:8090/api/v1/health
```
