# 微服务架构关键决策提取

> 源文档: `.omo/plans/microservice-architecture.md`
> 提取时间: 2026-06-06
> 提取目的: 从架构计划中提取关键设计决策，标注版本映射，支撑路线图规划
> 状态: 草稿

---

## 域 1: 微服务域划分与职责边界

### 决策 1.1: 5 大微服务域 + 2 协议网关架构

**决定**: Huayan 后台按职责划分为 5 个独立微服务域和 2 个协议网关，各语言选型如下：

| 服务 | 语言 | 职责边界 |
|---|---|---|
| `rt-data` 实时数据服务 | C++20 | 实时 Tag 数据采集、缓存、分发 |
| `history` 历史数据服务 | Python | 时序历史数据存储、趋势查询、告警记录 |
| `engineering` 工程管理服务 | C++20 | 工程模型管理、Tag 配置、Project 部署 |
| `user` 用户服务 | Go | 用户认证、授权、权限管理 |
| `ai` AI 服务 | Python | AI 推理、异常检测、模型市场 |
| `gateways/modbus` | 协议网关 | Modbus 协议适配 |
| `gateways/opcua` | 协议网关 | OPC UA 协议适配 |

**适用范围**: V0.4.0.0 → V0.8.x
- V0.2.3.0: 架构定义与目录骨架（本计划产出）
- V0.4.0.0: 实时数据服务首次实现
- V0.4.1.0: MQTT 总线与协议网关（Modbus/OPC UA）
- V0.4.2.0: 工程管理服务
- V0.5.3.0: 历史数据与诊断（history 服务完整实现）
- V0.6.0.0: 用户与 RBAC
- V0.7.0.0: AI 服务

**前置依赖**: V0.2.x 工程核心（IEC 61499 框架 + 模型验证器）完成
**协议网关特殊性**: 仅创建 README.md 骨架，实现推迟到 V0.4.1.0

---

### 决策 1.2: 服务内部目录结构契约

**决定**: 每个微服务必须遵循统一目录结构：
- C++ 服务: `src/` + `CMakeLists.txt`（含 project()/add_executable()）
- Python 服务: `src/<service>/` + `tests/` + `pyproject.toml`
- Go 服务: `cmd/` + `internal/` + `go.mod`
- 协议网关: 仅 `README.md`（骨架期）

**适用范围**: V0.2.3.0 → V0.8.x（全生命周期）
**前置依赖**: Task 1（services/ 目录骨架）

---

### 决策 1.3: 数据存储隔离策略

**决定**: 
- **PostgreSQL**: 业务数据存储（各服务可访问）
- **TDengine**: 时序数据库，**仅 history 服务可访问**，通过服务边界隔离 AGPL-3.0 许可证影响
- **RustFS**: S3 兼容对象存储

存储之间不跨区直接访问，所有跨存储访问必须通过对应服务 API。

**适用范围**: V0.4.0.0 → V0.8.x
- V0.4.0.0: PG 基础（实时数据服务接入）
- V0.5.3.0: TDengine 接入（历史数据服务）
- V0.6.0.0: PG 用于用户/RBAC 数据

**前置依赖**: Docker Compose 基础设施就绪
**风险注意**: TDengine AGPL-3.0 必须始终通过服务边界隔离，V0.2.3.0 在 DEPENDENCY_REVIEW.md 中记录约束

---

### 决策 1.4: 单仓库策略（先单后分）

**决定**: 所有微服务在 Huayan 主仓库内统一管理，后续按需拆分。不引入独立仓库或 Submodule 管理微服务。

**适用范围**: V0.2.3.0 → V0.8.x（整个微服务阶段）
**变更点**: V1.0+ 可能按成熟度拆分独立仓库

---

## 域 2: MQTT Topic 命名规范与 `_sys/` 服务间 RPC 协议

### 决策 2.1: Topic 命名空间分区

**决定**: MQTT Topic 分两层：

**设备数据层** — Sparkplug B 标准格式:
```
spBv1.0/<group_id>/<message_type>/<edge_node_id>/<device_id>
```
- `group_id` ↔ Huayan `projectId` 映射
- `edge_node_id` ↔ Huayan `runtimeId` 映射
- 消息类型: NBIRTH, DBIRTH, NDATA, DDATA, NCMD, DCMD, NDEATH, DDEATH

**服务间通信层** — `_sys/` 前缀:
```
_sys/huayan/<service>/<resource>/<id>
```
具体主题:
- `_sys/huayan/rt/tag/<tag_id>` — 实时 Tag 数据
- `_sys/huayan/history/alarm/<alarm_id>` — 历史告警
- `_sys/huayan/history/trend/<tag_id>` — 趋势数据查询
- `_sys/huayan/service/rpc/<service_name>` — 服务间 RPC
- `_sys/huayan/project/deploy/<proj_id>` — 工程部署
- `_sys/huayan/user/auth` — 用户认证

