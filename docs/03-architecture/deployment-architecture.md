# Huayan 部署架构

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-20

## 1. 部署模式总览

Huayan 支持三种部署模式，由部署配置文件决定：

| 模式 | 适用场景 | Frontend | Backend | 通信方式 |
|------|----------|----------|---------|----------|
| 单机 (single) | V0.1 本地验证兼容模式 | 同一进程 | 同一进程 (embedded) | 进程内调用 | Target: frontend-backend separated |
| 分离 (separated) | 产线级部署（目标架构） | PC/Tablet/Mobile | 独立服务/容器 | MQTT/WebSocket |
| 集群 (k3s) | 大型项目、高可用、多站点 | 多终端独立连接 | K3S 集群 Pod | K3S MQTT/NATS |

## 2. 单机模式 (V0.1 默认)

Designer 与 Runtime 运行在同一台机器上。

```
Designer (IDE)
  └─ 创建/编辑 .hy 工程文件
        ↓
Runtime (Frontend + Backend 同一进程)
  ├─ QML UI (Frontend)
  ├─ TagService (Backend)
  ├─ BindingEngine (Backend)
  ├─ ActionExecutor (Backend)
  └─ ProtocolAdapter (Backend)
```

- 构建产物：`HyRuntime` 可执行文件，单进程启动。
- 数据流与事件流都在进程内完成。
- 适用于本地验证、演示、小型单站项目。

## 3. 分离模式

Runtime Frontend 与 Backend 分离部署，通过 MQTT 通信。

```
Frontend (PC/Tablet/Mobile)
  ├─ QML UI + MQTT Client
  └─ 只做数据呈现与操作交互

         ↓ MQTT (topic + payload schema)

Backend Services (独立进程或 Docker 容器)
  ├─ TagService / BindingEngine
  ├─ ActionExecutor
  ├─ ProtocolAdapter
  └─ 告警引擎 / 历史记录
```

- Frontend 不执行业务逻辑。
- Backend 可作为 Docker 容器运行。
- MQTT Broker 承载 Frontend-Backend 通信。
- 支持多个 Frontend 终端同时连接。

## 4. K3S 集群模式

Runtime Backend 服务以 Pod 形式在 K3S 集群中运行，多 Frontend 通过 MQTT Broker 接入。

```
                   ┌──────────────────┐
                   │   MQTT Broker    │
                   │ (cluster service │
                   │  or external)    │
                   └────────┬─────────┘
                            │
         ┌──────────────────┼──────────────────┐
         │                  │                  │
  ┌──────────┐      ┌──────────┐      ┌──────────┐
  │ Frontend │      │ Frontend │      │ Frontend │
  │ (PC)     │      │ (Tablet) │      │ (Mobile) │
  └──────────┘      └──────────┘      └──────────┘

         K3S Cluster
  ┌───────────────────────────────────┐
  │ ┌──────────┐ ┌────────────────┐  │
  │ │TagSvc    │ │BindingEngine   │  │
  │ │ Pod      │ │ Pod            │  │
  │ └──────────┘ └────────────────┘  │
  │ ┌──────────┐ ┌────────────────┐  │
  │ │ActionExec│ │ProtocolAdapter │  │
  │ │ Pod      │ │ Pod            │  │
  │ └──────────┘ └────────────────┘  │
  │ ┌──────────┐ ┌────────────────┐  │
  │ │Alarm     │ │History         │  │
  │ │Engine Pod│ │ Pod            │  │
  │ └──────────┘ └────────────────┘  │
  └───────────────────────────────────┘
```

- 各 Backend 服务作为独立 Pod 部署。
- 服务间通信以 MQTT / NATS / gRPC 等协议连接，由部署配置决定；K3S 不提供内置 MQTT/NATS。
- MQTT Broker 作为集群内服务或外部依赖，通过 deployment config 引用。
- 适用于大型煤矿、电力、工厂等多站点监控。
## 5. 部署切换

部署模式通过配置文件切换，不通过代码修改：

```json
{
  "deployment": {
    "mode": "single | separated | k3s",
    "mqtt_broker": "tcp://192.168.1.100:1883",
    "backend_image": "huayan/backend:0.1.0",
    "data_dir": "/var/huayan/data",
    "log_dir": "/var/huayan/logs"
  }
}
```

## 6. 非目标

- V0.1 不做 K3S 集群功能实现。
- V0.1 不实现动态 Frontend-Backend 切换。
- 分离/集群模式所需的功能代码（MQTT 通信、容器化启动）在 V0.2 之后的版本实现。
- 当前 V0.1 的 Runtime 单进程架构保持不拆。
