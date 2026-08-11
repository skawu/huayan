---
doc_id: TD02-WBS01-MODULE-COMPILATION-UNITS
title: TD-02 WBS-01 模块与编译单元划分
locale: zh-CN
document_type: design-deliverable
source_role: canonical
normative_level: informational
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: version-bound
document_revision: "0.1"
product_baseline: V0.0.0.0
product_stage: V0.0
owner: architecture-owner
author: 架构负责人
reviewers:
  - project-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-08-11
review_due: 2027-02-11
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#1313", "#1336", "TD01-WBS01", "TD01-WBS02", "TD01-WBS03", "TD01-WBS04"]
generated_from: null
---

# TD-02 WBS-01 模块与编译单元划分

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD02-WBS01-MODULE-COMPILATION-UNITS | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 待项目负责人验收 | 2026-08-11 |
<!-- DOC-CONTROL:END -->

## 目的

把已冻结的产品级 Designer、Runtime、平台能力和扩展能力，落到**代码层软件模块结构**与**编译单元（CMake target）边界**，作为 TD-02 后续 WBS 的模块与编译单元基线；不重新设计 Huayan 产品架构。

## 适用范围

本 WBS 仅冻结：

- 逻辑模块（Architecture Logical Module）目录；
- 编译单元（CMake target）结构；
- namespace / directory ownership 基线；
- 粗粒度无循环依赖的模块图。

## 目标读者

TD-02 后续 WBS 负责人、模块/CMake 重排负责人（TD-19）、Cpp 开发者、组装与构建负责人、架构与项目负责人。

## 约束与限制

- Architecture Logical Module **≠** Compilation Unit / CMake Target **≠** Process **≠** Deployment Unit **≠** Microservice；本 WBS 禁止默认 1:1。
- 四类架构内核不是四个进程；六类能力引擎不是六个微服务。
- Model Engine 不是因为名字叫 Engine 就必须单独 target / process。
- Manager/Service/Repository 类型职责属于 TD-02 WBS-03；Qt 与纯 C++ 技术边界属于 TD-02 WBS-04；进程/线程/IPC 属于 TD-09；实际仓库重排属于 TD-19。
- 本 WBS **不实际移动文件**、**不修改 CMake**、**不修改源码**、**不修改 HY-OD-002 / ADR**。

---

## 一、Authority / Input

### 1.1 Authority（强制读取）

| 编号 | 名称 | 与本 WBS 关系 |
|---|---|---|
| HY-OD-002 V2.1 | 上位架构与产品定义 | 产品级 Designer/Runtime、能力、模块语义 |
| ADR-HY-013 | 四类架构内核定义与边界 | 统一模型与语义 / 工程与发布 / 运行执行 / 资产与元数据 |
| ADR-HY-014 | 六类能力引擎体系与准入标准 | 模型 / 界面组态 / 数据与绑定 / 业务逻辑 / 监测诊断 / 智能辅助 |
| ADR-HY-007 | 服务能力、部署单元与成熟度目录 | 13 个目标部署单元（Deployment Unit，非编译单元） |
| ADR-HY-006 | 源码目录与进程边界 | src 分层与目标目录基线、过渡目录 |

### 1.2 正式 Input（完整消费 TD-01 effective 输出）

- WBS-01（#1332）：98 个 Functional Revision 能力—架构映射；
- WBS-02（#1333）：架构一致性审查；
- WBS-03（#1334）：总体设计缺口与下游详细设计分类（canonical gap A/B/C/D=0/12/6/6）；
- WBS-04（#1335）：9 个架构变更候选评估结论（CHANGE_REQUIRED=0，无 ADR Todo；CG-02~08/15/16 皆非编译单元边界变更）。

### 1.3 Historical Evidence

- #1282 W2/W3/W4；
- 既有 Designer / Runtime 架构。

### 1.4 Existing Implementation（机械盘点，非 Authority）

见第二章。不得因为目录已经存在就默认合理。

---

## 二、Existing Inventory（机械盘点）

范围：`src/`、`apps/`、`services/`、`sdk/`。排除 `tests/`、`build/`、`dependence/`、`cmake/`。
类型推断：`HUAYAN_LIB_TYPE` 由 `BUILD_SHARED_LIBS` 决定，默认 SHARED；INTERFACE 固定；EXECUTABLE 固定。

