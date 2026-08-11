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

范围：`src/`、`apps/`、`services/`、`sdk/`。排除 `tests/`、`build/`、`dependence/`、`cmake/`。
类型推断：`HUAYAN_LIB_TYPE` 由 `BUILD_SHARED_LIBS` 决定，默认 SHARED；INTERFACE 固定；EXECUTABLE 固定。
依赖证据以实际 `target_link_libraries` 为准（不是目录猜测）。

| Existing Target/Directory | Type | Current Parent | Sources | Current Dependency Evidence（CMake） | Classification |
|---|---|---|---|---|---|
| `HuayanShared` | Shared | `src/common` | 工程/发布/UI 混装共享（projectdocument/projectmodel/pagemodel/widgetmeta/bindingmodel/actionmodel/alarmservice/historyservice/audit） | `HuayanI18n`；`Qt6::Core`；spdlog | ADAPT / transitional（跨 M-MODEL/M-ENG-RELEASE/M-UI 混装，需 TD-19 拆解） |
| `HuayanI18n` | Shared | `apps/common/i18n` | i18n 资源 | `Qt6::Core` | KEEP |
| `hy_foundation` | INTERFACE | `src/foundation` | 基础类型 | 无（仅 rapidjson 条件 INTERFACE） | KEEP |
| `hy_common` | INTERFACE | `src/platform/common` | 平台公共 | **无 link**（纯 header） | ADAPT（过渡→`foundation`/`domain`） |
| `hy_domain` | INTERFACE | `src/domain` | 领域契约 | `hy_foundation` | KEEP |
| `hy_application` | INTERFACE | `src/application` | 应用层契约 | `hy_domain` | KEEP |
| `hy_infrastructure` | INTERFACE | `src/infrastructure` | 基础设施契约 | `hy_foundation` | KEEP |
| `hy_protocols` | INTERFACE | `src/protocols` | 协议契约 | `hy_domain`、`hy_foundation` | KEEP |
| `hy_runtime_core` | INTERFACE | `src/runtime` | Runtime 核心契约 | `hy_application`、`hy_infrastructure`、`hy_protocols` | KEEP |
| `hy_storage_core` | INTERFACE | `src/storage` | 存储契约（非资产事实） | `hy_domain`、`hy_foundation`、`hy_infrastructure` | KEEP（Storage 基础设施，非资产内核承载） |
| `hy_gateway_core` | INTERFACE | `src/gateways` | 网关契约 | `hy_application`、`hy_protocols` | KEEP |
| `hy_messaging` | Shared | `src/messaging` | 消息 | `hy_common` | KEEP |
| `hy_adapters` | Shared | `src/adapters` | 适配器抽象 | `hy_messaging` | KEEP |
| `hy_tags` | Shared | `src/tags` | 标签 | `hy_common`、`hy_messaging` | KEEP |
| `hy_binding` | Shared | `src/binding` | 绑定 | `hy_common`、`hy_project_model`、`hy_tags` | KEEP |
| `hy_project_model` | Shared | `src/model/project-model` | 工程模型引擎（消费 M-ENG-RELEASE 事实） | `hy_common` | ADAPT（过渡→`domain`/`application`；Primary Ownership 归 M-ENG-RELEASE） |
| `huayan_iec61499_model` | Shared | `src/iec61499` | IEC61499 模型语义 | `HuayanShared`；`Qt6::Core` | KEEP（M-MODEL 承载） |
| `huayan_model_validator` | EXECUTABLE | `src/iec61499` | CLI 模型校验工具 | `huayan_iec61499_model` | DEVELOPER/CLI TOOL |
| `huayan_rustfs_interface` | Shared | `src/storage/rustfs` | RustFS 持久化接口 | `Qt6::Core` | KEEP（M-ASSET-META 基础设施依赖，非事实拥有者） |
| `HuayanUiBridge` | Shared | `src/uibridge` | UI 桥接（ActionExecutor/FlowRuntime） | `HuayanShared`、`HuayanI18n`；Qt GUI/Quick | KEEP（M-UI 承载） |
| `hy_gateway` | Shared | `src/gateways` | 网关实现 | `hy_common`、`hy_messaging` | KEEP |
| `modbus` | Shared | `src/gateways/modbus` | 包装 FetchContent libmodbus | 无 first-party | BUNDLED/THIRD-PARTY |
| `huayan_modbus_gateway` | EXECUTABLE | `src/gateways/modbus` | Modbus 网关二进制 | 无 first-party（仅 modbus/第三方） | FIRST-PARTY PRODUCT ADAPTER/GATEWAY（属 M-ADAPTER 承载，非 OUT_OF_SCOPE） |
| `huayan_opcua_gateway` | EXECUTABLE | `src/gateways/opcua` | OPC UA 网关二进制 | 无 first-party（第三方 opcua 栈） | FIRST-PARTY PRODUCT ADAPTER/GATEWAY（属 M-ADAPTER 承载，非 OUT_OF_SCOPE） |
| `HuayanDesigner` | EXECUTABLE | `apps/designer` | Designer shell（内嵌 engineering-project/asset 服务源码） | `HuayanShared`、`huayan_iec61499_model`；Qt | KEEP（M-DESIGNER-SHELL） |
| `HuayanPrototypeReview` | EXECUTABLE | `apps/designer` | 原型审核入口 | Qt（仅 UI） | PROTOTYPE/REVIEW TOOL |
| `HuayanRuntime` | EXECUTABLE | `apps/runtime` | Runtime shell | `HuayanShared`、`huayan_iec61499_model`、`hy_common`、`hy_project_model`、`hy_messaging`、`hy_adapters`、`hy_tags`、`hy_binding`；Qt/Sql | KEEP（M-RUNTIME-SHELL） |
| `huayan-sdk` | INTERFACE | `sdk/cpp` | 扩展 SDK | nlohmann_json（第三方） | KEEP（M-SDK） |
| `hy-service-engineering-project` | EXECUTABLE | `services/...engineering-project` | 工程模型服务 | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` | KEEP（部署单元，M-ENG-RELEASE） |
| `hy-service-engineering-asset` | EXECUTABLE | `services/...engineering-asset` | 资产服务 | 同上 | KEEP（M-ASSET-META 承载/部署单元） |
| `hy-service-engineering-package` | EXECUTABLE | `services/...engineering-package` | 发布包服务 | 同上 | KEEP（M-ENG-RELEASE） |
| `hy-service-engineering-deployment` | EXECUTABLE | `services/...engineering-deployment` | 部署编排服务 | 同上 | KEEP（M-ENG-RELEASE） |
| `hy-service-engineering-release` | EXECUTABLE | `services/...engineering-release` | 发布服务 | `hy_application`、`hy_domain`、`hy_infrastructure` | KEEP（M-ENG-RELEASE） |
| `hy-service-governance-version` | EXECUTABLE | `services/...governance-version` | 版本治理服务 | `hy_application`、`hy_domain`、`hy_infrastructure` | KEEP（M-ENG-RELEASE/M-ASSET-META 边界） |
| `hy-service-runtime-engine` | EXECUTABLE | `services/...runtime-engine` | 运行引擎服务 | `hy_foundation` | KEEP（部署单元，M-RUNTIME-EXEC） |
| `hy-service-runtime-binding` | EXECUTABLE | `services/...runtime-binding` | 运行绑定服务 | `hy_foundation` | KEEP（M-RUNTIME-EXEC） |
| `hy-service-runtime-monitor` | EXECUTABLE | `services/...runtime-monitor` | 运行监测服务 | `hy_foundation` | KEEP（M-RUNTIME-EXEC/监测诊断引擎） |
| `hy-service-adapter-modbus` | EXECUTABLE | `services/...adapter-modbus` | Modbus 适配服务 | `hy_foundation` | KEEP（部署单元，M-ADAPTER） |
| `hy-service-adapter-mqtt` | EXECUTABLE | `services/...adapter-mqtt` | MQTT 适配服务 | `hy_foundation` | KEEP（M-ADAPTER） |
| `hy-service-adapter-opcua` | EXECUTABLE | `services/...adapter-opcua` | OPC UA 适配服务 | `hy_foundation` | KEEP（M-ADAPTER） |
| `hy-service-storage-history` | EXECUTABLE | `services/...storage-history` | 历史存储服务 | `hy_foundation` | KEEP（部署单元，独立 History 事实所有权，不属 M-ASSET-META） |

**基数统计（机械拆分，不得统一写 45）**：

```text
Observed repository CMake targets = 45
  First-party product targets (P)        = 37
    - Shared/Interface 库（first-party）  = 22
    - 产品 executable（Designer/Runtime/gateway/13 service）
                                      = 15
  Developer/CLI tools (D)               = 1  (huayan_model_validator)
  Prototype/review targets (R)          = 1  (HuayanPrototypeReview)
  Bundled/third-party targets (X)       = 1  (modbus = FetchContent libmodbus)
  Out-of-scope existing targets (O)     = 0  (历史网关二进制重判为 first-party adapter/gateway)
  Test targets = excluded（HuayanDesignerStateMatrix 等 5 + huayan-sdk-test + examples，单独计数不计 P）