**适用范围**: V0.4.0.0 → V0.8.x
- V0.2.3.0: 规范定义（本计划 Task 4/5）
- V0.4.0.0: 实时数据 Topic 首次使用
- V0.4.1.0: Sparkplug Topic 设备数据接入
- V0.5.3.0: 历史数据 Topic 启用
- V0.6.0.0: 用户认证 Topic 启用

**前置依赖**: 
- canonical Sparkplug `sparkplug_b.proto` 导入（Task 3）
- `_sys/` JSON Schema 定义（Task 4）
- 旧 Topic 方案 `huayan/{projectId}/{runtimeId}/tags/{tagName}/value` 废弃

---

### 决策 2.2: 统一 MQTT Broker 策略

**决定**: 设备和服务的所有 MQTT 通信走**同一个 Broker**，不引入独立 API 网关或服务发现。Broker 可按场景切换：
- 开发环境 → Mosquitto (eclipse-mosquitto:2-opensuse)
- 边缘环境 → NanoMQ
- 服务器环境 → EMQX

MQTT 被确认为**主要通信机制**，替代原文档中的"候选"定位。

**适用范围**: V0.4.0.0 → V0.8.x
- V0.2.3.0: 决策正式写入架构文档（Task 5）
- V0.4.0.0: 实时数据服务首次连接 MQTT
- V0.4.1.0: MQTT 总线全面启用

**前置依赖**: Mosquitto 在 Docker Compose 中可用

---

### 决策 2.3: `_sys/` RPC 协议设计契约

**决定**: 服务间 RPC 通过 `_sys/huayan/service/rpc/<service_name>` 主题实现：
- **QoS**: 默认 1，RPC 消息使用 2
- **超时**: 默认 5 秒
- **版本控制**: 所有 RPC 消息必须包含 `version` 字段
- **错误处理**: 响应 payload 必须包含 `error` 字段
- **请求格式**: `{method, params, requestId}`
- **响应格式**: `{result, error, requestId}`

**适用范围**: V0.4.0.0 → V0.8.x
- V0.2.3.0: 契约定义（Task 12 `service-rpc-contracts.md`）
- V0.4.0.0: 服务间首次 RPC 调用

**前置依赖**: Task 4（`_sys/` JSON Schema）+ Task 5（架构文档更新）

---

### 决策 2.4: V0.2.x 安全策略 — Topic 命名隔离

**决定**: V0.2.x 不引入 TLS/安全认证，仅通过 Topic 命名作服务间隔离。MTLS、JWT 等安全机制推迟到 V0.6.x。

**适用范围**: V0.2.3.0 → V0.5.x（所有 V0.4.x~V0.5.x 微服务阶段）
**变更点**: V0.6.0.0 引入 RBAC 与安全认证

---

## 域 3: Sparkplug B 集成策略

### 决策 3.1: 使用 Eclipse 标准版 proto，不做定制

**决定**: 直接导入 Eclipse Sparkplug v3.0 官方 `sparkplug_b.proto`，不创建任何自定义 wrapper 或修改版 proto。所有设备数据通过标准 Sparkplug Topic 与 Payload 传输。

**适用范围**: V0.2.3.0 → V0.8.x（全生命周期）
- V0.2.3.0: proto 文件导入与编译验证（Task 3）
- V0.4.1.0: 首次设备通过 Sparkplug 接入

**前置依赖**: 
- `protoc` 可编译通过
- README.md 记录来源 URL、版本、许可证（EPL-2.0）

---

### 决策 3.2: Huayan ↔ Sparkplug 概念映射

**决定**: Huayan 业务概念映射到 Sparkplug 标准概念：
| Huayan | Sparkplug |
|---|---|
| projectId | group_id |
| runtimeId | edge_node_id |
| tag → 设备数据点 | device_id + metric |

此映射应在架构文档中明确定义（Task 5）。

**适用范围**: V0.4.0.0 → V0.8.x
**前置依赖**: Task 5 架构文档更新完成

---

### 决策 3.3: 多语言 Protobuf 运行时策略

**决定**: 各服务按自身语言引入 Protobuf 运行时：
- C++ (rt-data, engineering): `protobuf` (Google-Protobuf)
- Python (history, ai): `protobuf` (pip package)
- Go (user): `google.golang.org/protobuf`

**适用范围**: V0.4.0.0 → V0.8.x
- V0.2.3.0: DEPENDENCY_REVIEW.md 记录依赖信息

---

## 域 4: Docker Compose 部署骨架设计

### 决策 4.1: 双模式部署策略

