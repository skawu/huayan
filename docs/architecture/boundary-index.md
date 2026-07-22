# Huayan architecture boundary index

Huayan is a model-driven industrial application platform. SCADA/HMI is one delivery and runtime presentation form, not the upper-level project definition.

This index records the first architecture governance boundary set landed after the technical skeleton.

## Main path

```text
schemas/*
  -> src/domain
  -> src/application
  -> src/runtime | src/gateways | src/storage
  -> services/hy-*
```

## 服务命名规范（T1 落地）

`services/` 下服务统一采用四族命名，格式 `hy-service-{bounded-context}-{capability}`：

| 族 | 前缀 | 说明 | 示例 |
|---|---|---|---|
| runtime | `hy-service-runtime-` | 运行时域能力（action / alarm / binding / engine / rule / state / trend） | `hy-service-runtime-action` |
| engineering | `hy-service-engineering-` | 工程域能力（asset / deployment / package / project / release） | `hy-service-engineering-project` |
| governance | `hy-service-governance-` | 治理域能力（version / audit） | `hy-service-governance-version` |
| adapter | `hy-service-adapter-` | 协议适配能力（mqtt-bridge 等） | `hy-service-adapter-mqtt-bridge` |

**历史扁平式真实服务**（gateway / project / storage / asset 等）保留现名，canonical 提议 `hy-service-{context}-core`，命名统一列入后续 Atomic Task（不扩大 T1 范围）。
**特殊**：`user-service` 非 `hy-` 前缀，历史保留，不纳入四族规范。

## 边界映射

| Boundary | Contract | Domain | Application | Runtime or implementation | Service |
|---|---|---|---|---|
| Tag | `schemas/tag` | `src/domain/.../tag` | `src/application/.../tag` | `src/runtime/.../tag`, `src/gateways/.../tag` | `services/hy-runtime-service` |
| Project | `schemas/project` | `src/domain/.../project` | `src/application/.../project` | `src/runtime/.../project` | `services/hy-project-service` |
| RuntimeSession | `schemas/runtime` | project/tag models | application ports | `src/runtime/.../session` | `services/hy-runtime-service` |
| Gateway | `schemas/gateway` | gateway definition model | future gateway use cases | `src/gateways` | `services/hy-gateway-service` |
| Storage | `schemas/storage` | storage item model | storage ports | `src/storage` | `services/hy-storage-service` |
| Alarm | `schemas/alarm` | `src/domain/.../alarm` | future alarm use cases | future runtime/application boundary | future service or API adapter |

## 服务清单（canonical 36）

`main` 原始 36 个 `hy-*` 服务全量登记。状态：`active`（在库真实实现）/ `placeholder`（占位骨架待实现）/ `deleted`（T1 清理的孤儿空桩，零引用、零构建注册）。

### 一、runtime 族（active）

| Canonical 名 | 能力 | 状态 | 备注 |
|---|---|---|---|
| `hy-service-runtime-action` | action | active | |
| `hy-service-runtime-alarm` | alarm | active | |
| `hy-service-runtime-binding` | binding | active | |
| `hy-service-runtime-engine` | engine | active | |
| `hy-service-runtime-rule` | rule | active | |
| `hy-service-runtime-state` | state | active | |
| `hy-service-runtime-trend` | trend | active | |
| `hy-runtime-service` | runtime 主装配 | active | 扁平式历史名；canonical 提议 `hy-service-runtime-core`，命名待后续任务 |

### 二、engineering 族（active）

| Canonical 名 | 能力 | 状态 | 备注 |
|---|---|---|---|
| `hy-service-engineering-asset` | asset | active | |
| `hy-service-engineering-deployment` | deployment | active | 取代已删 `hy-deployment-service` |
| `hy-service-engineering-package` | package | active | |
| `hy-service-engineering-project` | project | active | |
| `hy-service-engineering-release` | release | active | |

### 三、governance 族（active）

| Canonical 名 | 能力 | 状态 | 备注 |
|---|---|---|---|
| `hy-service-governance-version` | version | active | |

### 四、adapter 族