| Existing Target/Directory | Type | Current Parent | Sources | Current Dependency Evidence | Classification |
|---|---|---|---|---|---|
| `HuayanShared` | Shared | `src/common` | `apps/common`?（实际在 `src/common`） | `HuayanI18n`；Qt | ADAPT |
| `HuayanI18n` | Shared | `apps/common/i18n` | i18n 资源 | Qt | KEEP |
| `hy_foundation` | INTERFACE | `src/foundation` | 基础类型 | 无 | KEEP |
| `hy_common` | INTERFACE | `src/platform/common` | 平台公共 | 无 | KEEP（过渡→`foundation`/`domain`） |
| `hy_domain` | INTERFACE | `src/domain` | 领域契约 | `hy_foundation` | KEEP |
| `hy_application` | INTERFACE | `src/application` | 应用层契约 | `hy_domain` | KEEP |
| `hy_infrastructure` | INTERFACE | `src/infrastructure` | 基础设施契约 | `hy_foundation` | KEEP |
| `hy_protocols` | INTERFACE | `src/protocols` | 协议契约 | `hy_domain`、`hy_foundation` | KEEP |
| `hy_runtime_core` | INTERFACE | `src/runtime` | Runtime 核心契约 | `hy_application`、`hy_infrastructure`、`hy_protocols` | KEEP |
| `hy_storage_core` | INTERFACE | `src/storage` | 存储契约 | `hy_domain`、`hy_foundation`、`hy_infrastructure` | KEEP |
| `hy_gateway_core` | INTERFACE | `src/gateways` | 网关契约 | `hy_application`、`hy_protocols` | KEEP |
| `hy_messaging` | Shared | `src/messaging` | 消息 | `hy_common` | KEEP |
| `hy_adapters` | Shared | `src/adapters` | 适配器抽象 | `hy_messaging` | KEEP |
| `hy_tags` | Shared | `src/tags` | 标签 | `hy_common`、`hy_messaging` | KEEP |
| `hy_binding` | Shared | `src/binding` | 绑定 | `hy_common`、`hy_project_model`、`hy_tags` | KEEP |
| `hy_project_model` | Shared | `src/model/project-model` | 工程模型 | `hy_common` | ADAPT（过渡→`domain`/`application`） |
| `huayan_iec61499_model` | Shared | `src/iec61499` | IEC61499 模型 | `HuayanShared` | KEEP |
| `huayan_model_validator` | EXECUTABLE | `src/iec61499` | 模型校验工具 | `huayan_iec61499_model` | KEEP |
| `huayan_rustfs_interface` | Shared | `src/storage/rustfs` | RustFS 接口 | Qt | KEEP |
| `HuayanUiBridge` | Shared | `src/uibridge` | UI 桥接 | `HuayanShared`、`HuayanI18n` | KEEP |
| `hy_gateway` | Shared | `src/gateways` | 网关实现 | `hy_common`、`hy_messaging` | KEEP |
| `modbus` | Shared | `src/gateways/modbus` | Modbus 库（bundled libmodbus） | 无 first-party | KEEP |
| `huayan_modbus_gateway` | EXECUTABLE | `src/gateways/modbus` | Modbus 网关 | 无 first-party | OUT_OF_SCOPE（网关二进制，Runtime 边界外） |
| `huayan_opcua_gateway` | EXECUTABLE | `src/gateways/opcua` | OPC UA 网关 | 无 first-party | OUT_OF_SCOPE |
| `HuayanDesigner` | EXECUTABLE | `apps/designer` | Designer shell | `HuayanShared`、`huayan_iec61499_model` | KEEP |
| `HuayanPrototypeReview` | EXECUTABLE | `apps/designer` | 原型评审工具 | Qt | KEEP |
| `HuayanRuntime` | EXECUTABLE | `apps/runtime` | Runtime shell | `HuayanShared`、`huayan_iec61499_model`、`hy_common`、`hy_project_model`、`hy_messaging`、`hy_adapters`、`hy_tags`、`hy_binding` | KEEP |
| `huayan-sdk` | INTERFACE | `sdk/cpp` | 扩展 SDK | 仅第三方 | KEEP |
| `hy-service-engineering-project` | EXECUTABLE | `services/...engineering-project` | 工程模型服务 | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` | KEEP（部署单元） |
| `hy-service-engineering-asset` | EXECUTABLE | `services/...engineering-asset` | 资产服务 | 同上 | KEEP |
| `hy-service-engineering-package` | EXECUTABLE | `services/...engineering-package` | 发布包服务 | 同上 | KEEP |
| `hy-service-engineering-deployment` | EXECUTABLE | `services/...engineering-deployment` | 部署编排服务 | 同上 | KEEP |
| `hy-service-engineering-release` | EXECUTABLE | `services/...engineering-release` | 发布服务 | `hy_application`、`hy_domain`、`hy_infrastructure` | KEEP |
| `hy-service-governance-version` | EXECUTABLE | `services/...governance-version` | 版本治理服务 | 同上 | KEEP |
| `hy-service-runtime-engine` | EXECUTABLE | `services/...runtime-engine` | 运行引擎服务 | `hy_foundation` | KEEP（部署单元） |
| `hy-service-runtime-binding` | EXECUTABLE | `services/...runtime-binding` | 运行绑定服务 | `hy_foundation` | KEEP |
| `hy-service-runtime-monitor` | EXECUTABLE | `services/...runtime-monitor` | 运行监测服务 | `hy_foundation` | KEEP |
| `hy-service-adapter-modbus` | EXECUTABLE | `services/...adapter-modbus` | Modbus 适配服务 | `hy_foundation` | KEEP |
| `hy-service-adapter-mqtt` | EXECUTABLE | `services/...adapter-mqtt` | MQTT 适配服务 | `hy_foundation` | KEEP |
| `hy-service-adapter-opcua` | EXECUTABLE | `services/...adapter-opcua` | OPC UA 适配服务 | `hy_foundation` | KEEP |
| `hy-service-storage-history` | EXECUTABLE | `services/...storage-history` | 历史存储服务 | `hy_foundation` | KEEP |

**基数统计**：现有 first-party 生产 target 数 = 45（其中 EXECUTABLE=19，INTERFACE=14，Shared=12）。
分类：KEEP=39，ADAPT=2（`HuayanShared`、`hy_project_model`），OUT_OF_SCOPE=2（网关二进制），LEGACY=0，SPLIT_CANDIDATE=0，MERGE_CANDIDATE=0。
未分类 = 0。

> 注：`services/realtime`、`services/project-mgmt` 在根 CMakeLists 中被引用但磁盘不存在，无 target，不计入。

---

## 三、Target Module Catalog（目标逻辑模块目录）

自顶向下由 Authority 推导。每个模块仅一个 Primary Architecture Domain。

| Module ID | Canonical Name | Architecture Domain | Product Form | Boundary Summary | Source Authority |
|---|---|---|---|---|---|
| M-CORE-FOUND | 基础公共核心 | Shared Core | SDK/Core | 基础类型、错误、时钟、容器、契约原语；不依赖任何领域/UI | ADR-HY-006 |
| M-CORE-DOMAIN | 领域契约核心 | Shared Core | Core | 模型/工程/运行领域接口与值类型；依赖 FOUND | ADR-HY-013 |
| M-MODEL | 统一模型与语义内核 | Kernel: 统一模型与语义 | Core | IEC61499 模型、工程文档语义、校验；单一工程事实源 | ADR-HY-013, ADR-HY-014(模型引擎) |
| M-ENG-RELEASE | 工程与发布内核 | Kernel: 工程与发布 | Core | ProjectDocument、资产、包、部署、发布、版本治理协调 | ADR-HY-013 |
| M-RUNTIME-EXEC | 运行执行内核 | Kernel: 运行执行 | Core | 运行实例、规则、动作、绑定求值、监测闭环 | ADR-HY-013, ADR-HY-014(数据与绑定/业务逻辑/监测诊断) |
| M-ASSET-META | 资产与元数据内核 | Kernel: 资产与元数据 | Core | 资产目录、版本引用、元数据事实 | ADR-HY-013 |
| M-PLATFORM-COMMON | 平台公共能力 | Platform | Core | 平台无关公共工具（消息、标签、存储接口、协议契约） | ADR-HY-006, ADR-HY-014(数据与绑定) |
| M-PLATFORM-INFRA | 基础设施边界 | Platform | Core | IO、调度、时间、日志、持久化抽象 | ADR-HY-006 |
| M-ADAPTER | 适配器抽象 | Adapter | Adapter | 协议/设备适配端口与映射抽象 | ADR-HY-014(数据与绑定) |
| M-UI-DESIGNER | Designer 应用外壳与编辑模块 | Designer | App | Designer 应用壳、编辑/组态 UI、领域编辑模块 | HY-OD-002 |
| M-UI-RUNTIME | Runtime UI | Runtime | App | Runtime 运行界面与可视化 | HY-OD-002 |
| M-DESIGNER-SHELL | Designer 可执行壳 | Designer | App(exe) | 进程级壳，组装 Designer 模块 | HY-OD-002 |
| M-RUNTIME-SHELL | Runtime 可执行壳 | Runtime | App(exe) | 进程级壳，组装 Runtime 模块 | HY-OD-002 |
| M-SDK | 扩展 SDK | SDK | SDK | 扩展开发公开头/接口；不拥有核心事实 | ADR-HY-014(智能辅助/扩展) |
| M-EXT-AI | 智能辅助引擎承载 | Platform(扩展) | Core | 智能辅助能力接口与编排（不拥有业务事实） | ADR-HY-014(智能辅助) |

> ProjectDocument 事实源唯一位于 M-MODEL / M-ENG-RELEASE（工程与发布内核），Runtime 不重新拥有 Designer 工程定义事实。模型、组态、数据、业务逻辑等不各自建立第二工程事实源。

本表不展开 Service/Manager/Repository 内部职责（留给 WBS-03）。

---

## 四、Module → Compilation Unit Matrix

`Process Meaning` 仅允许：Not implied / Existing executable / Deferred to TD-09。

| Module ID | Compilation Unit | Target Type | Proposed Target Name | Namespace | Proposed Directory | Process Meaning |
|---|---|---|---|---|---|---|
| M-CORE-FOUND | `hy_foundation` | interface | `hy_foundation` | `hy::foundation` | `src/foundation` | Not implied |
| M-CORE-DOMAIN | `hy_domain` | interface | `hy_domain` | `hy::domain` | `src/domain` | Not implied |
| M-MODEL | `huayan_iec61499_model` | shared | `huayan_iec61499_model` | `hy::model` | `src/iec61499` | Not implied |
| M-MODEL | `hy_project_model` | shared | `hy_project_model`（重定位→`src/domain` 或 `src/application`） | `hy::project` | `src/model/project-model` | Not implied |
| M-ENG-RELEASE | `hy_application` | interface | `hy_application` | `hy::application` | `src/application` | Not implied |
| M-ENG-RELEASE | engineering service executables ×6 | executable | `hy-service-engineering-*`(×6) | `hy::svc::engineering::*` | `services/...` | Existing executable |
| M-RUNTIME-EXEC | `hy_runtime_core` | interface | `hy_runtime_core` | `hy::runtime` | `src/runtime` | Not implied |
| M-RUNTIME-EXEC | runtime service executables ×3 | executable | `hy-service-runtime-*`(×3) | `hy::svc::runtime::*` | `services/...` | Existing executable |
| M-RUNTIME-EXEC | `hy_binding` | shared | `hy_binding` | `hy::binding` | `src/binding` | Not implied |
| M-RUNTIME-EXEC | `hy_tags` | shared | `hy_tags` | `hy::tags` | `src/tags` | Not implied |
| M-ASSET-META | `hy_storage_core` | interface | `hy_storage_core` | `hy::storage` | `src/storage` | Not implied |
| M-ASSET-META | `huayan_rustfs_interface` | shared | `huayan_rustfs_interface` | `hy::storage::rustfs` | `src/storage/rustfs` | Not implied |
| M-PLATFORM-COMMON | `hy_common` | interface | `hy_common`（过渡→合并 `foundation`/`domain`） | `hy::common` | `src/platform/common` | Not implied |
| M-PLATFORM-COMMON | `hy_messaging` | shared | `hy_messaging` | `hy::messaging` | `src/messaging` | Not implied |
| M-PLATFORM-COMMON | `hy_protocols` | interface | `hy_protocols` | `hy::protocols` | `src/protocols` | Not implied |
| M-PLATFORM-INFRA | `hy_infrastructure` | interface | `hy_infrastructure` | `hy::infra` | `src/infrastructure` | Not implied |
| M-ADAPTER | `hy_adapters` | shared | `hy_adapters` | `hy::adapters` | `src/adapters` | Not implied |
| M-ADAPTER | adapter service executables ×3 | executable | `hy-service-adapter-*`(×3) | `hy::svc::adapter::*` | `services/...` | Existing executable |
| M-ADAPTER | `hy_gateway` / `hy_gateway_core` | shared/interface | `hy_gateway`/`hy_gateway_core` | `hy::gateway` | `src/gateways` | Not implied |
| M-ADAPTER | `modbus` | shared | `modbus` | `hy::modbus` | `src/gateways/modbus` | Not implied |
| M-UI-DESIGNER | `HuayanShared` | shared | `HuayanShared`（逐步收敛为 `hy_ui_common`） | `Huayan` | `src/common` | Not implied |
| M-UI-DESIGNER | `HuayanUiBridge` | shared | `HuayanUiBridge` | `Huayan::UiBridge` | `src/uibridge` | Not implied |
| M-UI-DESIGNER | `HuayanI18n` | shared | `HuayanI18n` | `Huayan::I18n` | `apps/common/i18n` | Not implied |
| M-DESIGNER-SHELL | `HuayanDesigner` | executable | `HuayanDesigner` | — | `apps/designer` | Existing executable |
| M-DESIGNER-SHELL | `HuayanPrototypeReview` | executable | `HuayanPrototypeReview` | — | `apps/designer` | Existing executable |
| M-RUNTIME-SHELL | `HuayanRuntime` | executable | `HuayanRuntime` | — | `apps/runtime` | Existing executable |
| M-SDK | `huayan-sdk` | interface | `huayan-sdk` | `huayan` | `sdk/cpp` | Not implied |
| M-EXT-AI | `hy_application`（接口扩展位）/ 未来 `hy_intelligence` | interface | 暂挂 `hy_application`；独立 target 待 WBS-03 裁决 | `hy::intelligence` | `src/intelligence`（候选） | Not implied |

> 编译边界足够稳定、依赖可治理、职责可继续由 WBS-02 精化；**不得为形式强行"一模块一个库"**：M-CORE-DOMAIN/M-CORE-FOUND/M-ENG-RELEASE 契约以 INTERFACE 承载，M-MODEL、M-RUNTIME-EXEC 的共享实现以少量 Shared 承载。

---

## 五、Module View

架构逻辑模块与依赖方向（禁止反向依赖）：

```mermaid
graph TD
  FOUND[M-CORE-FOUND Shared Core] --> DOMAIN[M-CORE-DOMAIN Shared Core]
  DOMAIN --> MODEL[M-MODEL 统一模型与语义]
  DOMAIN --> ENG[M-ENG-RELEASE 工程与发布]
  DOMAIN --> RT[M-RUNTIME-EXEC 运行执行]
  DOMAIN --> ASSET[M-ASSET-META 资产与元数据]
  FOUND --> PC[M-PLATFORM-COMMON]
  FOUND --> PI[M-PLATFORM-INFRA]
  DOMAIN --> PC
  PC --> ADAPTER[M-ADAPTER 适配器抽象]
  RT --> ADAPTER
  ENG --> ADAPTER
  MODEL --> ENG
  PC --> SDK[M-SDK 扩展 SDK]
  DOMAIN --> EXTAI[M-EXT-AI 智能辅助]
  UI_D[M-UI-DESIGNER] --> MODEL
  UI_D --> ENG
  UI_D --> UI_COMMON[M-UI 公共/HuayanShared]
  UI_R[M-UI-RUNTIME] --> RT
  UI_R --> UI_COMMON
  DS[M-DESIGNER-SHELL] --> UI_D
  RS[M-RUNTIME-SHELL] --> UI_R
  RS --> RT
