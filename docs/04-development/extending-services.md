> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: CN
> Pair: docs/04-development/extending-services_EN.md

# 扩展华颜微服务指南

本文档介绍如何向华颜平台添加新的微服务。现有服务覆盖实时数据、项目管理、用户认证、AI 推理、模型市场、MES 集成和历史数据等场景。

## 1. 服务目录结构

新微服务统一放在 `services/` 目录下。以 AI 服务为参考模板：

```
services/my-new-service/
├── Dockerfile                    # 多阶段构建
├── pyproject.toml                # 项目元数据
├── requirements.txt              # 依赖声明
└── src/
    ├── __init__.py
    ├── main.py                   # FastAPI 入口 + 生命周期
    ├── config.py                 # 环境变量配置 (dataclass, frozen)
    └── api/
        ├── __init__.py
        └── routes.py             # REST API 路由
```

## 2. 服务模板（Python FastAPI + paho-mqtt）

### 2.1 入口文件 `src/main.py`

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

### 2.2 配置 `src/config.py`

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

### 2.3 MQTT 路由 `src/mqtt/mqtt_client.py`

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
        # 订阅主题
        client.subscribe("huayan/v1/tags/#")

    def on_message(self, client, userdata, msg):
        logging.info(f"MQTT message: {msg.topic} -> {msg.payload}")
        # 处理消息

    def start(self):
        self.client.connect(settings.mqtt_broker)
        self.client.loop_start()

    def stop(self):
        self.client.loop_stop()
        self.client.disconnect()
```

## 3. 添加到 docker-compose.yml

在 `deploy/compose/docker-compose.yml` 中添加新服务条目：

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

## 4. MQTT 主题订阅模式

华颜微服务使用标准化的 MQTT 主题约定：

| 主题模式 | 用途 | 示例 |
|----------|------|------|
| `huayan/v1/tags/{area}/{device}/{tag}` | 实时数据遥测 | 订阅获取实时值 |
| `huayan/v1/action/{area}/{device}/{tag}` | 控制指令 | 发布写入指令 |
| `huayan/v1/action/result/{area}/{device}/{tag}` | 执行结果反馈 | 订阅获取执行状态 |
| `_sys/discovery/{service_name}` | 服务发现心跳 | 每 30s 发布 |
| `_sys/health/{service_name}` | 健康查询响应 | 响应健康请求 |

## 5. 健康检查端点

每个微服务必须实现 `GET /api/v1/health` 端点：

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

## 6. 添加端口到服务发现

在 `deploy/compose/README.md` 的端口和服务表中更新新服务的端口。

## 7. 验证

```bash
pip install -r services/my-new-service/requirements.txt
python -m services.my-new-service.src.main
curl http://localhost:8090/api/v1/health
```