**决定**: 
- **单进程模式**: 保留现有 V0.1 单进程 Runtime 模式，用于开发/演示
- **Docker Compose 模式**: 新增微服务化部署，用于生产/多服务场景
- **K8S 模式**: V1.0.0.0 引入

两种模式在 V0.2~V0.8 期间共存。

**适用范围**: V0.2.3.0 → V0.8.x
- V0.2.3.0: Docker Compose 模板（Task 10）
- V1.0.0.0: K8S Helm Chart 迁移

---

### 决策 4.2: Docker Compose 基础设施服务组成

**决定**: Docker Compose 模板仅包含基础设施服务（不包含微服务容器）：

| 服务 | 镜像 | 端口 | 用途 |
|---|---|---|---|
| mosquitto | `eclipse-mosquitto:2-opensuse` | 1883, 9001 | MQTT Broker (TCP + WebSocket) |
| postgres | `postgres:16-alpine` | 5432 | 业务数据库 |
| rustfs | `rustfs/rustfs:latest` | 9000 | S3 兼容对象存储 |
| tdengine | `tdengine/tdengine:3.0` | 6030 | 时序数据库 |

**网络**: 所有服务在 `huayan-net` (bridge) 上
**配置**: `.env.example` 提供默认环境变量

**适用范围**: V0.2.3.0 → V0.4.x（基础设施就绪阶段）
- V0.2.3.0: 模板创建（Task 10）
- V0.4.x: 微服务容器加入 Compose

**前置依赖**: Task 1 + Task 5

---

### 决策 4.3: 基础镜像统一为 Alpine

**决定**: 所有服务 Dockerfile 必须使用 Alpine 作为基础镜像（例外: Python 服务使用 `python:*-alpine`）。不使用 Ubuntu/Debian 基础镜像。

**适用范围**: V0.2.3.0 → V0.8.x
- V0.4.0.0: 各服务 Dockerfile 首次用于部署

**具体约定**:
- C++ 服务: 多阶段构建，`alpine:3.20` build → `alpine:3.20` runtime
- Python 服务: `python:3.11-alpine3.20`
- Go 服务: `golang:1.22-alpine3.20` build → `alpine:3.20` runtime

---

### 决策 4.4: Mosquitto 配置策略

**决定**: Mosquitto 开发环境默认配置为:
- 允许匿名访问（开发便利性）
- listener 1883（MQTT TCP）
- listener 9001（WebSocket 协议）
- 配置文件通过 Volume 挂载: `deploy/compose/mosquitto/config/mosquitto.conf`

**适用范围**: V0.2.3.0 → V0.5.x（开发阶段）
**变更点**: V0.6.0.0 引入认证后需更新 Mosquitto 配置
**注意**: 匿名访问仅限开发环境，生产部署需启用认证

---

## 域 5: 多语言构建流水线设计

### 决策 5.1: 每种语言独立构建系统

**决定**: 每种后端语言使用其原生构建系统，不引入统一构建层：

| 语言/服务 | 构建系统 | 入口文件 |
|---|---|---|
| C++20 (rt-data, engineering) | CMake + Ninja | `CMakeLists.txt` (root + 各服务) |
| Python (history, ai) | setuptools + pyproject.toml | `pyproject.toml` |
| Go (user) | Go modules | `go.mod` |

**适用范围**: V0.2.3.0 → V0.8.x
- V0.2.3.0: 构建骨架初始化（Task 1/6/7/8）
- V0.4.0.0: C++ 服务首次正式构建
- V0.5.3.0: Python 服务首次正式构建
- V0.6.0.0: Go 服务首次正式构建

**前置依赖**: 
- C++ CMake 约定: `project()`, `set(CMAKE_CXX_STANDARD 20)`, `add_executable()`
- Go 约定: `module github.com/huayan/<service>` 格式
- Python 约定: `requires-python = ">=3.11"`

---

### 决策 5.2: CI 多语言矩阵策略

**决定**: 单个 CI workflow (`microservice-arch.yml`) 包含所有语言的构建验证，而非每种语言独立 workflow：

- **cpp-services** job: CMake build（仅构建 rt-data + engineering target）
- **go-service** job: `go build ./...`
- **python-services** job: `pip install -e . && pytest`（`continue-on-error: true` V0.2.x 因依赖包可能未安装）
- **proto-validation** job: `protoc` 编译验证
- **encoding-check** job: 文档编码检查

**适用范围**: V0.2.3.0 → V0.8.x
- V0.2.3.0: CI workflow 创建（Task 9）
- V0.4.0.0+: 各 job 随服务实现逐步收紧（移除 `continue-on-error`）

**前置依赖**: Task 1（services/ 目录存在）

---

### 决策 5.3: V0.2.x 依赖策略 — find_package 但不安装