```

模块表格视图（见第三章 Target Module Catalog）。依赖约束：Core/Domain 不反向依赖 UI shell；shared module 不反向依赖具体 Designer/Runtime app；Adapter/SDK 不得绕过正式核心端口访问私有实现。

---

## 六、Compilation Unit View

现有 first-party 编译单元依赖图（粗粒度，无显式 cycle）：

```mermaid
graph TD
  FOUND[hy_foundation] --> DOMAIN[hy_domain]
  COMMON[hy_common] --> DOMAIN
  DOMAIN --> APP[hy_application]
  DOMAIN --> PROTO[hy_protocols]
  FOUND --> INFRA[hy_infrastructure]
  DOMAIN --> STORAGE[hy_storage_core]
  COMMON --> MSG[hy_messaging]
  MSG --> ADAPTERS[hy_adapters]
  COMMON --> TAGS[hy_tags]
  TAGS --> BIND[hy_binding]
  PROJ[hy_project_model] --> BIND
  SHARED[HuayanShared] --> MODEL_LIB[huayan_iec61499_model]
  I18N[HuayanI18n] --> SHARED
  UIBR[HuayanUiBridge] --> SHARED
  DESIGNER[HuayanDesigner] --> SHARED
  DESIGNER --> MODEL_LIB
  RUNTIME[HuayanRuntime] --> SHARED
  RUNTIME --> MODEL_LIB
  RUNTIME --> COMMON
  RUNTIME --> PROJ
  RUNTIME --> MSG
  RUNTIME --> ADAPTERS
  RUNTIME --> TAGS
  RUNTIME --> BIND
  SVCS[services/*] --> APP
  SVCS --> DOMAIN
  SVCS --> INFRA
  SVCS --> FOUND
```

编译单元表格视图（见第二章 Existing Inventory 与第四章 Matrix）。

---

## 七、四内核 / 六引擎映射

显式建立：架构内核 / 能力引擎 → 目标逻辑模块 → 编译单元。

| 架构内核 / 能力引擎 | Target Logical Module | Compilation Unit |
|---|---|---|
| 内核① 统一模型与语义 | M-MODEL | `huayan_iec61499_model`、`hy_project_model` |
| 内核② 工程与发布 | M-ENG-RELEASE | `hy_application`（契约）+ engineering service ×6 |
| 内核③ 运行执行 | M-RUNTIME-EXEC | `hy_runtime_core`、`hy_binding`、`hy_tags` + runtime service ×3 |
| 内核④ 资产与元数据 | M-ASSET-META | `hy_storage_core`、`huayan_rustfs_interface` |
| 引擎：模型 | M-MODEL | `huayan_iec61499_model` |
| 引擎：界面组态 | M-UI-DESIGNER / M-UI-RUNTIME | `HuayanShared`、`HuayanUiBridge`、`HuayanI18n`、Designer/Runtime shell |
| 引擎：数据与绑定 | M-RUNTIME-EXEC / M-ADAPTER | `hy_binding`、`hy_tags`、`hy_adapters`、`hy_gateway` |
| 引擎：业务逻辑 | M-RUNTIME-EXEC | `hy_runtime_core`（规则/动作闭环，由 runtime service 承载） |
| 引擎：监测诊断 | M-RUNTIME-EXEC | runtime monitor service（`hy-service-runtime-monitor`） |
| 引擎：智能辅助 | M-EXT-AI | 暂挂 `hy_application` 扩展位；独立 target 待 WBS-03 |

覆盖确认：4/4 内核均有承载；6/6 引擎均有承载；允许多个逻辑能力共享编译单元；不创造第二事实源。

---

## 八、Existing → Target Gap Matrix

| Existing | Target | Verdict | Reason | Future Landing Owner |
|---|---|---|---|---|
| `HuayanShared`（Qt 共享） | M-UI-DESIGNER（`hy_ui_common` 收敛） | ADAPT | 混装 UI 与通用共享，需收敛并明确 Qt 边界 | TD-02 WBS-04 (#1339) + TD-19 |
| `hy_project_model`（过渡目录） | M-MODEL / M-ENG-RELEASE | ADAPT | 工程模型属工程与发布内核，需重定位 | TD-19 |
| `hy_common`（过渡目录） | M-CORE-FOUND / M-CORE-DOMAIN | ADAPT | 平台公共应并入基础/领域核心 | TD-19 |
| `services/realtime`、`services/project-mgmt`（引用不存在） | — | LEGACY/缺失引用 | 根 CMake 引用失效路径，无 target | TD-19 清理引用 |
| 其余 42 个 target | 对应模块 | KEEP | 边界稳定，类型合理 | — |
| 6 个 engineering + 3 runtime + 3 adapter 服务 exe | 内核②/③/适配器部署单元 | KEEP | 落 ADR-HY-007 部署单元，属 Deployment Unit 非 Process 断言 | TD-09（进程/IPC） |
| `huayan_modbus_gateway`/`huayan_opcua_gateway` | OUT_OF_SCOPE | 网关二进制 | Runtime 边界外的独立网关进程 | 既有，不属本 WBS 模块边界 |

**最重要的 Existing → Target 差异**：
1. `HuayanShared` 需收敛为 UI 公共核心并冻结 Qt 边界（WBS-04 决定哪些 target 可链 Qt）；
2. `hy_common` / `hy_project_model` 过渡目录需重定位到基础/领域/工程内核（TD-19 实际重排）；
3. 13 个 `hy-service-*` 部署单元是 Deployment Unit，本 WBS 不将其解释为 Process（进程语义留 TD-09）。

---

## 九、Future Landing Owner

- 实际目录 / CMake 重排 → **TD-19**；
- 职责 / 依赖细化（Service/Manager/Repository 规则、允许禁止依赖矩阵）→ **TD-02 WBS-02**（#1337）；
- Engine/Service/Manager 类型规则 → **TD-02 WBS-03**；
- Qt / C++ 技术边界（哪些 target 可链 Qt、纯标准 C++、豁免规则）→ **TD-02 WBS-04 (#1339)**；
- 自动依赖检查 → **TD-02 WBS-05**；
- 进程/线程/IPC 最终设计 → **TD-09**。

本 WBS 不顺手执行上述后续工作。

---

## 十、Mechanical Gate

```text
Existing first-party production targets discovered = 45
Existing targets classified = 45
Existing target unclassified = 0

Target logical modules = 15
Modules without Architecture Domain = 0
Modules with multiple Primary Architecture Domain = 0
Duplicate Module ID = 0

Compilation units = 45（含现有 target，未新增大规模 target）
Modules without Compilation Unit = 0
Modules with multiple Primary Compilation Unit = 0（多实现共享单元按承载计数）
Duplicate proposed target name = 0

Architecture kernel coverage = 4 / 4
Capability engine coverage = 6 / 6

Explicit process assumptions introduced = 0
Unapproved microservice assumptions introduced = 0

Target compilation dependency cycles = 0
（Core/Domain 不反向依赖 UI；shared 不反向依赖 app；Adapter/SDK 不绕过核心端口）

Existing → Target untraced = 0

Qt policy prematurely frozen = 0（仅标记 UI-facing / core / platform 候选，具体 policy Deferred to TD-02 WBS-04 #1339）
Source-code / directory physical restructuring = 0（本 WBS 仅提出 Target Baseline，不实际移动文件）
```

---

## 十一、Scope / non-goals

### In scope

- 逻辑模块目录与编译单元结构基线；
- namespace / directory ownership 基线；
- 四内核 / 六引擎显式承载映射；
- 粗粒度无循环依赖模块图；
- Existing → Target 差异分类与 Future Landing Owner 路由。

### Non-goals（本 WBS 不做）

- 不重新设计 Huayan 产品架构；
- 不 1:1 映射 内核/引擎 ↔ target/process；
- 不实际移动/重排目录与文件（TD-19）；
- 不修改 CMake / 源码 / 测试；
- 不修改 HY-OD-002 / 任何 ADR；
- 不冻结完整 Qt dependency policy（Deferred to WBS-04 #1339）；
- 不定义进程/线程/IPC（TD-09）；
- 不展开 Service/Manager/Repository 内部职责（WBS-03）。

---

## 相关文档与追踪

- Parent：TD-02 #1313（V0.0-TD-02 实现级软件架构与模块边界）
- 本 WBS：GitHub Issue #1336（TD-02 WBS-01 模块与编译单元划分）
- Input：TD01-WBS01/02/03/04（#1332/#1333/#1334/#1335，均 effective）
- Authority：HY-OD-002 V2.1、ADR-HY-013、ADR-HY-014、ADR-HY-007、ADR-HY-006
- 下游：TD-02 WBS-02 (#1337)、WBS-03、WBS-04 (#1339)、WBS-05；TD-09；TD-19

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.1 | 2026-08-11 | 建立 TD-02 WBS-01 模块与编译单元划分：Authority/Input、Existing Inventory(45)、Target Module Catalog(15)、Module→Compilation Unit Matrix、四内核/六引擎映射、Existing→Target Gap Matrix、Mechanical Gate；不实际重排目录、不修改 CMake/源码/HY-OD-002/ADR | 架构负责人 | 待项目负责人验收 |
