# Huayan 技术架构

## 项目定位

Huayan 是模型驱动工业应用平台。SCADA/HMI 是运行展示、监控交互和工程交付形态之一，不是项目的上位定义。

本文定义架构骨架的代码落位与依赖方向，不表示所有现有代码已经进入最终分层。

## 顶层目录职责

```text
apps/       Qt 应用入口和 UI adapter
services/   进程入口、配置、API 暴露和生命周期装配
src/        可复用领域、应用、运行时、协议、网关和基础设施代码
schemas/    跨模块、跨服务的版本化契约
deploy/     打包、编排、Charts、镜像和环境交付
```

依赖方向：

```text
apps / services
        |
        v
application / runtime / gateways / storage
        |
        v
domain / protocols
        |
        v
foundation

infrastructure 实现内层需要的端口。
schemas 定义进程和模块边界，不承载业务行为。
```

## src 分层

| 目录 | Target | 职责 |
|---|---|---|
| `src/foundation` | `hy_foundation` | 错误/结果类型、ID、时间、日志和配置接口。 |
| `src/domain` | `hy_domain` | 工程、设备、变量、告警、历史和权限等纯业务模型与规则。 |
| `src/application` | `hy_application` | 用例、命令、查询和业务流程协调。 |
| `src/infrastructure` | `hy_infrastructure` | 文件、网络、持久化、操作系统适配和受控第三方 wrapper。 |
| `src/protocols` | `hy_protocols` | 工业协议契约和协议无关抽象。 |
| `src/runtime` | `hy_runtime_core` | 运行时生命周期、调度、执行上下文、任务协调和状态。 |
| `src/gateways` | `hy_gateway_core` | 网关编排、协议接入、数据映射和消息桥接边界。 |
| `src/storage` | `hy_storage_core` | 存储、对象持久化、历史、保留策略和查询边界。 |
| `src/qt-shared` | 现有兼容 target | 等待专项任务拆入明确分层的临时公共实现。 |

`foundation`、`domain`、`application` 不得依赖 Qt。Qt 只能位于 `apps/*`，或位于实现非 Qt 接口且名称明确的 Qt adapter。

## 服务入口

标准服务入口使用 `services/hy-*`：

| 服务 | Core 依赖 | 职责 |
|---|---|---|
| `hy-runtime-service` | `hy_runtime_core` | 加载工程并管理运行时进程生命周期。 |
| `hy-project-service` | `hy_application`、`hy_domain` | 暴露工程模型与工程管理 API。 |
| `hy-gateway-service` | `hy_gateway_core` | 注册适配器并暴露网关进程 API。 |
| `hy-storage-service` | `hy_storage_core` | 选择存储后端并暴露存储 API。 |

服务目录可以包含 `main.cpp`、配置、API adapter 和进程装配。可复用业务逻辑必须放入 `src/*`，禁止复制领域行为到服务入口。

## 契约边界

`schemas/project`、`runtime`、`gateway`、`tag`、`alarm` 和 `storage` 定义版本化契约。Schema 描述交换数据和兼容策略；C++ 领域类型除非明确发布，否则保持内部类型。

## Qt 边界

- QML、Qt Quick、Designer 和 Runtime UI 入口位于 `apps/*`。
- `foundation`、`domain`、`application` 保持标准 C++20。
- Qt adapter 可以在应用边界转换信号、模型和值。
- Qt 类型不得进入领域契约或服务中立的 schema。

## 第三方依赖边界

- 第三方库只能通过 `src/infrastructure`、`src/protocols` 或已复核的 CMake wrapper 进入。
- 依赖必须使用受控 submodule、vendored source 或显式离线 archive。
- 系统包只能作为显式 fallback，不能成为隐式项目基线。
- 禁止默认联网下载。
- 许可证、SBOM、Notice 和发布义务继续适用。

## 现有模块

以下模块在本骨架任务中保持原位：

- `src/domain/project-model`、`src/messaging`、`src/adapters`、`src/domain/tags`、`src/domain/binding`。（`src/tags`/`src/binding`/`src/model` 已在迭代重构中迁入 `src/domain`，保留 `hy_tags`/`hy_binding`/`hy_project_model` 目标名，同名 `hy-*` 服务为空骨架、未删真代码）
- `src/qt-shared` 及其 Qt 公共实现。
- 注：`src/platform` 已在骨架迁移中并入 `src/foundation/include/huayan/core`（`HyValue` 头文件迁移、`hy_common` INTERFACE 目标迁至 `src/foundation/CMakeLists.txt`），原 `src/platform` 目录已删除。
- `src/runtime/iec61499` 和 `src/storage/rustfs`。
- `services/realtime`、`services/project-mgmt`、`services/hy-adapter-mqtt-bridge-service`。
- `services/` 下现有 Python、Go、适配器专用和实验性服务。

这些模块属于兼容或实验资产。后续 Atomic Task 必须逐个确定目标层，保持行为，并同步更新构建依赖。

## 后续路线

1. 在新分层中定义稳定端口和契约。
2. 将纯模型迁入 `src/domain`，移除 Qt 依赖。
3. 将用例协调迁入 `src/application`。
4. 将协议与存储实现放到受控基础设施 adapter 后。
5. 将标准 `hy-*` 服务接入真实应用用例。
6. 通过明确 Qt adapter 接入 Designer 与 Runtime UI。
7. 只有在构建、行为和契约验证完成后，才移除兼容路径。