**决定**: C++ 服务 CMakeLists.txt 中使用 `find_package()` 声明依赖（paho-mqtt3c, protobuf 等），但不在此阶段安装这些依赖。仅作接口声明，注释标注为 "V0.2.x target"。

**适用范围**: V0.2.3.0 → V0.3.x
**变更点**: V0.4.0.0 开始实际安装依赖并编译完整服务

---

## 域 6: 各服务 API 接口契约

### 决策 6.1: 服务间交互矩阵

**决定**: 定义 4 组服务间 RPC 契约：

**实时数据服务 ↔ 历史数据服务**:
- 趋势数据请求: `_sys/huayan/service/rpc/history`
- 告警事件推送: `_sys/huayan/history/alarm/<alarm_id>` (publish)

**实时数据服务 ↔ 工程管理服务**:
- Tag 配置更新: `_sys/huayan/project/deploy/<proj_id>` (publish)
- 设备模型查询: `_sys/huayan/service/rpc/engineering`

**用户服务 ↔ 所有服务**:
- Token 验证: `_sys/huayan/user/auth` (request/response)

**AI 服务 ↔ 历史数据服务**:
- 历史数据查询: `_sys/huayan/service/rpc/history`

**适用范围**: V0.4.0.0 → V0.8.x
- V0.2.3.0: `service-rpc-contracts.md` 契约文档（Task 12）
- V0.4.0.0: rt-history 基础契约首次生效
- V0.4.2.0: rt-engineering 契约生效
- V0.6.0.0: user-all 契约生效
- V0.7.0.0: ai-history 契约生效

**前置依赖**: Task 4（JSON Schema）+ Task 5（架构文档更新）

---

### 决策 6.2: 契约文档结构标准

**决定**: 每个 RPC 契约必须在 `service-rpc-contracts.md` 中定义以下 6 个要素：
1. **Topic pattern**: 完整的 MQTT 主题模式
2. **QoS level**: 默认 1，RPC 消息 2
3. **Message payload**: 引用 `schemas/sys-message/` 中的 JSON Schema
4. **Response timeout**: 默认 5 秒
5. **Error handling**: response 中 `error` 字段约定
6. **Versioning**: 所有 RPC 消息包含 `version` 字段

**适用范围**: V0.2.3.0 → V0.8.x

---

### 决策 6.3: 跨版本契约稳定策略

**决定**: 服务间 RPC 契约通过以下机制保持稳定：
- 所有消息 payload 使用 JSON Schema 2020-12 格式（正式 schema 验证）
- `version` 字段向前兼容（新版本可解析旧版本消息）
- Topic 命名不可随意变更（通过架构文档 canonical 地位锁定）

**适用范围**: V0.4.0.0 → V0.8.x
**风险**: 契约变更需同步更新 JSON Schema + 架构文档 + RPC 文档三个位置

---

## 版本映射总览

```
V0.2.3.0 (本计划 — 架构定义阶段)
  ├── 5 大域分区与目录骨架
  ├── MQTT Topic 命名规范 (_sys/ + Sparkplug)
  ├── Sparkplug proto 导入
  ├── Docker Compose 基础设施模板
  ├── 多语言 CI 构建矩阵
  └── 服务 RPC 契约文档
       │
       ▼ (后续版本按路线图逐步实现)
V0.4.0.0 ── 实时数据服务 (rt-data C++) 首次实现
V0.4.1.0 ── MQTT 总线 + 协议网关 (Modbus/OPC UA) 首次实现
V0.4.2.0 ── 工程管理服务 (engineering C++) 首次实现
V0.4.3.0 ── Designer 在线模式
V0.5.3.0 ── 历史数据服务 (history Python, TDengine) 首次实现
V0.6.0.0 ── 用户服务 (user Go, RBAC, 安全认证) 首次实现
V0.7.0.0 ── AI 服务 (ai Python) 首次实现
V0.8.0.0 ── 可观测性（监控、日志、trace）
V1.0.0.0 ── K8S 部署迁移
```

---

## 关键约束与同步点

| 约束 | 描述 |
|---|---|
| TDengine AGPL 隔离 | 仅 history 服务可访问 TDengine，其他服务通过 history RPC 获取时序数据 |
| RustFS S3 API | 通过 S3 兼容 API 访问，不引入 RustFS 特有 SDK |
| 无 API 网关 | V0.2~V0.8 不引入独立 API 网关/服务发现，统一通过 MQTT Topic 路由 |
| 无 Redis | V0.2~V0.8 不引入 Redis |
| 无 K8S | V0.2~V0.8 不引入 K8S 清单，V1.0.0.0 首次引入 |
| 单进程保留 | V0.1 单进程模式在 V0.2~V0.8 全阶段保留，作为开发/演示模式 |
| V0.2.x 无认证 | V0.2~V0.5 仅靠 Topic 命名隔离，V0.6.0.0 首次引入认证 |
