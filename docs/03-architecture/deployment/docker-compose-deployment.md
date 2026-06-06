> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: CN
> Pair: docs/03-architecture/deployment/docker-compose-deployment_EN.md

# Docker Compose 部署指南

本文档介绍如何通过 Docker Compose 部署华颜微服务栈。该模式适用于产线级部署和集成测试环境。

## 1. 前置条件

| 依赖 | 版本 | 说明 |
|------|------|------|
| Docker Engine | 24.0+ | 容器运行时 |
| docker compose | 2.20+ | 容器编排（V2 插件） |
| Git | 2.30+ | 源码管理 |

验证安装：

```bash
docker --version
docker compose version
```

## 2. 服务拓扑

Docker Compose 栈包含以下服务：

```text
┌──────────────────────────────────────────────────────┐
│                    huayan-net                         │
│                                                      │
│  ┌──────────┐  ┌──────────────┐  ┌────────────────┐  │
│  │ mosquitto │  │ realtime     │  │ project-service│  │
│  │ :1883     │  │ (C++20)      │  │ :8081 (REST)   │  │
│  │ :9001(WS) │  │              │  │                │  │
│  └──────────┘  └──────────────┘  └────────────────┘  │
│                                                      │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────┐  │
│  │ modbus-gate  │  │ opcua-gate   │  │ history    │  │
│  │ (C)          │  │ (C)          │  │ :8086      │  │
│  └──────────────┘  └──────────────┘  └────────────┘  │
│                                                      │
│  外部依赖: PostgreSQL (huayan-pg), 协议模拟器          │
└──────────────────────────────────────────────────────┘
```

## 3. 启动所有服务

```bash
# 从仓库根目录运行
cd huayan

# 创建外部网络（如未创建）
docker network create huayan-net

# 启动 MQTT 代理和数据服务
docker compose -f deploy/compose/docker-compose.yml up -d

# 启动 PostgreSQL（项目服务需要）
docker run -d \
  --name huayan-pg \
  --network huayan-net \
  -e POSTGRES_USER=huayan \
  -e POSTGRES_PASSWORD=huayan123 \
  -e POSTGRES_DB=huayan_projects \
  -p 5432:5432 \
  postgres:16-alpine

# 启动协议模拟器（网关需要）
cd gateways && docker compose up -d modbus-simulator opcua-simulator
```

## 4. 验证服务

### 4.1 检查所有容器运行状态

```bash
docker compose -f deploy/compose/docker-compose.yml ps -a
```

### 4.2 查看服务日志

```bash
# 查看所有服务日志
docker compose -f deploy/compose/docker-compose.yml logs -f

# 查看特定服务
docker compose -f deploy/compose/docker-compose.yml logs huayan-realtime
```

### 4.3 验证 MQTT 服务发现

```bash
# 监听所有服务发现心跳
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_sub -t "_sys/discovery/#" -h mosquitto -v

# 查询特定服务健康状态
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_pub -t "_sys/health/huayan-realtime" -m "" -h mosquitto
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_sub -t "_sys/health/huayan-realtime" -C 1 -W 5 -h mosquitto
```

### 4.4 验证 REST API 健康检查

```bash
curl http://localhost:8081/health        # 项目管理服务
curl http://localhost:8086/api/v1/health  # 历史数据服务
```

## 5. 停止和清理

```bash
# 停止所有服务
docker compose -f deploy/compose/docker-compose.yml down

# 停止并清理数据卷
docker compose -f deploy/compose/docker-compose.yml down -v

# 停止外部依赖
docker stop huayan-pg && docker rm huayan-pg
docker stop huayan-modbus-simulator huayan-opcua-simulator
```

## 6. 数据持久化

| 挂载点 | 容器内路径 | 说明 |
|--------|-----------|------|
| `mosquitto_data` | `/mosquitto/data` | MQTT 持久化数据 |
| `mosquitto.conf` | `/mosquitto/config/mosquitto.conf` | MQTT 配置（只读） |
| (host 目录) | `/app/data` | 历史数据（history 服务） |

数据卷通过 `docker compose down -v` 删除。生产环境应使用命名卷或绑定挂载。

## 7. MQTT Broker 配置

默认 Mosquitto 配置位于 `deploy/compose/mosquitto.conf`：

```
listener 1883
listener 9001
protocol websockets
allow_anonymous true
```

生产环境应配置认证和 TLS（参见生产部署指南）。

## 8. 环境变量定制

| 变量 | 默认值 | 说明 |
|------|--------|------|
| `DISCOVERY_BROKER` | `tcp://mosquitto:1883` | MQTT 代理地址 |
| `DISCOVERY_INTERVAL_SEC` | `30` | 服务发现心跳间隔 |
| `PGHOST` | `host.docker.internal` | PostgreSQL 主机 |
| `PGPORT` | `5432` | PostgreSQL 端口 |
| `PGUSER` | `huayan` | 数据库用户 |
| `PGPASSWORD` | `huayan123` | 数据库密码 |
| `PGDATABASE` | `huayan_projects` | 数据库名 |
| `HTTP_PORT` | `8081` | 项目管理服务端口 |
| `HISTORY_MOCK_MODE` | `true` | 历史数据 mock 模式 |
| `HISTORY_DATA_DIR` | `/app/data` | 历史数据存储目录 |

通过 `docker-compose.yml` 的 `environment` 字段覆盖。

## 9. 连接 Runtime 到 Docker 服务

华颜 Runtime 可以连接到 Docker 中的 MQTT 代理：

```bash
# 确保 Runtime 主机可访问 Docker 网络
# 默认 Mosquitto 映射到宿主机 1883 端口
./build/bin/SCADARuntime --project my-project.hy \
  --mqtt-broker tcp://localhost:1883
```

## 10. 故障排查

| 问题 | 可能原因 | 解决方法 |
|------|----------|----------|
| 容器启动失败 | 端口冲突 | `docker compose logs <service>` 查看日志 |
| 服务依赖未就绪 | mosquitto 未启动 | 检查 `docker compose ps` 中 mosquitto 状态 |
| MQTT 连接被拒 | broker 地址错误 | 确认 `MQTT_BROKER` 环境变量正确 |
| PostgreSQL 连接失败 | 外部容器未启动 | 检查 `huayan-pg` 容器运行状态 |
| 服务发现无心跳 | 网络配置错误 | 确认所有服务在同一 `huayan-net` 网络 |