Observed classification missing = 0
```

分类：KEEP=39（含 22 lib + 15 exe + sdk + uibridge），ADAPT=3（`HuayanShared`、`hy_common`、`hy_project_model`），DEVELOPER_TOOL=1（`huayan_model_validator`），PROTOTYPE_TOOL=1（`HuayanPrototypeReview`），BUNDLED_THIRD_PARTY=1（`modbus`），OUT_OF_SCOPE=0。
注：原 OUT_OF_SCOPE=2 的网关二进制重判为 first-party product adapter/gateway（属 M-ADAPTER 承载），不再直接 OUT_OF_SCOPE。

> 注：`services/realtime`、`services/project-mgmt` 在根 CMakeLists 中被引用但磁盘不存在，无 target，不计入。
> `huayan_model_validator` 是 `src/iec61499/CMakeLists.txt` 内 `add_executable` 的 CLI 工具，非产品模块；`HuayanPrototypeReview` 是 `apps/designer/CMakeLists.txt` 内 `HUAYAN_PROTOTYPE_REVIEW` 开关的原型审核入口，无正式 Authority 证明其属交付产品。

---

## 三、Target Module Catalog（目标逻辑模块目录）

自顶向下由 Authority 推导。每个模块仅一个 Primary Architecture Domain。

| Module ID | Canonical Name | Architecture Domain | Product Form | Boundary Summary | Source Authority |
|---|---|---|---|---|---|
| M-CORE-FOUND | 基础公共核心 | Shared Core | SDK/Core | 基础类型、错误、时钟、容器、契约原语；不依赖任何领域/UI | ADR-HY-006 |
| M-CORE-DOMAIN | 领域契约核心 | Shared Core | Core | 模型/工程/运行领域接口与值类型；依赖 FOUND | ADR-HY-013 |
| M-MODEL | 统一模型与语义内核 | Kernel: 统一模型与语义 | Core | **仅**负责模型语义/定义/类型-对象-应用语义规则/语义不变量/模型版本化投影/事实所有权判定规则；**不拥有** ProjectDocument 工程聚合与修订生命周期 | ADR-HY-013, ADR-HY-014(模型引擎) |
| M-ENG-RELEASE | 工程与发布内核 | Kernel: 工程与发布 | Core | **唯一拥有**工程聚合/ProjectDocument/Project Revision/Effective Engineering Baseline/Release Candidate/Release Baseline/RuntimeSnapshot/RuntimePackage/工程与发布版本生命周期 | ADR-HY-013 |
| M-RUNTIME-EXEC | 运行执行内核 | Kernel: 运行执行 | Core | 运行实例、规则、动作、绑定求值、监测闭环（仅生产运行责任，不拥有工程/资产事实） | ADR-HY-013, ADR-HY-014(数据与绑定/业务逻辑/监测诊断) |
| M-ASSET-META | 资产与元数据内核 | Kernel: 资产与元数据 | Core | **唯一拥有**资产定义/资产包/版本化引用/来源与出处/完整性/兼容性/许可证事实；承载 engineering-asset / governance-version 服务 | ADR-HY-013 |
| M-PLATFORM-COMMON | 平台公共能力 | Platform | Core | 平台无关公共工具（消息、标签、协议契约）；存储仅作基础设施 | ADR-HY-006, ADR-HY-014(数据与绑定) |
| M-PLATFORM-INFRA | 基础设施边界 | Platform | Core | IO、调度、时间、日志、持久化抽象 | ADR-HY-006 |
| M-ADAPTER | 适配器抽象 | Adapter | Adapter | 协议/设备适配端口与映射抽象；含 modbus/opcua/modbus/mqtt 网关二进制承载 | ADR-HY-014(数据与绑定) |
| M-UI-DESIGNER | Designer 应用外壳与编辑模块 | Designer | App | Designer 应用壳、编辑/组态 UI、领域编辑模块 | HY-OD-002 |
| M-UI-RUNTIME | Runtime UI | Runtime | App | Runtime 运行界面与可视化 | HY-OD-002 |
| M-DESIGNER-SHELL | Designer 可执行壳 | Designer | App(exe) | 进程级壳，组装 Designer 模块 | HY-OD-002 |
| M-RUNTIME-SHELL | Runtime 可执行壳 | Runtime | App(exe) | 进程级壳，组装 Runtime 模块 | HY-OD-002 |
| M-SDK | 扩展 SDK | SDK | SDK | 扩展开发公开头/接口；不拥有核心事实 | ADR-HY-014(智能辅助/扩展) |
| M-EXT-AI | 智能辅助引擎承载 | Platform(扩展) | Core | 智能辅助能力接口与编排（不拥有业务事实） | ADR-HY-014(智能辅助) |
| M-HISTORY | 历史与审计事实内核（候选逻辑模块） | Kernel: 资产与元数据（独立事实所有权，不并入 M-ASSET-META） | Core | **独立拥有**长期 History/Audit 事实（不属 Asset Metadata）；承载 hy-service-storage-history；Storage/RustFS 仅基础设施 | ADR-HY-014（长期 History 独立事实所有权） |

> **ProjectDocument 事实所有权唯一**：Model semantic facts owner = M-MODEL；Engineering aggregate / ProjectDocument lifecycle owner = **M-ENG-RELEASE**；不得再写两个模块共同拥有"单一工程事实源"。`hy_project_model`（现有 CU）可由多模块消费，但 Primary Ownership 唯一归 M-ENG-RELEASE。
> `HuayanShared` 当前混装 projectdocument/projectmodel/...，属 ADAPT/transitional，未来拆解（TD-19）后工程聚合事实归 M-ENG-RELEASE、模型语义归 M-MODEL。
> 资产与元数据内核 M-ASSET-META 通过 `hy-service-engineering-asset` / `hy-service-governance-version` 承载；Storage / RustFS 仅回答"怎么持久化"，列为 Infrastructure / Secondary Dependency，不得作为资产事实拥有者。
> M-HISTORY 独立承载 History，不得为补资产内核塞入 M-ASSET-META。

本表不展开 Service/Manager/Repository 内部职责（留给 WBS-03）。

---

## 四、Module → Compilation Unit Matrix

`Process Meaning` 仅允许：Not implied / Existing executable / Deferred to TD-09。

| Module ID | Compilation Unit | Target Type | Proposed Target Name | Namespace | Proposed Directory | Process Meaning |
|---|---|---|---|---|---|---|
| M-CORE-FOUND | `hy_foundation` | interface | `hy_foundation` | `hy::foundation` | `src/foundation` | Not implied |
| M-CORE-DOMAIN | `hy_domain` | interface | `hy_domain` | `hy::domain` | `src/domain` | Not implied |
| M-MODEL | `huayan_iec61499_model`（仅模型语义，不含 ProjectDocument） | shared | `huayan_iec61499_model` | `hy::model` | `src/iec61499` | Not implied |
| M-ENG-RELEASE | `hy_application` | interface | `hy_application` | `hy::application` | `src/application` | Not implied |
| M-ENG-RELEASE | engineering service executables ×5（project/package/deployment/release + governance-version 协调） | executable | `hy-service-engineering-project`/`-package`/`-deployment`/`-release` | `hy::svc::engineering::*` | `services/...` | Existing executable |
| M-ENG-RELEASE | `hy_project_model`（ProjectDocument 事实承载，ADAPT） | shared | `hy_project_model`（重定位→`src/domain`/`src/application`） | `hy::project` | `src/model/project-model` | Not implied |
| M-RUNTIME-EXEC | `hy_runtime_core` | interface | `hy_runtime_core` | `hy::runtime` | `src/runtime` | Not implied |
| M-RUNTIME-EXEC | runtime service executables ×3（engine/binding/monitor） | executable | `hy-service-runtime-engine`/`-binding`/`-monitor`（monitor 亦承载监测诊断引擎 Runtime 投影） | `hy::svc::runtime::*` | `services/...` | Existing executable |
| M-RUNTIME-EXEC | `hy_binding` | shared | `hy_binding` | `hy::binding` | `src/binding` | Not implied |
| M-RUNTIME-EXEC | `hy_tags` | shared | `hy_tags` | `hy::tags` | `src/tags` | Not implied |
| M-ASSET-META | `hy-service-engineering-asset`（资产事实主承载） | executable | `hy-service-engineering-asset` | `hy::svc::engineering::asset` | `services/...engineering-asset` | Existing executable |
| M-ASSET-META | `hy-service-governance-version`（版本引用/兼容性） | executable | `hy-service-governance-version` | `hy::svc::governance::version` | `services/...governance-version` | Existing executable |
| M-ASSET-META | `hy_storage_core`（Secondary：持久化基础设施，非事实拥有者） | interface | `hy_storage_core` | `hy::storage` | `src/storage` | Not implied |
| M-ASSET-META | `huayan_rustfs_interface`（Secondary：RustFS 基础设施依赖） | shared | `huayan_rustfs_interface` | `hy::storage::rustfs` | `src/storage/rustfs` | Not implied |
| M-HISTORY | `hy-service-storage-history`（独立 History/Audit 事实） | executable | `hy-service-storage-history` | `hy::svc::storage::history` | `services/...storage-history` | Existing executable |
| M-PLATFORM-COMMON | `hy_common` | interface | `hy_common`（过渡→合并 `foundation`/`domain`） | `hy::common` | `src/platform/common` | Not implied |
| M-PLATFORM-COMMON | `hy_messaging` | shared | `hy_messaging` | `hy::messaging` | `src/messaging` | Not implied |
| M-PLATFORM-COMMON | `hy_protocols` | interface | `hy_protocols` | `hy::protocols` | `src/protocols` | Not implied |
| M-PLATFORM-INFRA | `hy_infrastructure` | interface | `hy_infrastructure` | `hy::infra` | `src/infrastructure` | Not implied |
| M-ADAPTER | `hy_adapters` | shared | `hy_adapters` | `hy::adapters` | `src/adapters` | Not implied |
| M-ADAPTER | adapter service executables ×3 | executable | `hy-service-adapter-*`(×3) | `hy::svc::adapter::*` | `services/...` | Existing executable |
| M-ADAPTER | `hy_gateway` / `hy_gateway_core` | shared/interface | `hy_gateway`/`hy_gateway_core` | `hy::gateway` | `src/gateways` | Not implied |
| M-ADAPTER | `huayan_modbus_gateway` / `huayan_opcua_gateway`（网关二进制） | executable | `huayan_modbus_gateway`/`huayan_opcua_gateway` | `hy::gateway` | `src/gateways/*` | Existing executable |
| M-ADAPTER | `modbus`（bundled 第三方，承载于此域） | shared | `modbus` | — | `src/gateways/modbus` | Not implied |
| M-UI-DESIGNER | `HuayanShared`（ADAPT：待拆解工程/模型事实回归各内核） | shared | `HuayanShared`（收敛为 `hy_ui_common`） | `Huayan` | `src/common` | Not implied |
| M-UI-DESIGNER | `HuayanUiBridge` | shared | `HuayanUiBridge` | `Huayan::UiBridge` | `src/uibridge` | Not implied |
| M-UI-DESIGNER | `HuayanI18n` | shared | `HuayanI18n` | `Huayan::I18n` | `apps/common/i18n` | Not implied |
| M-DESIGNER-SHELL | `HuayanDesigner` | executable | `HuayanDesigner` | — | `apps/designer` | Existing executable |
| M-RUNTIME-SHELL | `HuayanRuntime` | executable | `HuayanRuntime` | — | `apps/runtime` | Existing executable |
| M-SDK | `huayan-sdk` | interface | `huayan-sdk` | `huayan` | `sdk/cpp` | Not implied |
| M-EXT-AI | `hy_application`（接口扩展位）/ 未来 `hy_intelligence` | interface | 暂挂 `hy_application`；独立 target 待 WBS-03 裁决 | `hy::intelligence` | `src/intelligence`（候选） | Not implied |

> 编译边界足够稳定、依赖可治理、职责可继续由 WBS-02 精化；**不得为形式强行"一模块一个库"**：M-CORE-DOMAIN/M-CORE-FOUND/M-ENG-RELEASE 契约以 INTERFACE 承载，M-MODEL、M-RUNTIME-EXEC 的共享实现以少量 Shared 承载。
> 工具类（`huayan_model_validator`）与原型（`HuayanPrototypeReview`）不映射为产品逻辑模块（分别为 DEVELOPER_TOOL / PROTOTYPE_TOOL），见第二章分类。

### 4.1 Target Baseline Compilation Units（区别于 Observed）

Observed CU（现有真实 CMake target）≠ Target Baseline CU（本 WBS 批准的目标代码层编译边界）。Target Baseline 由模块职责/稳定依赖/事实所有权/编译治理推导，仍禁止"一模块一库"。

| Target CU ID | Proposed Target | Primary Logical Module | Secondary Consumers | Current Existing Target(s) | Target Type | Status |
|---|---|---|---|---|---|---|
| TCU-FOUND | `hy_foundation` | M-CORE-FOUND | 全体 | `hy_foundation` | interface | EXISTING_KEEP |
| TCU-DOMAIN | `hy_domain` | M-CORE-DOMAIN | app/proto/storage/runtime | `hy_domain`、（合并 `hy_common`） | interface | EXISTING_ADAPT |
| TCU-MODEL | `huayan_iec61499_model` | M-MODEL | Designer/Runtime | `huayan_iec61499_model` | shared | EXISTING_KEEP |
| TCU-ENG | `hy_application` + engineering svc | M-ENG-RELEASE | Designer/Runtime/services | `hy_application`、6 engineering svc、`hy_project_model` | interface + executable | EXISTING_ADAPT |
| TCU-RUNTIME | `hy_runtime_core` + `hy_binding` + `hy_tags` | M-RUNTIME-EXEC | Runtime/services | `hy_runtime_core`、`hy_binding`、`hy_tags`、2 runtime svc | interface + shared + executable | EXISTING_KEEP |
| TCU-ASSET | asset/version svc | M-ASSET-META | Designer/Runtime | `hy-service-engineering-asset`、`hy-service-governance-version` | executable | EXISTING_KEEP |
| TCU-ASSET-STORE | `hy_storage_core` + `huayan_rustfs_interface` | M-ASSET-META（Secondary） | services | `hy_storage_core`、`huayan_rustfs_interface` | interface + shared | EXISTING_KEEP |
| TCU-HISTORY | `hy-service-storage-history` | M-HISTORY | Runtime/monitor | `hy-service-storage-history` | executable | EXISTING_KEEP |
| TCU-PLATFORM | `hy_messaging` + `hy_protocols` + `hy_infrastructure` | M-PLATFORM-COMMON/INFRA | 多域 | `hy_messaging`、`hy_protocols`、`hy_infrastructure` | shared + interface | EXISTING_KEEP |
| TCU-ADAPTER | `hy_adapters` + `hy_gateway` + adapter svc + gateway bin | M-ADAPTER | Runtime | `hy_adapters`、`hy_gateway`/`hy_gateway_core`、3 adapter svc、2 gateway bin | shared + interface + executable | EXISTING_KEEP |
| TCU-UI-COMMON | `hy_ui_common`（收敛自 `HuayanShared`）+ `HuayanUiBridge` + `HuayanI18n` | M-UI-DESIGNER | Designer/Runtime | `HuayanShared`、`HuayanUiBridge`、`HuayanI18n` | shared | EXISTING_ADAPT |
| TCU-DESIGNER | `HuayanDesigner` | M-DESIGNER-SHELL | — | `HuayanDesigner` | executable | EXISTING_KEEP |
| TCU-RUNTIME-SHELL | `HuayanRuntime` | M-RUNTIME-SHELL | — | `HuayanRuntime` | executable | EXISTING_KEEP |
| TCU-SDK | `huayan-sdk` | M-SDK | 扩展方 | `huayan-sdk` | interface | EXISTING_KEEP |
| TCU-AI | `hy_intelligence`（候选） | M-EXT-AI | Designer/Runtime | 无（暂挂 `hy_application`） | interface | TARGET_CANDIDATE（当前不存在，实际创建留 TD-19） |
| TCU-MODEL-VALIDATOR | `huayan_model_validator` | （工具，不属产品模块） | — | `huayan_model_validator` | executable | TOOL |
| TCU-PROTOTYPE | `HuayanPrototypeReview` | （原型，不属产品模块） | — | `HuayanPrototypeReview` | executable | TOOL |
| TCU-MODBUS-EXT | `modbus` | （bundled 第三方） | gateway | `modbus` | shared | EXTERNAL |

**Target Baseline CU 数（product 编译边界）= 15**（TCU-FOUND…TCU-AI，其中 TCU-AI 为 candidate）；另 TOOL=2、EXTERNAL=1 不计入 product 编译边界基线。
**Observed CU = 45**（见第二章）。Target Baseline CU ≠ Observed（不得默认相等）。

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

**箭头语义**：`Provider --> Consumer`（箭头由被依赖方指向依赖方，即 A --> B 表示 B 的 `target_link_libraries` 含 A）。下图**每一条边均来自实际 CMake `target_link_libraries` / INTERFACE 依赖**，以 CMake 为准。

```mermaid
graph TD
  FOUND[hy_foundation] --> DOMAIN[hy_domain]
  FOUND --> INFRA[hy_infrastructure]
  FOUND --> PROTO[hy_protocols]
  DOMAIN --> APP[hy_application]
  DOMAIN --> PROTO
  DOMAIN --> STORAGE[hy_storage_core]
  FOUND --> STORAGE
  INFRA --> STORAGE
  COMMON[hy_common] --> MSG[hy_messaging]
  MSG --> ADAPTERS[hy_adapters]
  COMMON --> TAGS[hy_tags]
  MSG --> TAGS
  COMMON --> BIND[hy_binding]
  TAGS --> BIND
  PROJ[hy_project_model] --> BIND
  COMMON --> PROJ
  COMMON --> GW[hy_gateway]
  MSG --> GW
  APP --> GWCORE[hy_gateway_core]
  PROTO --> GWCORE
  I18N[HuayanI18n] --> SHARED[HuayanShared]
  SHARED --> MODEL_LIB[huayan_iec61499_model]
  SHARED --> UIBR[HuayanUiBridge]
  I18N --> UIBR
  MODEL_LIB --> VALIDATOR[huayan_model_validator TOOL]
  SHARED --> DESIGNER[HuayanDesigner]
  MODEL_LIB --> DESIGNER
  SHARED --> RUNTIME[HuayanRuntime]
  MODEL_LIB --> RUNTIME
  COMMON --> RUNTIME
  PROJ --> RUNTIME
  MSG --> RUNTIME
  ADAPTERS --> RUNTIME
  TAGS --> RUNTIME
  BIND --> RUNTIME
  APP --> ENGSVC[engineering svc x6]
  DOMAIN --> ENGSVC
  INFRA --> ENGSVC
  FOUND --> ENGSVC
  FOUND --> RTSVC[runtime/adapter/history svc]
```

**CMake 逐边核对（来源 target_link_libraries）**：

| Provider | Consumer | CMake 证据文件 |
|---|---|---|
| hy_foundation | hy_domain | `src/domain/CMakeLists.txt` |
| hy_foundation | hy_infrastructure | `src/infrastructure/CMakeLists.txt` |
| hy_foundation、hy_domain | hy_protocols | `src/protocols/CMakeLists.txt` |
| hy_domain | hy_application | `src/application/CMakeLists.txt` |
| hy_domain、hy_foundation、hy_infrastructure | hy_storage_core | `src/storage/CMakeLists.txt` |
| hy_common | hy_messaging | `src/messaging/CMakeLists.txt` |
| hy_messaging | hy_adapters | `src/adapters/CMakeLists.txt` |
| hy_common、hy_messaging | hy_tags | `src/tags/CMakeLists.txt` |
| hy_common、hy_project_model、hy_tags | hy_binding | `src/binding/CMakeLists.txt` |
| hy_common | hy_project_model | `src/model/project-model/CMakeLists.txt` |
| hy_common、hy_messaging | hy_gateway | `src/gateways/CMakeLists.txt` |
| hy_application、hy_protocols | hy_gateway_core | `src/gateways/CMakeLists.txt` |
| HuayanI18n | HuayanShared | `src/common/CMakeLists.txt` |
| HuayanShared | huayan_iec61499_model | `src/iec61499/CMakeLists.txt` |
| HuayanShared、HuayanI18n | HuayanUiBridge | `src/uibridge/CMakeLists.txt` |
| huayan_iec61499_model | huayan_model_validator | `src/iec61499/CMakeLists.txt` |
| HuayanShared、huayan_iec61499_model | HuayanDesigner | `apps/designer/CMakeLists.txt` |
| HuayanShared、huayan_iec61499_model、hy_common、hy_project_model、hy_messaging、hy_adapters、hy_tags、hy_binding | HuayanRuntime | `apps/runtime/CMakeLists.txt` |
| hy_application、hy_domain、hy_infrastructure、hy_foundation | engineering svc ×6 | `services/hy-service-engineering-*/CMakeLists.txt` |
| hy_foundation | runtime/adapter/history svc ×7 | `services/hy-service-{runtime,adapter,storage}-*/CMakeLists.txt` |

> 更正记录：旧版误写 `hy_common --> hy_domain`（CMake 中 `hy_domain` 仅 link `hy_foundation`，`hy_common` 为纯 header 无 link）；旧版遗漏 `HuayanShared --> HuayanUiBridge`、`huayan_iec61499_model --> huayan_model_validator`、`hy_gateway`/`hy_gateway_core` 边，现已按 CMake 补全并删除无证据边。
> **无环**：所有边方向单调（foundation/common → 上层 → app/shell/service），无回边。

编译单元表格视图（见第二章 Existing Inventory 与第四章 Matrix / Target Baseline CU）。

---

## 七、四内核 / 六引擎映射

### 7.1 四类架构内核映射（内核 → 逻辑模块 → 编译单元）

| 架构内核 | Target Logical Module | Compilation Unit | 承载说明 |
|---|---|---|---|
| 内核① 统一模型与语义 | M-MODEL | `huayan_iec61499_model`（仅模型语义） | 不拥有 ProjectDocument |
| 内核② 工程与发布 | M-ENG-RELEASE | `hy_application`（契约）+ engineering svc ×5 + `hy_project_model`（ProjectDocument 事实主承载） | ProjectDocument/Revision/Baseline/Package 唯一拥有 |
| 内核③ 运行执行 | M-RUNTIME-EXEC | `hy_runtime_core`、`hy_binding`、`hy_tags` + runtime svc ×3 | 仅生产运行责任 |
| 内核④ 资产与元数据 | M-ASSET-META（+ M-HISTORY 独立事实） | `hy-service-engineering-asset`、`hy-service-governance-version`（资产事实主承载）；`hy_storage_core`/`huayan_rustfs_interface` 仅 Secondary 基础设施；History 事实由 M-HISTORY（`hy-service-storage-history`）独立拥有 | **无 storage-only 映射**；资产事实主承载 = asset/version 服务，不是 storage |

覆盖确认：4/4 内核均有**非 storage-only** 承载；资产内核事实主承载为 engineering-asset/governance-version。

### 7.2 六类能力引擎跨生命周期投影矩阵

能力引擎是**跨生命周期能力集合**，不是 Runtime 模块或进程。逐引擎给出 Designer / Engineering-Publish / Runtime 投影。

| Engine | Designer Projection | Engineering/Publish Projection | Runtime Projection | Primary Facts / Constraints | Compilation Units |
|---|---|---|---|---|---|
| 模型引擎 | Designer 模型定义/编辑/校验（`HuayanShared` 模型编辑 + `huayan_iec61499_model`） | ProjectDocument 工程投影、发布时版本化模型投影（M-ENG-RELEASE：`hy_project_model` + engineering svc） | Runtime 类型/身份/语义解析（`hy-service-runtime-engine`） | 模型语义事实归 M-MODEL；**模型引擎不拥有 ProjectDocument** | `huayan_iec61499_model`、`hy_application`、engineering svc、`hy-service-runtime-engine` |
| 界面组态引擎 | Designer 页面/布局/组件/交互编辑（`HuayanShared` UI 模型 + `HuayanUiBridge`） | 工程修订中的界面定义、发布后界面投影（M-ENG-RELEASE：`hy_project_model` 页面模型） | Runtime UI 消费固定界面投影（`HuayanRuntime` + `HuayanUiBridge`） | 界面定义事实归工程聚合（M-ENG-RELEASE），Runtime 只读投影 | `HuayanShared`、`HuayanUiBridge`、`HuayanI18n`、`HuayanRuntime` |
| 数据与绑定引擎 | Designer 绑定定义（`HuayanShared` bindingmodel） | 工程修订/发布绑定投影（`hy_project_model` + engineering svc） | Runtime binding 求值（`hy_binding`/`hy_tags` + `hy-service-runtime-binding`）+ Adapter 连接事实消费（`hy_adapters`/adapter svc） | 绑定定义事实归工程聚合；连接事实由 Adapter 提供 | `hy_binding`、`hy_tags`、`hy_adapters`、`hy_gateway`、`hy-service-runtime-binding`、adapter svc ×3 |
| 业务逻辑引擎 | Designer 逻辑设计/校验/仿真（`HuayanShared` actionmodel + `HuayanUiBridge` FlowRuntime/ActionExecutor 设计态） | 发布投影（`hy_project_model` 动作/流程定义 + engineering svc 打包） | Runtime 受控执行 + 监视 + 诊断 + 审计（`hy-service-runtime-engine` 生产执行，`hy-service-runtime-monitor` 监视，`hy-service-storage-history` 审计） | **非 Runtime-only**：设计/校验/仿真/发布/执行/监视/诊断/审计全生命周期；仅生产执行责任属 Runtime Engine | `HuayanShared`、`HuayanUiBridge`、`hy_project_model`、`hy_runtime_core`、`hy-service-runtime-engine`、`hy-service-runtime-monitor` |
| 监测诊断引擎 | Designer 监测/诊断规则定义（`HuayanShared` alarm/诊断规则编辑） | 工程/发布投影（`hy_project_model` 监测规则 + engineering svc） | Runtime monitor/diagnosis（`hy-service-runtime-monitor`） | History/Audit 作为**独立事实消费者/提供者**（M-HISTORY / `hy-service-storage-history`），不被诊断引擎笼统拥有 | `HuayanShared`、`hy_project_model`、`hy-service-runtime-monitor`、（消费）`hy-service-storage-history` |
| 智能辅助引擎 | Designer 辅助（Target extension / no dedicated CU yet） | 发布辅助校验（Target extension / no dedicated CU yet） | Runtime 建议/解释（Target extension / no dedicated CU yet） | 不拥有业务事实；不强行新建微服务 | 暂挂 `hy_application` 扩展位；`hy_intelligence` = TARGET_CANDIDATE（当前无 CU） |

覆盖确认：6/6 引擎均给出 Designer + Engineering/Publish + Runtime 三投影；无 Runtime-only 退化；无能力引擎事实所有权重复（ProjectDocument→M-ENG-RELEASE，History→M-HISTORY，模型语义→M-MODEL）。

---

## 八、Existing → Target Gap Matrix

| Existing | Target | Verdict | Reason | Future Landing Owner |
|---|---|---|---|---|
| `HuayanShared`（混装 projectdocument/projectmodel/UI） | M-UI-DESIGNER（`hy_ui_common`）+ 工程事实回 M-ENG-RELEASE + 模型语义回 M-MODEL | ADAPT | 跨内核混装事实，需拆解并明确 Qt 边界 | TD-02 WBS-04 (#1339) + TD-19 |
| `hy_project_model`（过渡目录） | M-ENG-RELEASE（Primary，ProjectDocument 事实） | ADAPT | 工程聚合属工程与发布内核，Primary Ownership 唯一 | TD-19 |
| `hy_common`（纯 header 过渡） | M-CORE-FOUND / M-CORE-DOMAIN | ADAPT | 平台公共应并入基础/领域核心 | TD-19 |
| `services/realtime`、`services/project-mgmt`（引用不存在） | — | LEGACY/缺失引用 | 根 CMake 引用失效路径，无 target | TD-19 清理引用 |
| `hy-service-engineering-asset`、`hy-service-governance-version` | M-ASSET-META（资产事实主承载） | KEEP | 资产定义/版本引用/兼容性事实，非 storage | TD-09（进程/IPC） |
| `hy-service-storage-history` | M-HISTORY（独立 History/Audit 事实） | KEEP | History 独立事实所有权，不并入 M-ASSET-META | TD-09 |
| `hy_storage_core`、`huayan_rustfs_interface` | M-ASSET-META（Secondary 基础设施） | KEEP | 仅回答"怎么持久化"，不拥有资产事实 | — |
| 6 engineering + 3 runtime + 3 adapter service exe | 内核②/③/适配器部署单元 | KEEP | 落 ADR-HY-007 部署单元，Deployment Unit ≠ Process | TD-09（进程/IPC） |
| `huayan_modbus_gateway`/`huayan_opcua_gateway` | M-ADAPTER（first-party product gateway） | KEEP | 依 ADR-HY-014 属产品适配/网关，不因非 Runtime 主进程直接 OUT_OF_SCOPE | TD-09 |
| `huayan_model_validator` | DEVELOPER/CLI TOOL（不映射产品模块） | TOOL | CMake 明确 CLI 工具 | — |
| `HuayanPrototypeReview` | PROTOTYPE/REVIEW TOOL（不映射产品模块） | TOOL | CMake 明确原型审核入口 | — |
| `modbus` | EXTERNAL（bundled libmodbus） | EXTERNAL | FetchContent 第三方，非 first-party 产品模块 | — |
| 其余 first-party 库/exe | 对应模块 | KEEP | 边界稳定，类型合理 | — |

### 8.1 13 个 hy-service-* 追踪（含 storage-history 修复）

| service | Primary Logical Module | Architecture Domain | Fact Ownership | Downstream role |
|---|---|---|---|---|
| hy-service-engineering-project | M-ENG-RELEASE | 工程与发布 | ProjectDocument/Revision | 工程模型服务 |
| hy-service-engineering-asset | M-ASSET-META | 资产与元数据 | Asset Definition/Package | 资产服务 |
| hy-service-engineering-package | M-ENG-RELEASE | 工程与发布 | RuntimePackage | 发布包服务 |
| hy-service-engineering-deployment | M-ENG-RELEASE | 工程与发布 | 部署编排 | 部署服务 |
| hy-service-engineering-release | M-ENG-RELEASE | 工程与发布 | Release Baseline | 发布服务 |
| hy-service-governance-version | M-ASSET-META | 资产与元数据 | Versioned Reference/兼容性 | 版本治理 |
| hy-service-runtime-engine | M-RUNTIME-EXEC | 运行执行 | 运行执行/业务逻辑生产执行 | 运行引擎 |
| hy-service-runtime-binding | M-RUNTIME-EXEC | 运行执行 | Runtime binding 求值 | 运行绑定 |
| hy-service-runtime-monitor | M-RUNTIME-EXEC | 运行执行 | 监测诊断 Runtime 投影 | 运行监测 |
| hy-service-adapter-modbus | M-ADAPTER | 适配器 | Modbus 连接事实 | Modbus 适配 |
| hy-service-adapter-mqtt | M-ADAPTER | 适配器 | MQTT 连接事实 | MQTT 适配 |
| hy-service-adapter-opcua | M-ADAPTER | 适配器 | OPC UA 连接事实 | OPC UA 适配 |
| **hy-service-storage-history** | **M-HISTORY** | **资产与元数据（独立 History 事实所有权）** | **长期 History / Audit 事实（不等于 Asset Metadata）** | **历史存储服务** |

```text
hy-service-* observed = 13
hy-service-* traced   = 13
hy-service-* untraced = 0
hy-service-storage-history trace = PASS（Primary=M-HISTORY，非 M-ASSET-META）
```

**最重要的 Existing → Target 差异**：
1. `HuayanShared` 混装 ProjectDocument/模型/UI 事实，须拆解——工程聚合事实回 M-ENG-RELEASE、模型语义回 M-MODEL、UI 收敛为 `hy_ui_common`，并冻结 Qt 边界（WBS-04 #1339）；
2. 资产与元数据内核事实主承载重定为 `hy-service-engineering-asset`/`hy-service-governance-version`，Storage/RustFS 降为 Secondary 基础设施（消除 storage-only 误映射）；`hy-service-storage-history` 归独立 M-HISTORY；
3. 网关二进制（modbus/opcua）重判为 first-party product adapter/gateway（M-ADAPTER），工具/原型/第三方（validator/prototype/modbus）单独分类，不再统一记 45。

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
Observed repository targets = 45
First-party product targets (P)      = 37
Developer/CLI tools (D)              = 1   (huayan_model_validator)
Prototype/review targets (R)         = 1   (HuayanPrototypeReview)
Bundled/third-party targets (X)      = 1   (modbus = FetchContent libmodbus)
Out-of-scope targets (O)             = 0   (网关二进制重判 first-party adapter)
Observed classification missing       = 0

Target logical modules (M)           = 16  (含 M-HISTORY)
Target baseline compilation units (K) = 15 (product 边界；另 TOOL=2 EXTERNAL=1 不计入基线)

ProjectDocument primary fact owner       = 1   (M-ENG-RELEASE)
Engineering fact ownership overlaps      = 0
Asset metadata primary fact owner        = 1   (M-ASSET-META: engineering-asset/governance-version)
Asset/metadata kernel storage-only mapping = 0

Architecture kernel coverage = 4 / 4

Capability engine lifecycle projection:
  Model engine                 = PASS
  Interface Configuration      = PASS
  Data & Binding               = PASS
  Business Logic               = PASS
  Monitoring & Diagnosis       = PASS
  Intelligent Assistance        = PASS
Runtime-only engine misclassification = 0
Capability engine fact ownership duplication = 0

hy-service-* observed = 13
hy-service-* traced   = 13
hy-service-* untraced = 0
hy-service-storage-history trace = PASS (M-HISTORY)

Target CU without primary module        = 0
Target CU with multiple primary module  = 0
Existing first-party product → Target untraced = 0

Existing dependency graph unsupported edges = 0  (每条边均有 CMake 证据)
Existing dependency graph missing edges   = 0  (已知 CMake 边均已入图)
Dependency arrow semantics documented    = PASS
Target dependency graph cycles           = 0

Qt policy prematurely frozen = 0
Process assumptions introduced  = 0
Microservice assumptions introduced = 0
Physical restructuring = 0
```

> 补充 Gate（第一阶段已隐含，本轮显式登记）：
> - ProjectDocument primary fact owner = 1、Engineering fact ownership overlaps = 0、Model semantic fact ownership overlaps = 0（M-MODEL 不拥有 ProjectDocument，M-ENG-RELEASE 唯一拥有）；
> - Asset metadata primary fact owner = 1、Asset/metadata kernel storage-only mapping = 0（资产事实主承载为 engineering-asset/governance-version，Storage/RustFS 仅 Secondary）。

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