| Canonical 名 | 能力 | 状态 | 备注 |
|---|---|---|---|
| `hy-adapter-mqtt-bridge-service` | mqtt-bridge | active | 扁平式 `hy-adapter-` 前缀；canonical 提议 `hy-service-adapter-mqtt-bridge`，命名待后续任务 |
| ~~`hy-adapter-can-service`~~ | can | deleted | 孤儿空桩，无实现 |
| ~~`hy-adapter-modbus-service`~~ | modbus | deleted | 孤儿空桩 |
| ~~`hy-adapter-opcua-service`~~ | opcua | deleted | 孤儿空桩 |
| ~~`hy-adapter-rest-service`~~ | rest | deleted | 孤儿空桩 |
| ~~`hy-adapter-video-platform-service`~~ | video-platform | deleted | 孤儿空桩 |

### 五、domain / 扁平式真实服务（命名待后续任务统一）

| Canonical 名 | 能力 | 状态 | 备注 |
|---|---|---|---|
| `hy-gateway-service` | gateway | active | canonical 提议 `hy-service-gateway-core` |
| `hy-project-service` | project | active | canonical 提议 `hy-service-project-core` |
| `hy-storage-service` | storage | active | canonical 提议 `hy-service-storage-core` |
| `hy-asset-service` | asset | active | canonical 提议 `hy-service-domain-asset`；Qt 依赖已在 refactor 分支移除（标准 C++） |
| `hy-project-model-service` | project-model | placeholder | 4×`.gitkeep` 占位骨架（api / deploy / server / storage），待实现 |

### 六、已删空桩（T1 清理，孤儿无实现）

| 原目录 | 边界/能力 | 处置 |
|---|---|---|
| ~~`hy-action-service`~~ | runtime/action | deleted → `hy-service-runtime-action` |
| ~~`hy-alarm-service`~~ | runtime/alarm | deleted → `hy-service-runtime-alarm` |
| ~~`hy-binding-service`~~ | runtime/binding | deleted → `hy-service-runtime-binding` |
| ~~`hy-trend-service`~~ | runtime/trend | deleted → `hy-service-runtime-trend` |
| ~~`hy-tag-service`~~ | tag | deleted（真代码在 `src/domain/tag` + `hy-runtime-service`）|
| ~~`hy-history-service`~~ | storage/history | deleted（实现待 `hy-service-storage-history`）|
| ~~`hy-audit-service`~~ | governance/audit | deleted（孤儿空桩）|
| ~~`hy-auth-service`~~ | security/auth | deleted（孤儿空桩）|
| ~~`hy-deployment-service`~~ | engineering/deployment | deleted（已被 `hy-service-engineering-deployment` 取代）|
| ~~`hy-diagnostics-service`~~ | runtime/diagnostics | deleted（孤儿空桩）|
| ~~`hy-broker-gateway-service`~~ | gateway/broker | deleted（孤儿空桩）|

> 统计：active 19 + placeholder 1 + deleted 16 = 36。

### 后续分支注记（不在本 T1 的 36 范围内）

`feature/microservice-scaffold-batch2` 等后续分支将补充 `hy-service-governance-audit`、`hy-service-storage-history`、`hy-service-security-identity`、`hy-service-security-permission`、`hy-service-diagnostics-health`、`hy-service-adapter-mqtt` 等，落地后需回写本索引。

## 规则

- `services/hy-*` is process assembly only.
- Reusable business logic belongs in `src`.
- Cross-service contracts belong in `schemas`.
- UI or Qt types must not leak into `src/domain` or `src/application`.
- External protocol or storage implementations must stay behind gateway, protocol, storage, or infrastructure boundaries.
- New vertical slices must start from a contract and then move inward through the appropriate layers.
- 服务命名遵循四族规范（runtime / engineering / governance / adapter）；历史扁平式真实服务的 canonical 名已在「服务清单」登记，统一改名列入后续 Atomic Task。
- 孤儿空桩（仅 `.gitkeep`、零引用、零构建注册）已在 T1 清理，后续不得新增。
