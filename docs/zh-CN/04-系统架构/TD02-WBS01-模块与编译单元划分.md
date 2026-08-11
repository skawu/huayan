---
doc_id: TD02-WBS01-MODULE-COMPILATION-UNITS
title: TD-02 WBS-01 模块与编译单元划分
locale: zh-CN
document_type: design-deliverable
source_role: canonical
normative_level: informational
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: version-bound
document_revision: "1.1"
product_baseline: V0.0.0.0
product_stage: V0.0
owner: architecture-owner
author: 架构负责人
reviewers:
  - project-owner
approver: 项目负责人
approved_on: 2026-08-11
effective_on: 2026-08-11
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
| TD02-WBS01-MODULE-COMPILATION-UNITS | 1.1 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-11 | 2026-08-11 |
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

范围：`src/`、`apps/`、`services/`、`sdk/`。排除 `tests/`、`build/`、`dependence/`、`cmake/`，排除第三方 bundled 库（`spdlog`、`paho-mqtt*`、`rapidjson`、`open62541`、`nlohmann_json` 仅作为 INTERFACE 依赖不产 target）。
类型推断：`HUAYAN_LIB_TYPE` 由 `BUILD_SHARED_LIBS` 决定，默认 SHARED；INTERFACE 固定；EXECUTABLE 固定。
依赖证据以实际 `target_link_libraries` 为准（不是目录猜测）。

**两套正交分类**（不得混在同一字段）：

- **Target Role**（唯一）：`PRODUCT` / `DEV_TOOL` / `PROTOTYPE_REVIEW` / `EXTERNAL_BUNDLED` / `OUT_OF_SCOPE`
- **Disposition**（唯一，独立）：`KEEP` / `ADAPT` / `LEGACY` / `TARGET_REPLACED` / `N/A`

机械证明：`P + D + R + X + O = Observed`；每行 Role 与 Disposition 均非空。

| # | Existing Target | Type | Current Parent | Target Role | Disposition | Current Dependency Evidence（CMake） |
|---|---|---|---|---|---|---|
| 1 | `hy_foundation` | INTERFACE | `src/foundation` | PRODUCT | KEEP | 无（仅 rapidjson 条件 INTERFACE） |
| 2 | `hy_domain` | INTERFACE | `src/domain` | PRODUCT | KEEP | `hy_foundation` |
| 3 | `hy_common` | INTERFACE | `src/platform/common` | PRODUCT | ADAPT | **无 link**（纯 header，过渡→`foundation`/`domain`） |
| 4 | `hy_infrastructure` | INTERFACE | `src/infrastructure` | PRODUCT | KEEP | `hy_foundation` |
| 5 | `hy_application` | INTERFACE | `src/application` | PRODUCT | KEEP | `hy_domain` |
| 6 | `hy_runtime_core` | INTERFACE | `src/runtime` | PRODUCT | KEEP | `hy_application`、`hy_infrastructure`、`hy_protocols` |
| 7 | `hy_protocols` | INTERFACE | `src/protocols` | PRODUCT | KEEP | `hy_domain`、`hy_foundation` |
| 8 | `hy_storage_core` | INTERFACE | `src/storage` | PRODUCT | KEEP | `hy_domain`、`hy_foundation`、`hy_infrastructure` |
| 9 | `hy_gateway_core` | INTERFACE | `src/gateways` | PRODUCT | KEEP | `hy_application`、`hy_protocols` |
| 10 | `hy_messaging` | Shared | `src/messaging` | PRODUCT | KEEP | `hy_common` |
| 11 | `hy_adapters` | Shared | `src/adapters` | PRODUCT | KEEP | `hy_messaging` |
| 12 | `hy_tags` | Shared | `src/tags` | PRODUCT | KEEP | `hy_common`、`hy_messaging` |
| 13 | `hy_binding` | Shared | `src/binding` | PRODUCT | KEEP | `hy_common`、`hy_project_model`、`hy_tags` |
| 14 | `hy_project_model` | Shared | `src/model/project-model` | PRODUCT | ADAPT | `hy_common`（过渡→`domain`/`application`） |
| 15 | `huayan_iec61499_model` | Shared | `src/iec61499` | PRODUCT | KEEP | `HuayanShared`；`Qt6::Core` |
| 16 | `HuayanShared` | Shared | `src/common` | PRODUCT | ADAPT | `HuayanI18n`；`Qt6::Core`；spdlog（工程/发布/UI 混装，需 TD-19 拆解） |
| 17 | `HuayanI18n` | Shared | `apps/common/i18n` | PRODUCT | KEEP | `Qt6::Core` |
| 18 | `HuayanUiBridge` | Shared | `src/uibridge` | PRODUCT | KEEP | `HuayanShared`、`HuayanI18n`；Qt GUI/Quick |
| 19 | `huayan_rustfs_interface` | Shared | `src/storage/rustfs` | PRODUCT | KEEP | `Qt6::Core`（Storage 基础设施，非资产事实拥有者） |
| 20 | `hy_gateway` | Shared | `src/gateways` | PRODUCT | KEEP | `hy_common`、`hy_messaging` |
| 21 | `huayan_modbus_gateway` | EXECUTABLE | `src/gateways/modbus` | PRODUCT | KEEP | `modbus`（第三方）、paho |
| 22 | `huayan_opcua_gateway` | EXECUTABLE | `src/gateways/opcua` | PRODUCT | KEEP | 第三方 opcua 栈 |
| 23 | `HuayanDesigner` | EXECUTABLE | `apps/designer` | PRODUCT | KEEP | `HuayanShared`、`huayan_iec61499_model`；Qt |
| 24 | `HuayanRuntime` | EXECUTABLE | `apps/runtime` | PRODUCT | KEEP | `HuayanShared`、`huayan_iec61499_model`、`hy_common`、`hy_project_model`、`hy_messaging`、`hy_adapters`、`hy_tags`、`hy_binding`；Qt/Sql |
| 25 | `huayan-sdk` | INTERFACE | `sdk/cpp` | PRODUCT | KEEP | nlohmann_json（第三方 INTERFACE） |
| 26 | `hy-service-engineering-project` | EXECUTABLE | `services/...engineering-project` | PRODUCT | KEEP | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` |
| 27 | `hy-service-engineering-asset` | EXECUTABLE | `services/...engineering-asset` | PRODUCT | KEEP | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` |
| 28 | `hy-service-engineering-package` | EXECUTABLE | `services/...engineering-package` | PRODUCT | KEEP | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` |
| 29 | `hy-service-engineering-deployment` | EXECUTABLE | `services/...engineering-deployment` | PRODUCT | KEEP | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` |
| 30 | `hy-service-engineering-release` | EXECUTABLE | `services/...engineering-release` | PRODUCT | KEEP | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` |
| 31 | `hy-service-governance-version` | EXECUTABLE | `services/...governance-version` | PRODUCT | KEEP | `hy_application`、`hy_domain`、`hy_infrastructure`、`hy_foundation` |
| 32 | `hy-service-runtime-engine` | EXECUTABLE | `services/...runtime-engine` | PRODUCT | KEEP | `hy_foundation` |
| 33 | `hy-service-runtime-binding` | EXECUTABLE | `services/...runtime-binding` | PRODUCT | KEEP | `hy_foundation` |
| 34 | `hy-service-runtime-monitor` | EXECUTABLE | `services/...runtime-monitor` | PRODUCT | KEEP | `hy_foundation` |
| 35 | `hy-service-adapter-modbus` | EXECUTABLE | `services/...adapter-modbus` | PRODUCT | KEEP | `hy_foundation` |
| 36 | `hy-service-adapter-mqtt` | EXECUTABLE | `services/...adapter-mqtt` | PRODUCT | KEEP | paho、`hy_foundation` |
| 37 | `hy-service-adapter-opcua` | EXECUTABLE | `services/...adapter-opcua` | PRODUCT | KEEP | opcua、`hy_foundation` |
| 38 | `hy-service-storage-history` | EXECUTABLE | `services/...storage-history` | PRODUCT | KEEP | `hy_foundation` |
| 39 | `huayan_model_validator` | EXECUTABLE | `src/iec61499` | DEV_TOOL | N/A | `huayan_iec61499_model` |
| 40 | `HuayanPrototypeReview` | EXECUTABLE | `apps/designer` | PROTOTYPE_REVIEW | N/A | Qt（仅 UI） |
| 41 | `modbus` | Shared | `src/gateways/modbus` | EXTERNAL_BUNDLED | N/A | 无 first-party（FetchContent libmodbus） |

> 说明：`modbus` 为 FetchContent 拉取的第三方 bundled 库（X 类），不是 first-party 产品 target；网关二进制（`huayan_modbus_gateway`/`huayan_opcua_gateway`）属 first-party product adapter/gateway（P 类，M-ADAPTER 承载），不计入 OUT_OF_SCOPE。

**基数统计（机械拆分，由表格逐行数出，不是预设）**：

```text
Inventory row count (N) = 41   (行 1-41 逐行机械计数)

  First-party product targets (P)        = 38   (行 1-38 均为 PRODUCT)
  Developer/CLI tools (D)               = 1    (行 39 huayan_model_validator)
  Prototype/review targets (R)          = 1    (行 40 HuayanPrototypeReview)
  Bundled/third-party targets (X)       = 1    (行 41 modbus = FetchContent libmodbus)
  Out-of-scope targets (O)              = 0
  P + D + R + X + O = 38 + 1 + 1 + 1 + 0 = 41 = N  : PASS

Role classification missing      = 0   (41/41 均有唯一 Role)
Disposition missing              = 0   (41/41 均有唯一 Disposition)
```

> 注（排除项，不计入 N）：`tests/`、`build/`、`dependence/`、`cmake/` 下所有 target（含 `HuayanDesignerStateMatrix`、`HuayanDesignerModuleCheck`、`HuayanDesignerStateMatrixEvidence`、`HuayanDesignerShellContract`、`HuayanDesignerShellEvidence`、`huayan-sdk-test`、`example-basic-read`、`example-write-control`、各 `test_*`、`huayan_benchmark`、`RUSTFS_INTERFACE_TEST` 等）按本 WBS 范围定义排除，不得同时出现在 Observed 分母中。
> `services/realtime`、`services/project-mgmt` 在根 CMakeLists 被引用但磁盘不存在，无 target，不计入。
> `huayan_model_validator` 是 CLI 工具（D 类），`HuayanPrototypeReview` 是原型审核入口（R 类），均不映射为产品逻辑模块。

---

## 三、Target Module Catalog（目标逻辑模块目录）

自顶向下由 Authority 推导。每个模块仅一个 Primary Architecture Domain。架构内核严格只有 ADR-HY-013 的四类；任何逻辑模块不得成为第五内核。

| Module ID | Canonical Name | Architecture Domain | Product Form | Boundary Summary | Source Authority |
|---|---|---|---|---|---|
| M-CORE-FOUND | 基础公共核心 | Shared Core | SDK/Core | 基础类型、错误、时钟、容器、契约原语；不依赖任何领域/UI | ADR-HY-006 |
| M-CORE-DOMAIN | 领域契约核心 | Shared Core | Core | 模型/工程/运行领域接口与值类型；依赖 FOUND | ADR-HY-013 |
| M-MODEL | 统一模型与语义内核 | Kernel: 统一模型与语义 | Core | **仅**负责模型语义/定义/类型-对象-应用语义规则/语义不变量/模型版本化投影/事实所有权判定规则；**不拥有** ProjectDocument 工程聚合与修订生命周期 | ADR-HY-013, ADR-HY-014(模型引擎) |
| M-ENG-RELEASE | 工程与发布内核 | Kernel: 工程与发布 | Core | **唯一拥有**工程聚合/ProjectDocument/Project Revision/Effective Engineering Baseline/Release Candidate/Release Baseline/RuntimeSnapshot/RuntimePackage/工程与发布版本生命周期 | ADR-HY-013 |
| M-RUNTIME-EXEC | 运行执行内核 | Kernel: 运行执行 | Core | 运行实例、规则、动作、绑定求值、监测闭环（仅生产运行责任，不拥有工程/资产事实） | ADR-HY-013, ADR-HY-014(数据与绑定/业务逻辑/监测诊断) |
| M-ASSET-META | 资产与元数据内核 | Kernel: 资产与元数据 | Core | **唯一拥有**资产定义/资产包/版本化引用/来源与出处/完整性/兼容性/许可证事实；承载 engineering-asset / governance-version 服务 | ADR-HY-013 |
| M-PLATFORM-COMMON | 平台公共能力 | Platform | Core | 平台无关公共工具（消息、标签、协议契约）；存储仅作基础设施 | ADR-HY-006, ADR-HY-014(数据与绑定) |
| M-PLATFORM-INFRA | 基础设施边界 | Platform Service | Core | IO、调度、时间、日志、持久化抽象（`hy_infrastructure` 契约 + `hy_storage_core`/`huayan_rustfs_interface` 持久化基础设施） | ADR-HY-006, ADR-HY-007 |
| M-ADAPTER | 适配器抽象 | Adapter | Adapter | 协议/设备适配端口与映射抽象；含 modbus/opcua/mqtt 网关二进制承载 | ADR-HY-014(数据与绑定) |
| M-UI-DESIGNER | Designer 应用外壳与编辑模块 | Designer | App | Designer 应用壳、编辑/组态 UI、领域编辑模块 | HY-OD-002 |
| M-UI-RUNTIME | Runtime UI | Runtime | App | Runtime 运行界面与可视化（承载于 `HuayanRuntime`/`HuayanUiBridge`，非独立 target） | HY-OD-002 |
| M-DESIGNER-SHELL | Designer 可执行壳 | Designer | App(exe) | 进程级壳，组装 Designer 模块 | HY-OD-002 |
| M-RUNTIME-SHELL | Runtime 可执行壳 | Runtime | App(exe) | 进程级壳，组装 Runtime 模块 | HY-OD-002 |
| M-SDK | 扩展 SDK | SDK | SDK | 扩展开发公开头/接口；不拥有核心事实 | ADR-HY-014(智能辅助/扩展) |
| M-EXT-AI | 智能辅助引擎承载 | Platform(扩展) | Core | 智能辅助能力接口与编排（不拥有业务事实） | ADR-HY-014(智能辅助) |
| M-HISTORY | 长期历史事实模块 | Storage/History capability domain | Core | **独立拥有**长期 History 事实（不属 Asset Metadata）；承载 `hy-service-storage-history`；Storage/RustFS 仅基础设施。**不是第五架构内核** | ADR-HY-014（长期 History 独立事实所有权） |
| M-AUDIT | 审计事实模块 | Runtime Data / Platform Service | Core | **独立拥有**责任/审计事实（不属 History、不属 Asset Metadata）；当前代码位于 `HuayanShared`/`HuayanRuntime` audit 实现，事实所有权独立 | ADR-HY-014（审计独立保存责任/审计事实） |

> **ProjectDocument 事实所有权唯一**：Model semantic facts owner = M-MODEL；Engineering aggregate / ProjectDocument lifecycle owner = **M-ENG-RELEASE**；不得再写两个模块共同拥有"单一工程事实源"。`hy_project_model`（现有 CU）可由多模块消费，但 Primary Ownership 唯一归 M-ENG-RELEASE。
> `HuayanShared` 当前混装 projectdocument/projectmodel/.../audit，属 ADAPT/transitional，未来拆解（TD-19）后工程聚合事实归 M-ENG-RELEASE、模型语义归 M-MODEL、audit 归 M-AUDIT、UI 收敛为 `hy_ui_common`。
> 资产与元数据内核 M-ASSET-META 通过 `hy-service-engineering-asset` / `hy-service-governance-version` 承载；Storage / RustFS（`hy_storage_core`/`huayan_rustfs_interface`）仅回答"怎么持久化"，其 Primary 归 M-PLATFORM-INFRA，M-ASSET-META / M-HISTORY / M-AUDIT 仅作 Secondary Consumer。
> M-HISTORY 与 M-AUDIT 均为独立事实域/逻辑模块，但**绝不是第五架构内核**，不得并入资产与元数据内核。History 与 Audit 事实所有权互相独立、overlap=0。
> 本表不展开 Service/Manager/Repository 内部职责（留给 WBS-03）。
>
> **Target logical modules count (M) = 17**（含 M-HISTORY、M-AUDIT；四类内核模块仅 4 个，其余为 Platform/Adapter/Designer/Runtime/SDK 等非内核域）。

---

## 四、Module → Compilation Unit Matrix

### 4.0 Target Compilation Unit Ledger（一 target 一行，机器基线）

`Compilation Unit = CMake target`。每个 Observed / Proposed target **独立一行**，不得用 `×N`、`+`、`/` 聚合。Status 取值：`EXISTING_KEEP` / `EXISTING_ADAPT` / `TARGET_CANDIDATE` / `TOOL` / `PROTOTYPE` / `EXTERNAL` / `LEGACY`。
`Process Meaning` 仅允许：Not implied / Existing executable / Deferred to TD-09。

| Target CU ID | Proposed Target Name | Target Type | Status | Primary Logical Module | Hosted/Secondary Module | Current Existing Target | Proposed Directory | Process Meaning |
|---|---|---|---|---|---|---|---|---|
| TCU-FOUND | `hy_foundation` | INTERFACE | EXISTING_KEEP | M-CORE-FOUND | — | `hy_foundation` | `src/foundation` | Not implied |
| TCU-DOMAIN | `hy_domain` | INTERFACE | EXISTING_KEEP | M-CORE-DOMAIN | M-PLATFORM-COMMON(过渡) | `hy_domain` | `src/domain` | Not implied |
| TCU-COMMON | `hy_common` | INTERFACE | EXISTING_ADAPT | M-PLATFORM-COMMON | — | `hy_common` | `src/platform/common` | Not implied |
| TCU-INFRA | `hy_infrastructure` | INTERFACE | EXISTING_KEEP | M-PLATFORM-INFRA | M-ASSET-META/M-HISTORY/M-AUDIT(Secondary) | `hy_infrastructure` | `src/infrastructure` | Not implied |
| TCU-APP | `hy_application` | INTERFACE | EXISTING_KEEP | M-ENG-RELEASE | M-CORE-DOMAIN/M-RUNTIME-EXEC(消费) | `hy_application` | `src/application` | Not implied |
| TCU-RUNTIME-CORE | `hy_runtime_core` | INTERFACE | EXISTING_KEEP | M-RUNTIME-EXEC | — | `hy_runtime_core` | `src/runtime` | Not implied |
| TCU-PROTOCOLS | `hy_protocols` | INTERFACE | EXISTING_KEEP | M-PLATFORM-COMMON | — | `hy_protocols` | `src/protocols` | Not implied |
| TCU-STORAGE-CORE | `hy_storage_core` | INTERFACE | EXISTING_KEEP | M-PLATFORM-INFRA | M-ASSET-META/M-HISTORY/M-AUDIT(Secondary) | `hy_storage_core` | `src/storage` | Not implied |
| TCU-GATEWAY-CORE | `hy_gateway_core` | INTERFACE | EXISTING_KEEP | M-ADAPTER | — | `hy_gateway_core` | `src/gateways` | Not implied |
| TCU-MESSAGING | `hy_messaging` | SHARED | EXISTING_KEEP | M-PLATFORM-COMMON | — | `hy_messaging` | `src/messaging` | Not implied |
| TCU-ADAPTERS | `hy_adapters` | SHARED | EXISTING_KEEP | M-ADAPTER | — | `hy_adapters` | `src/adapters` | Not implied |
| TCU-TAGS | `hy_tags` | SHARED | EXISTING_KEEP | M-RUNTIME-EXEC | M-PLATFORM-COMMON(消费) | `hy_tags` | `src/tags` | Not implied |
| TCU-BINDING | `hy_binding` | SHARED | EXISTING_KEEP | M-RUNTIME-EXEC | — | `hy_binding` | `src/binding` | Not implied |
| TCU-PROJECT-MODEL | `hy_project_model` | SHARED | EXISTING_ADAPT | M-ENG-RELEASE | M-MODEL(消费) | `hy_project_model` | `src/model/project-model` | Not implied |
| TCU-IEC61499-MODEL | `huayan_iec61499_model` | SHARED | EXISTING_KEEP | M-MODEL | — | `huayan_iec61499_model` | `src/iec61499` | Not implied |
| TCU-SHARED | `HuayanShared` | SHARED | EXISTING_ADAPT | M-UI-DESIGNER | M-ENG-RELEASE/M-MODEL/M-AUDIT(过渡混装) | `HuayanShared` | `src/common` | Not implied |
| TCU-I18N | `HuayanI18n` | SHARED | EXISTING_KEEP | M-UI-DESIGNER | — | `HuayanI18n` | `apps/common/i18n` | Not implied |
| TCU-UIBRIDGE | `HuayanUiBridge` | SHARED | EXISTING_KEEP | M-UI-DESIGNER | M-UI-RUNTIME(承载) | `HuayanUiBridge` | `src/uibridge` | Not implied |
| TCU-RUSTFS | `huayan_rustfs_interface` | SHARED | EXISTING_KEEP | M-PLATFORM-INFRA | M-ASSET-META/M-HISTORY/M-AUDIT(Secondary) | `huayan_rustfs_interface` | `src/storage/rustfs` | Not implied |
| TCU-GATEWAY | `hy_gateway` | SHARED | EXISTING_KEEP | M-ADAPTER | — | `hy_gateway` | `src/gateways` | Not implied |
| TCU-MODBUS-GW | `huayan_modbus_gateway` | EXECUTABLE | EXISTING_KEEP | M-ADAPTER | — | `huayan_modbus_gateway` | `src/gateways/modbus` | Existing executable |
| TCU-OPCUA-GW | `huayan_opcua_gateway` | EXECUTABLE | EXISTING_KEEP | M-ADAPTER | — | `huayan_opcua_gateway` | `src/gateways/opcua` | Existing executable |
| TCU-DESIGNER | `HuayanDesigner` | EXECUTABLE | EXISTING_KEEP | M-DESIGNER-SHELL | M-UI-DESIGNER | `HuayanDesigner` | `apps/designer` | Existing executable |
| TCU-RUNTIME-SHELL | `HuayanRuntime` | EXECUTABLE | EXISTING_KEEP | M-RUNTIME-SHELL | M-UI-RUNTIME/M-AUDIT(承载) | `HuayanRuntime` | `apps/runtime` | Existing executable |
| TCU-SDK | `huayan-sdk` | INTERFACE | EXISTING_KEEP | M-SDK | — | `huayan-sdk` | `sdk/cpp` | Not implied |
| TCU-SVC-ENG-PROJECT | `hy-service-engineering-project` | EXECUTABLE | EXISTING_KEEP | M-ENG-RELEASE | — | `hy-service-engineering-project` | `services/...engineering-project` | Existing executable |
| TCU-SVC-ENG-ASSET | `hy-service-engineering-asset` | EXECUTABLE | EXISTING_KEEP | M-ASSET-META | — | `hy-service-engineering-asset` | `services/...engineering-asset` | Existing executable |
| TCU-SVC-ENG-PACKAGE | `hy-service-engineering-package` | EXECUTABLE | EXISTING_KEEP | M-ENG-RELEASE | — | `hy-service-engineering-package` | `services/...engineering-package` | Existing executable |
| TCU-SVC-ENG-DEPLOY | `hy-service-engineering-deployment` | EXECUTABLE | EXISTING_KEEP | M-ENG-RELEASE | — | `hy-service-engineering-deployment` | `services/...engineering-deployment` | Existing executable |
| TCU-SVC-ENG-RELEASE | `hy-service-engineering-release` | EXECUTABLE | EXISTING_KEEP | M-ENG-RELEASE | — | `hy-service-engineering-release` | `services/...engineering-release` | Existing executable |
| TCU-SVC-GOV-VERSION | `hy-service-governance-version` | EXECUTABLE | EXISTING_KEEP | M-ASSET-META | — | `hy-service-governance-version` | `services/...governance-version` | Existing executable |
| TCU-SVC-RT-ENGINE | `hy-service-runtime-engine` | EXECUTABLE | EXISTING_KEEP | M-RUNTIME-EXEC | — | `hy-service-runtime-engine` | `services/...runtime-engine` | Existing executable |
| TCU-SVC-RT-BINDING | `hy-service-runtime-binding` | EXECUTABLE | EXISTING_KEEP | M-RUNTIME-EXEC | — | `hy-service-runtime-binding` | `services/...runtime-binding` | Existing executable |
| TCU-SVC-RT-MONITOR | `hy-service-runtime-monitor` | EXECUTABLE | EXISTING_KEEP | M-RUNTIME-EXEC | — | `hy-service-runtime-monitor` | `services/...runtime-monitor` | Existing executable |
| TCU-SVC-ADP-MODBUS | `hy-service-adapter-modbus` | EXECUTABLE | EXISTING_KEEP | M-ADAPTER | — | `hy-service-adapter-modbus` | `services/...adapter-modbus` | Existing executable |
| TCU-SVC-ADP-MQTT | `hy-service-adapter-mqtt` | EXECUTABLE | EXISTING_KEEP | M-ADAPTER | — | `hy-service-adapter-mqtt` | `services/...adapter-mqtt` | Existing executable |
| TCU-SVC-ADP-OPCUA | `hy-service-adapter-opcua` | EXECUTABLE | EXISTING_KEEP | M-ADAPTER | — | `hy-service-adapter-opcua` | `services/...adapter-opcua` | Existing executable |
| TCU-SVC-STORE-HISTORY | `hy-service-storage-history` | EXECUTABLE | EXISTING_KEEP | M-HISTORY | — | `hy-service-storage-history` | `services/...storage-history` | Existing executable |
| TCU-MODEL-VALIDATOR | `huayan_model_validator` | EXECUTABLE | TOOL | （工具，不属产品模块） | — | `huayan_model_validator` | `src/iec61499` | Existing executable |
| TCU-PROTOTYPE | `HuayanPrototypeReview` | EXECUTABLE | PROTOTYPE | （原型，不属产品模块） | — | `HuayanPrototypeReview` | `apps/designer` | Existing executable |
| TCU-MODBUS-EXT | `modbus` | SHARED | EXTERNAL | （bundled 第三方） | gateway | `modbus` | `src/gateways/modbus` | Not implied |

**Target CU Ledger 行数 = 41**（38 PRODUCT + 1 TOOL + 1 PROTOTYPE + 1 EXTERNAL；无 cross-check、无 audit candidate 行）。
**Target product compilation units (K) = 38**（38 个现有 first-party product target 各自 1:1 对应一个 Target CU；TOOL/PROTOTYPE/EXTERNAL 不计入 K）。

> 说明：M-HISTORY 的 Primary CU 是现有 `hy-service-storage-history`（EXISTING_KEEP），不新增候选 target。M-AUDIT 当前无独立 CMake target，事实所有权独立，其编译投影承载于现有 `TCU-SHARED`(HuayanShared 过渡 audit 实现) 与 `TCU-RUNTIME-SHELL`(HuayanRuntime 运行期 audit 投影)；本 WBS 不冻结 `hy-service-audit` 独立 target / 第 14 个部署单元（需未来证据 + ADR，ADR-HY-007 仅 13 个部署单元）。
> `modbus` 归入 EXTERNAL（第三方 bundled），不计入 K。
> 工具/原型不映射产品逻辑模块，仅占位一行。

### 4.1 Compilation Unit Group View（仅阅读/导航，不参与 K、不参与依赖/Qt 边界真实节点）

| Group | Member Target CUs | Architecture Purpose |
|---|---|---|
| Engineering Group | TCU-APP、TCU-PROJECT-MODEL、TCU-SVC-ENG-PROJECT、TCU-SVC-ENG-ASSET、TCU-SVC-ENG-PACKAGE、TCU-SVC-ENG-DEPLOY、TCU-SVC-ENG-RELEASE、TCU-SVC-GOV-VERSION | 工程与发布事实聚合 / 资产与版本治理 |
| Runtime Group | TCU-RUNTIME-CORE、TCU-BINDING、TCU-TAGS、TCU-SVC-RT-ENGINE、TCU-SVC-RT-BINDING、TCU-SVC-RT-MONITOR、TCU-RUNTIME-SHELL | 运行执行、绑定/标签、监测诊断 |
| Adapter Group | TCU-ADAPTERS、TCU-GATEWAY、TCU-GATEWAY-CORE、TCU-MODBUS-GW、TCU-OPCUA-GW、TCU-SVC-ADP-MODBUS、TCU-SVC-ADP-MQTT、TCU-SVC-ADP-OPCUA | 协议/设备适配 |
| Storage/History Group | TCU-STORAGE-CORE、TCU-RUSTFS、TCU-SVC-STORE-HISTORY | 持久化基础设施 + History 事实（Audit 投影见 TCU-SHARED/TCU-RUNTIME-SHELL） |
| UI Group | TCU-SHARED、TCU-I18N、TCU-UIBRIDGE、TCU-DESIGNER、M-UI-RUNTIME(承载于 TCU-RUNTIME-SHELL/TCU-UIBRIDGE) | Designer/Runtime 界面与桥接 |
| Platform Group | TCU-FOUND、TCU-DOMAIN、TCU-COMMON、TCU-INFRA、TCU-PROTOCOLS、TCU-MESSAGING | 基础/平台公共/基础设施契约 |

> **Group ≠ Compilation Unit ≠ CMake Target**。Group 仅用于阅读；不得作为依赖检查或 Qt 边界检查的真实节点。

### 4.2 Module → CU Projection Matrix（每个逻辑模块至少一行投影）

| Module ID | Hosted/Primary Target CU(s) | Projection |
|---|---|---|
| M-CORE-FOUND | TCU-FOUND | ✓ |
| M-CORE-DOMAIN | TCU-DOMAIN | ✓ |
| M-MODEL | TCU-IEC61499-MODEL | ✓ |
| M-ENG-RELEASE | TCU-APP、TCU-PROJECT-MODEL、TCU-SVC-ENG-PROJECT、TCU-SVC-ENG-PACKAGE、TCU-SVC-ENG-DEPLOY、TCU-SVC-ENG-RELEASE | ✓ |
| M-RUNTIME-EXEC | TCU-RUNTIME-CORE、TCU-BINDING、TCU-TAGS、TCU-SVC-RT-ENGINE、TCU-SVC-RT-BINDING、TCU-SVC-RT-MONITOR、TCU-RUNTIME-SHELL | ✓ |
| M-ASSET-META | TCU-SVC-ENG-ASSET、TCU-SVC-GOV-VERSION | ✓ |
| M-PLATFORM-COMMON | TCU-COMMON、TCU-MESSAGING、TCU-PROTOCOLS | ✓ |
| M-PLATFORM-INFRA | TCU-INFRA、TCU-STORAGE-CORE、TCU-RUSTFS | ✓ |
| M-ADAPTER | TCU-ADAPTERS、TCU-GATEWAY、TCU-GATEWAY-CORE、TCU-MODBUS-GW、TCU-OPCUA-GW、TCU-SVC-ADP-MODBUS、TCU-SVC-ADP-MQTT、TCU-SVC-ADP-OPCUA | ✓ |
| M-UI-DESIGNER | TCU-SHARED、TCU-I18N、TCU-UIBRIDGE、TCU-DESIGNER | ✓ |
| M-UI-RUNTIME | TCU-RUNTIME-SHELL（Hosted/Secondary）、TCU-UIBRIDGE（承载 ActionExecutor/FlowRuntime） | ✓（承载于现有 target，不要求独立 target） |
| M-DESIGNER-SHELL | TCU-DESIGNER | ✓ |
| M-RUNTIME-SHELL | TCU-RUNTIME-SHELL | ✓ |
| M-SDK | TCU-SDK | ✓ |
| M-EXT-AI | TCU-APP（接口扩展位，独立 target 待 WBS-03） | ✓ |
| M-HISTORY | TCU-SVC-STORE-HISTORY | ✓ |
| M-AUDIT | TCU-SHARED（Hosted / transitional audit 实现）、TCU-RUNTIME-SHELL（Hosted / runtime audit 投影） | ✓（无独立 CU，事实所有权独立；Dedicated CU 不在 WBS-01 冻结） |

> **Target logical modules without compilation projection = 0**（17/17 均有投影）。
> M-UI-RUNTIME 不要求新建库；承载于 `HuayanRuntime`（Hosted/Secondary Module）与 `HuayanUiBridge` 即满足投影。
> 编译边界足够稳定、依赖可治理；**不得为形式强行"一模块一个库"**：契约以 INTERFACE 承载，共享实现以少量 Shared 承载。
> 工具类（`huayan_model_validator`）与原型（`HuayanPrototypeReview`）不映射为产品逻辑模块（分别为 TOOL / PROTOTYPE），见第二章分类。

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

### 4.3 Existing → Target 一一追踪（机器可检验）

| Existing Target | Target Role | Disposition | Target CU | Primary Logical Module | Mapping Type |
|---|---|---|---|---|---|
| `hy_foundation` | PRODUCT | KEEP | TCU-FOUND | M-CORE-FOUND | 1:1 KEEP |
| `hy_domain` | PRODUCT | KEEP | TCU-DOMAIN | M-CORE-DOMAIN | 1:1 KEEP |
| `hy_common` | PRODUCT | ADAPT | TCU-COMMON | M-PLATFORM-COMMON | 1:1 ADAPT |
| `hy_infrastructure` | PRODUCT | KEEP | TCU-INFRA | M-PLATFORM-INFRA | 1:1 KEEP |
| `hy_application` | PRODUCT | KEEP | TCU-APP | M-ENG-RELEASE | 1:1 KEEP |
| `hy_runtime_core` | PRODUCT | KEEP | TCU-RUNTIME-CORE | M-RUNTIME-EXEC | 1:1 KEEP |
| `hy_protocols` | PRODUCT | KEEP | TCU-PROTOCOLS | M-PLATFORM-COMMON | 1:1 KEEP |
| `hy_storage_core` | PRODUCT | KEEP | TCU-STORAGE-CORE | M-PLATFORM-INFRA | 1:1 KEEP |
| `hy_gateway_core` | PRODUCT | KEEP | TCU-GATEWAY-CORE | M-ADAPTER | 1:1 KEEP |
| `hy_messaging` | PRODUCT | KEEP | TCU-MESSAGING | M-PLATFORM-COMMON | 1:1 KEEP |
| `hy_adapters` | PRODUCT | KEEP | TCU-ADAPTERS | M-ADAPTER | 1:1 KEEP |
| `hy_tags` | PRODUCT | KEEP | TCU-TAGS | M-RUNTIME-EXEC | 1:1 KEEP |
| `hy_binding` | PRODUCT | KEEP | TCU-BINDING | M-RUNTIME-EXEC | 1:1 KEEP |
| `hy_project_model` | PRODUCT | ADAPT | TCU-PROJECT-MODEL | M-ENG-RELEASE | 1:1 ADAPT |
| `huayan_iec61499_model` | PRODUCT | KEEP | TCU-IEC61499-MODEL | M-MODEL | 1:1 KEEP |
| `HuayanShared` | PRODUCT | ADAPT | TCU-SHARED | M-UI-DESIGNER | 1:1 ADAPT |
| `HuayanI18n` | PRODUCT | KEEP | TCU-I18N | M-UI-DESIGNER | 1:1 KEEP |
| `HuayanUiBridge` | PRODUCT | KEEP | TCU-UIBRIDGE | M-UI-DESIGNER | 1:1 KEEP |
| `huayan_rustfs_interface` | PRODUCT | KEEP | TCU-RUSTFS | M-PLATFORM-INFRA | 1:1 KEEP |
| `hy_gateway` | PRODUCT | KEEP | TCU-GATEWAY | M-ADAPTER | 1:1 KEEP |
| `huayan_modbus_gateway` | PRODUCT | KEEP | TCU-MODBUS-GW | M-ADAPTER | 1:1 KEEP |
| `huayan_opcua_gateway` | PRODUCT | KEEP | TCU-OPCUA-GW | M-ADAPTER | 1:1 KEEP |
| `HuayanDesigner` | PRODUCT | KEEP | TCU-DESIGNER | M-DESIGNER-SHELL | 1:1 KEEP |
| `HuayanRuntime` | PRODUCT | KEEP | TCU-RUNTIME-SHELL | M-RUNTIME-SHELL | 1:1 KEEP |
| `huayan-sdk` | PRODUCT | KEEP | TCU-SDK | M-SDK | 1:1 KEEP |
| `hy-service-engineering-project` | PRODUCT | KEEP | TCU-SVC-ENG-PROJECT | M-ENG-RELEASE | 1:1 KEEP |
| `hy-service-engineering-asset` | PRODUCT | KEEP | TCU-SVC-ENG-ASSET | M-ASSET-META | 1:1 KEEP |
| `hy-service-engineering-package` | PRODUCT | KEEP | TCU-SVC-ENG-PACKAGE | M-ENG-RELEASE | 1:1 KEEP |
| `hy-service-engineering-deployment` | PRODUCT | KEEP | TCU-SVC-ENG-DEPLOY | M-ENG-RELEASE | 1:1 KEEP |
| `hy-service-engineering-release` | PRODUCT | KEEP | TCU-SVC-ENG-RELEASE | M-ENG-RELEASE | 1:1 KEEP |
| `hy-service-governance-version` | PRODUCT | KEEP | TCU-SVC-GOV-VERSION | M-ASSET-META | 1:1 KEEP |
| `hy-service-runtime-engine` | PRODUCT | KEEP | TCU-SVC-RT-ENGINE | M-RUNTIME-EXEC | 1:1 KEEP |
| `hy-service-runtime-binding` | PRODUCT | KEEP | TCU-SVC-RT-BINDING | M-RUNTIME-EXEC | 1:1 KEEP |
| `hy-service-runtime-monitor` | PRODUCT | KEEP | TCU-SVC-RT-MONITOR | M-RUNTIME-EXEC | 1:1 KEEP |
| `hy-service-adapter-modbus` | PRODUCT | KEEP | TCU-SVC-ADP-MODBUS | M-ADAPTER | 1:1 KEEP |
| `hy-service-adapter-mqtt` | PRODUCT | KEEP | TCU-SVC-ADP-MQTT | M-ADAPTER | 1:1 KEEP |
| `hy-service-adapter-opcua` | PRODUCT | KEEP | TCU-SVC-ADP-OPCUA | M-ADAPTER | 1:1 KEEP |
| `hy-service-storage-history` | PRODUCT | KEEP | TCU-SVC-STORE-HISTORY | M-HISTORY | 1:1 KEEP |
| `huayan_model_validator` | DEV_TOOL | N/A | TCU-MODEL-VALIDATOR | （工具） | TOOL |
| `HuayanPrototypeReview` | PROTOTYPE_REVIEW | N/A | TCU-PROTOTYPE | （原型） | PROTOTYPE |
| `modbus` | EXTERNAL_BUNDLED | N/A | TCU-MODBUS-EXT | （第三方） | EXTERNAL |

机械 Gate：

```text
Observed target without Role       = 0   (41/41 均有 Role)
Observed target without Disposition = 0  (41/41 均有 Disposition)
First-party Product target without Target mapping = 0  (38/38 均映射)
Existing Product target duplicate primary mapping = 0  (每个 product target 唯一 Primary)
```

---

## 六、Compilation Unit View

> **Visualization Graph ≠ Exact Direct Dependency Ledger**：下图 Mermaid 为按 service group 的**聚合阅读图**（含 `svc x6` / `svc x7` 聚合节点），**不得**用于机械 Gate。逐边账（一条 direct dependency 一行）见 §六 Scope 分层 Exact Direct Dependency Ledger（6.1–6.5）；所有机械 Gate 仅使用 Exact Ledger。

**箭头语义**：本图采用 **CMake Ledger 记账方向** `Provider --> Consumer`，即 `A --> B` 表示 B 的 `target_link_libraries` 含 A，其 **Logical Dependency 陈述**为「B depends on A」。两种表述指同一事实，术语固定定义见 §十 开头「Edge 方向术语」，本文不使用含义不明的「实际方向」表述。下图**每一条边均来自实际 CMake `target_link_libraries` / INTERFACE 依赖**，以 CMake 为准。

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
  MODEL_LIB --> VALIDATOR[huayan_model_validator DEV_TOOL]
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
  APP --> ENGSVC[engineering svc x6 project/package/deploy/release + asset + gov-version]
  DOMAIN --> ENGSVC
  INFRA --> ENGSVC
  FOUND --> ENGSVC
  FOUND --> RTSVC[runtime/adapter/history svc x7]
```

**Edge 方向术语（固定定义，全文统一）**：

```text
CMake Ledger 记账方向:
Provider -> Consumer
含义: Consumer 的 target_link_libraries 含 Provider

Logical Dependency 陈述方向:
Consumer depends on Provider
```

同一条边的两种表述示例（**同一事实，两种表述**，不得混称"实际方向"）：

```text
CMake edge:
HuayanShared -> huayan_iec61499_model

Logical statement:
huayan_iec61499_model depends on HuayanShared
```

**Canonical Role Map 唯一事实源**：下列所有 Ledger 的 `Provider Role` / `Consumer Role` **直接消费第二章 Existing Inventory 表**（N=41）的 `Target Role` 列，由 extractor 按 target 名精确查表得到。**禁止**依据 target name 前缀、所在路径或 executable/library 类型重新推断 `PRODUCT` / `TOOL` / `EXTERNAL`。**禁止**使用 `not in N=41 => AUXILIARY` 的笼统规则。

**Outside-N41 target 实际来源分类**（不使用 target name 猜测，依据实际 CMake 定义/来源）：

| 类别 | 判定依据 | 示例 |
|---|---|---|
| `EXTERNAL` | 第三方 / bundled / 系统库（Qt6::*、Threads、spdlog、open62541、paho、libmodbus、nlohmann_json、`rapidjson` 来自 `dependence/rapidjson` 第三方 JSON 库、`ws2_32`） | `Qt6::Core` |
| `EXTERNAL_BUNDLED` | 随 N=41 打包的外部依赖（`modbus`） | `modbus` |
| `AUXILIARY_TEST` | `tests/` 下 `add_executable`/`add_test` 测试或基准程序（`test_*`、`huayan_benchmark`、`RUSTFS_INTERFACE_TEST`） | `test_sifb` |
| `AUXILIARY_VERIFICATION` | Designer 模块/契约/证据/状态矩阵校验工具（`HuayanDesignerModuleCheck`/`ShellContract`/`ShellEvidence`/`StateMatrix*`） | `HuayanDesignerModuleCheck` |
| `AUXILIARY_EXAMPLE` | SDK examples（`example-*`） | `example-basic-read` |

**Edge Scope 分层（互斥且完备）**：所有 direct CMake edge 按下列 scope **唯一归属**，每个 scope 的定义逐行覆盖其实际成员：

| Scope | 符号 | 定义 | Edge 数 |
|---|---|---|---|
| Canonical Product Inventory Scope | `Epp` | 双端均在 N=41 且 Role=PRODUCT（PRODUCT -> PRODUCT） | 66 |
| Canonical Product/InventoryTool relations | `Et` | 双端均在 N=41，且至少一端 Role ∈ {DEV_TOOL, PROTOTYPE_REVIEW} | 1 |
| Product -> External | `Ex` | 一端为 N=41 内 first-party PRODUCT，另一端为 EXTERNAL / EXTERNAL_BUNDLED | 43 |
| Inventory Non-product -> External | `Eav` | 一端为 N=41 内 non-product（DEV_TOOL / PROTOTYPE_REVIEW），另一端为 EXTERNAL / EXTERNAL_BUNDLED | 5 |
| Product -> Auxiliary | `Ea` | 一端为 N=41 内 first-party PRODUCT，另一端为 AUXILIARY_TEST / AUXILIARY_VERIFICATION / AUXILIARY_EXAMPLE | 53 |
| N=41 EXTERNAL_BUNDLED <-> External | `Ebx` | 一端为 N=41 内 EXTERNAL_BUNDLED（`modbus`），另一端为 N=41 外 EXTERNAL | 1 |
| External <-> External/Auxiliary（两端均 N=41 外） | `Ee` | 双端均为 N=41 外（outside EXTERNAL / AUXILIARY_* 任意组合，不含 N=41 内 EXTERNAL_BUNDLED） | 31 |
| **合计** | | 去重后 observed direct edge 总数 | **200** |

> `HuayanDesignerModuleCheck`、`HuayanDesignerStateMatrix*`、`HuayanDesignerShell*` 等 Designer 校验工具均**不属于 N=41**，归 `AUXILIARY_VERIFICATION`，仅在 `Ea`/`Ee` 另表保留，不进入 Canonical Product Inventory Edge count。
> `rapidjson` 实际来自 `dependence/rapidjson`（第三方 header-only JSON 库），**不得归 Auxiliary Test/Verification**，按实际来源归 `EXTERNAL`，其边 `rapidjson -> hy_foundation` 计入 `Ex`。
> `modbus` ∈ N=41（row=41，Role=EXTERNAL_BUNDLED），非 N=41 外 target。其边 `ws2_32 -> modbus`（`ws2_32` 为 N=41 外 EXTERNAL）计入独立 `Ebx`（N=41 EXTERNAL_BUNDLED <-> External），**不计入** `Ee`（Ee 仅限双端均 N=41 外）；`modbus -> huayan_modbus_gateway`（PRODUCT）计入 `Ex`。
> `Qt6::* -> HuayanPrototypeReview`（PROTOTYPE_REVIEW ∈ N=41）一端为 N=41 内 non-product、一端为 EXTERNAL，归 `Eav`，不归入 `Ea`（Auxiliary 必须是测试/校验/example 类程序，非产品内部 target）。

### 6.1 Canonical Product Inventory Ledger（`Epp` = 66）

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `HuayanI18n` | `HuayanShared` | PRODUCT | PRODUCT | `src/common/CMakeLists.txt` |
| `HuayanI18n` | `HuayanUiBridge` | PRODUCT | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `HuayanShared` | `HuayanDesigner` | PRODUCT | PRODUCT | `apps/designer/CMakeLists.txt` |
| `HuayanShared` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `HuayanShared` | `HuayanUiBridge` | PRODUCT | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `HuayanShared` | `huayan_iec61499_model` | PRODUCT | PRODUCT | `src/iec61499/CMakeLists.txt` |
| `huayan_iec61499_model` | `HuayanDesigner` | PRODUCT | PRODUCT | `apps/designer/CMakeLists.txt` |
| `huayan_iec61499_model` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_adapters` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_application` | `hy-service-engineering-asset` | PRODUCT | PRODUCT | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_application` | `hy-service-engineering-deployment` | PRODUCT | PRODUCT | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_application` | `hy-service-engineering-package` | PRODUCT | PRODUCT | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_application` | `hy-service-engineering-project` | PRODUCT | PRODUCT | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_application` | `hy-service-engineering-release` | PRODUCT | PRODUCT | `services/hy-service-engineering-release/CMakeLists.txt` |
| `hy_application` | `hy-service-governance-version` | PRODUCT | PRODUCT | `services/hy-service-governance-version/CMakeLists.txt` |
| `hy_application` | `hy_gateway_core` | PRODUCT | PRODUCT | `src/gateways/CMakeLists.txt` |
| `hy_application` | `hy_runtime_core` | PRODUCT | PRODUCT | `src/runtime/CMakeLists.txt` |
| `hy_binding` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_common` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_common` | `hy_binding` | PRODUCT | PRODUCT | `src/binding/CMakeLists.txt` |
| `hy_common` | `hy_gateway` | PRODUCT | PRODUCT | `src/gateways/CMakeLists.txt` |
| `hy_common` | `hy_messaging` | PRODUCT | PRODUCT | `src/messaging/CMakeLists.txt` |
| `hy_common` | `hy_project_model` | PRODUCT | PRODUCT | `src/model/project-model/CMakeLists.txt` |
| `hy_common` | `hy_tags` | PRODUCT | PRODUCT | `src/tags/CMakeLists.txt` |
| `hy_domain` | `hy-service-engineering-asset` | PRODUCT | PRODUCT | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_domain` | `hy-service-engineering-deployment` | PRODUCT | PRODUCT | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_domain` | `hy-service-engineering-package` | PRODUCT | PRODUCT | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_domain` | `hy-service-engineering-project` | PRODUCT | PRODUCT | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_domain` | `hy-service-engineering-release` | PRODUCT | PRODUCT | `services/hy-service-engineering-release/CMakeLists.txt` |
| `hy_domain` | `hy-service-governance-version` | PRODUCT | PRODUCT | `services/hy-service-governance-version/CMakeLists.txt` |
| `hy_domain` | `hy_application` | PRODUCT | PRODUCT | `src/application/CMakeLists.txt` |
| `hy_domain` | `hy_protocols` | PRODUCT | PRODUCT | `src/protocols/CMakeLists.txt` |
| `hy_domain` | `hy_storage_core` | PRODUCT | PRODUCT | `src/storage/CMakeLists.txt` |
| `hy_foundation` | `hy-service-adapter-modbus` | PRODUCT | PRODUCT | `services/hy-service-adapter-modbus/CMakeLists.txt` |
| `hy_foundation` | `hy-service-adapter-mqtt` | PRODUCT | PRODUCT | `services/hy-service-adapter-mqtt/CMakeLists.txt` |
| `hy_foundation` | `hy-service-adapter-opcua` | PRODUCT | PRODUCT | `services/hy-service-adapter-opcua/CMakeLists.txt` |
| `hy_foundation` | `hy-service-engineering-asset` | PRODUCT | PRODUCT | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_foundation` | `hy-service-engineering-deployment` | PRODUCT | PRODUCT | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_foundation` | `hy-service-engineering-package` | PRODUCT | PRODUCT | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_foundation` | `hy-service-engineering-project` | PRODUCT | PRODUCT | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_foundation` | `hy-service-runtime-binding` | PRODUCT | PRODUCT | `services/hy-service-runtime-binding/CMakeLists.txt` |
| `hy_foundation` | `hy-service-runtime-engine` | PRODUCT | PRODUCT | `services/hy-service-runtime-engine/CMakeLists.txt` |
| `hy_foundation` | `hy-service-runtime-monitor` | PRODUCT | PRODUCT | `services/hy-service-runtime-monitor/CMakeLists.txt` |
| `hy_foundation` | `hy-service-storage-history` | PRODUCT | PRODUCT | `services/hy-service-storage-history/CMakeLists.txt` |
| `hy_foundation` | `hy_domain` | PRODUCT | PRODUCT | `src/domain/CMakeLists.txt` |
| `hy_foundation` | `hy_infrastructure` | PRODUCT | PRODUCT | `src/infrastructure/CMakeLists.txt` |
| `hy_foundation` | `hy_protocols` | PRODUCT | PRODUCT | `src/protocols/CMakeLists.txt` |
| `hy_foundation` | `hy_storage_core` | PRODUCT | PRODUCT | `src/storage/CMakeLists.txt` |
| `hy_infrastructure` | `hy-service-engineering-asset` | PRODUCT | PRODUCT | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_infrastructure` | `hy-service-engineering-deployment` | PRODUCT | PRODUCT | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_infrastructure` | `hy-service-engineering-package` | PRODUCT | PRODUCT | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_infrastructure` | `hy-service-engineering-project` | PRODUCT | PRODUCT | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_infrastructure` | `hy-service-engineering-release` | PRODUCT | PRODUCT | `services/hy-service-engineering-release/CMakeLists.txt` |
| `hy_infrastructure` | `hy-service-governance-version` | PRODUCT | PRODUCT | `services/hy-service-governance-version/CMakeLists.txt` |
| `hy_infrastructure` | `hy_runtime_core` | PRODUCT | PRODUCT | `src/runtime/CMakeLists.txt` |
| `hy_infrastructure` | `hy_storage_core` | PRODUCT | PRODUCT | `src/storage/CMakeLists.txt` |
| `hy_messaging` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_messaging` | `hy_adapters` | PRODUCT | PRODUCT | `src/adapters/CMakeLists.txt` |
| `hy_messaging` | `hy_gateway` | PRODUCT | PRODUCT | `src/gateways/CMakeLists.txt` |
| `hy_messaging` | `hy_tags` | PRODUCT | PRODUCT | `src/tags/CMakeLists.txt` |
| `hy_project_model` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_project_model` | `hy_binding` | PRODUCT | PRODUCT | `src/binding/CMakeLists.txt` |
| `hy_protocols` | `hy_gateway_core` | PRODUCT | PRODUCT | `src/gateways/CMakeLists.txt` |
| `hy_protocols` | `hy_runtime_core` | PRODUCT | PRODUCT | `src/runtime/CMakeLists.txt` |
| `hy_tags` | `HuayanRuntime` | PRODUCT | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `hy_tags` | `hy_binding` | PRODUCT | PRODUCT | `src/binding/CMakeLists.txt` |

### 6.2 Canonical Product / Inventory Tool Ledger（`Et` = 1）

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `huayan_iec61499_model` | `huayan_model_validator` | PRODUCT | DEV_TOOL | `src/iec61499/CMakeLists.txt` |

### 6.3 Product -> External Ledger（`Ex` = 43）

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `${OPCUA_LINK}` | `hy-service-adapter-opcua` | EXTERNAL | PRODUCT | `services/hy-service-adapter-opcua/CMakeLists.txt` |
| `${PAHO_CPP_TARGET}` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `${PAHO_CPP_TARGET}` | `huayan_modbus_gateway` | EXTERNAL | PRODUCT | `src/gateways/modbus/CMakeLists.txt` |
| `${PAHO_CPP_TARGET}` | `huayan_opcua_gateway` | EXTERNAL | PRODUCT | `src/gateways/opcua/CMakeLists.txt` |
| `${PAHO_LINK}` | `hy-service-adapter-mqtt` | EXTERNAL | PRODUCT | `services/hy-service-adapter-mqtt/CMakeLists.txt` |
| `Qt6::Core` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::Core` | `HuayanI18n` | EXTERNAL | PRODUCT | `apps/common/i18n/CMakeLists.txt` |
| `Qt6::Core` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::Core` | `HuayanShared` | EXTERNAL | PRODUCT | `src/common/CMakeLists.txt` |
| `Qt6::Core` | `HuayanUiBridge` | EXTERNAL | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `Qt6::Core` | `huayan_iec61499_model` | EXTERNAL | PRODUCT | `src/iec61499/CMakeLists.txt` |
| `Qt6::Core` | `huayan_rustfs_interface` | EXTERNAL | PRODUCT | `src/storage/rustfs/CMakeLists.txt` |
| `Qt6::Gui` | `HuayanUiBridge` | EXTERNAL | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `Qt6::Network` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::Network` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanUiBridge` | EXTERNAL | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `Qt6::QuickControls2` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickControls2` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::QuickControls2` | `HuayanUiBridge` | EXTERNAL | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `Qt6::QuickDialogs2` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickDialogs2` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::QuickLayouts` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickLayouts` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::QuickTemplates2` | `HuayanDesigner` | EXTERNAL | PRODUCT | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickTemplates2` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Qt6::Sql` | `HuayanRuntime` | EXTERNAL | PRODUCT | `apps/runtime/CMakeLists.txt` |
| `Threads::Threads` | `hy-service-engineering-asset` | EXTERNAL | PRODUCT | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `Threads::Threads` | `hy-service-engineering-deployment` | EXTERNAL | PRODUCT | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `Threads::Threads` | `hy-service-engineering-package` | EXTERNAL | PRODUCT | `services/hy-service-engineering-package/CMakeLists.txt` |
| `Threads::Threads` | `hy-service-engineering-project` | EXTERNAL | PRODUCT | `services/hy-service-engineering-project/CMakeLists.txt` |
| `Threads::Threads` | `hy-service-engineering-release` | EXTERNAL | PRODUCT | `services/hy-service-engineering-release/CMakeLists.txt` |
| `Threads::Threads` | `hy-service-governance-version` | EXTERNAL | PRODUCT | `services/hy-service-governance-version/CMakeLists.txt` |
| `libmodbus` | `HuayanShared` | EXTERNAL | PRODUCT | `src/common/CMakeLists.txt` |
| `libmodbus::libmodbus` | `hy-service-adapter-modbus` | EXTERNAL | PRODUCT | `services/hy-service-adapter-modbus/CMakeLists.txt` |
| `modbus` | `huayan_modbus_gateway` | EXTERNAL_BUNDLED | PRODUCT | `src/gateways/modbus/CMakeLists.txt` |
| `nlohmann_json::nlohmann_json` | `huayan-sdk` | EXTERNAL | PRODUCT | `sdk/cpp/CMakeLists.txt` |
| `open62541::open62541` | `huayan_opcua_gateway` | EXTERNAL | PRODUCT | `src/gateways/opcua/CMakeLists.txt` |
| `spdlog::spdlog_header_only` | `HuayanShared` | EXTERNAL | PRODUCT | `src/common/CMakeLists.txt` |
| `spdlog::spdlog_header_only` | `HuayanUiBridge` | EXTERNAL | PRODUCT | `src/uibridge/CMakeLists.txt` |
| `spdlog::spdlog_header_only` | `huayan_modbus_gateway` | EXTERNAL | PRODUCT | `src/gateways/modbus/CMakeLists.txt` |
| `spdlog::spdlog_header_only` | `huayan_opcua_gateway` | EXTERNAL | PRODUCT | `src/gateways/opcua/CMakeLists.txt` |
| `rapidjson` | `hy_foundation` | EXTERNAL | PRODUCT | `src/foundation/CMakeLists.txt` |

### 6.4 Product -> Auxiliary Ledger（`Ea` = 53，非产品口径）

> 本表一端为 N=41 内 first-party PRODUCT，另一端为 N=41 外 AUXILIARY（TEST / VERIFICATION / EXAMPLE），按实际 CMake 来源归类，**不计入**产品 edge 统计；保留用于构建完整性追溯。
> 涉及的 auxiliary target（35 个）：`HuayanDesignerModuleCheck`, `HuayanDesignerShellContract`, `HuayanDesignerShellEvidence`, `HuayanDesignerStateMatrix`, `HuayanDesignerStateMatrixEvidence`（VERIFICATION）；`example-basic-read`, `example-write-control`（EXAMPLE）；其余 `test_*` / `huayan_benchmark` / `RUSTFS_INTERFACE_TEST` / `hy_*_test`（TEST）。`rapidjson` 为第三方 JSON 库（EXTERNAL），**不在此表**。

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `HuayanShared` | `huayan_benchmark` | PRODUCT | AUXILIARY_TEST | `tests/benchmark/CMakeLists.txt` |
| `HuayanUiBridge` | `test_actionexecutor` | PRODUCT | AUXILIARY_TEST | `tests/unit/CMakeLists.txt` |
| `huayan-sdk` | `example-basic-read` | PRODUCT | AUXILIARY_EXAMPLE | `sdk/examples/CMakeLists.txt` |
| `huayan-sdk` | `example-write-control` | PRODUCT | AUXILIARY_EXAMPLE | `sdk/examples/CMakeLists.txt` |
| `huayan_iec61499_model` | `test_sifb` | PRODUCT | AUXILIARY_TEST | `tests/iec61499/CMakeLists.txt` |
| `huayan_rustfs_interface` | `RUSTFS_INTERFACE_TEST` | PRODUCT | AUXILIARY_TEST | `tests/rustfs/CMakeLists.txt` |
| `hy_adapters` | `hy_v0_2_minimal_runtime_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/v0_2/CMakeLists.txt` |
| `hy_application` | `test_engineering_asset_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_application` | `test_engineering_deployment_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_application` | `test_engineering_package_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_application` | `test_engineering_project_document_schema` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_application` | `test_engineering_project_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_application` | `test_engineering_release_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-release/CMakeLists.txt` |
| `hy_application` | `test_governance_version_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-governance-version/CMakeLists.txt` |
| `hy_binding` | `hy_gateway_mqtt_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/gateways/CMakeLists.txt` |
| `hy_binding` | `hy_runtime_bridge_test` | PRODUCT | AUXILIARY_TEST | `tests/runtime_bridge/CMakeLists.txt` |
| `hy_binding` | `hy_v0_2_minimal_runtime_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/v0_2/CMakeLists.txt` |
| `hy_common` | `hy_gateway_mqtt_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/gateways/CMakeLists.txt` |
| `hy_common` | `hy_runtime_bridge_test` | PRODUCT | AUXILIARY_TEST | `tests/runtime_bridge/CMakeLists.txt` |
| `hy_common` | `hy_v0_2_minimal_runtime_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/v0_2/CMakeLists.txt` |
| `hy_domain` | `test_engineering_asset_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_domain` | `test_engineering_deployment_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_domain` | `test_engineering_package_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_domain` | `test_engineering_project_document_schema` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_domain` | `test_engineering_project_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_domain` | `test_engineering_release_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-release/CMakeLists.txt` |
| `hy_domain` | `test_governance_version_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-governance-version/CMakeLists.txt` |
| `hy_foundation` | `hy_foundation_config_test` | PRODUCT | AUXILIARY_TEST | `src/foundation/CMakeLists.txt` |
| `hy_foundation` | `hy_foundation_service_config_test` | PRODUCT | AUXILIARY_TEST | `src/foundation/CMakeLists.txt` |
| `hy_foundation` | `test_adapter_modbus_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-adapter-modbus/CMakeLists.txt` |
| `hy_foundation` | `test_adapter_mqtt_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-adapter-mqtt/CMakeLists.txt` |
| `hy_foundation` | `test_adapter_opcua_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-adapter-opcua/CMakeLists.txt` |
| `hy_foundation` | `test_engineering_asset_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_foundation` | `test_engineering_project_document_schema` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_foundation` | `test_engineering_project_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_foundation` | `test_runtime_engine_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-runtime-engine/CMakeLists.txt` |
| `hy_foundation` | `test_storage_history_schema_wiring` | PRODUCT | AUXILIARY_TEST | `services/hy-service-storage-history/CMakeLists.txt` |
| `hy_gateway` | `hy_gateway_mqtt_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/gateways/CMakeLists.txt` |
| `hy_infrastructure` | `test_engineering_asset_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-asset/CMakeLists.txt` |
| `hy_infrastructure` | `test_engineering_deployment_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| `hy_infrastructure` | `test_engineering_package_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-package/CMakeLists.txt` |
| `hy_infrastructure` | `test_engineering_project_document_schema` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_infrastructure` | `test_engineering_project_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-project/CMakeLists.txt` |
| `hy_infrastructure` | `test_engineering_release_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-engineering-release/CMakeLists.txt` |
| `hy_infrastructure` | `test_governance_version_service` | PRODUCT | AUXILIARY_TEST | `services/hy-service-governance-version/CMakeLists.txt` |
| `hy_messaging` | `hy_gateway_mqtt_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/gateways/CMakeLists.txt` |
| `hy_messaging` | `hy_v0_2_minimal_runtime_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/v0_2/CMakeLists.txt` |
| `hy_messaging` | `test_hy_embedded_bus` | PRODUCT | AUXILIARY_TEST | `tests/unit/CMakeLists.txt` |
| `hy_project_model` | `hy_gateway_mqtt_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/gateways/CMakeLists.txt` |
| `hy_project_model` | `hy_v0_2_minimal_runtime_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/v0_2/CMakeLists.txt` |
| `hy_runtime_core` | `test_asset_registry_smoke` | PRODUCT | AUXILIARY_TEST | `src/runtime/CMakeLists.txt` |
| `hy_tags` | `hy_gateway_mqtt_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/gateways/CMakeLists.txt` |
| `hy_tags` | `hy_v0_2_minimal_runtime_flow_test` | PRODUCT | AUXILIARY_TEST | `tests/v0_2/CMakeLists.txt` |

### 6.5 Inventory Non-product -> External Ledger（`Eav` = 5）

> 一端为 N=41 内 non-product（`HuayanPrototypeReview` ∈ N=41，Role=PROTOTYPE_REVIEW），另一端为 EXTERNAL（Qt6::*）。`HuayanPrototypeReview` 属 N=41，其外部依赖**不得**归入 Auxiliary（Auxiliary 仅限测试/校验/example 类程序）；本表与 `Ea` 互斥、与 `Ex` 互补（Ex 仅限 first-party PRODUCT 端）。

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `Qt6::Core` | `HuayanPrototypeReview` | EXTERNAL | PROTOTYPE_REVIEW | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanPrototypeReview` | EXTERNAL | PROTOTYPE_REVIEW | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickControls2` | `HuayanPrototypeReview` | EXTERNAL | PROTOTYPE_REVIEW | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickLayouts` | `HuayanPrototypeReview` | EXTERNAL | PROTOTYPE_REVIEW | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickTemplates2` | `HuayanPrototypeReview` | EXTERNAL | PROTOTYPE_REVIEW | `apps/designer/CMakeLists.txt` |

### 6.5b N=41 EXTERNAL_BUNDLED <-> External Ledger（`Ebx` = 1）

> 一端为 N=41 内 EXTERNAL_BUNDLED（`modbus`，row=41，非 N=41 外 target），另一端为 N=41 外 EXTERNAL。`modbus` 全量 scope 覆盖：其另一条边 `modbus -> huayan_modbus_gateway`（PRODUCT）计入 `Ex`，本表仅承载其与 N=41 外 EXTERNAL 的边。

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `ws2_32` | `modbus` | EXTERNAL | EXTERNAL_BUNDLED | `src/gateways/modbus/CMakeLists.txt` |

### 6.6 External <-> External/Auxiliary Ledger（`Ee` = 31，双端均 N=41 外）

> 双端均为 N=41 外（outside EXTERNAL / AUXILIARY_* 任意组合，**不含** N=41 内 EXTERNAL_BUNDLED），**不参与** first-party ↔ external 统计。

| Provider Target | Consumer Target | Provider Role (Canonical) | Consumer Role (Canonical) | Evidence CMake |
|---|---|---|---|---|
| `Qt6::Core` | `HuayanDesignerModuleCheck` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Core` | `HuayanDesignerShellContract` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Core` | `HuayanDesignerShellEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Core` | `HuayanDesignerStateMatrix` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Core` | `HuayanDesignerStateMatrixEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Core` | `huayan_benchmark` | EXTERNAL | AUXILIARY_TEST | `tests/benchmark/CMakeLists.txt` |
| `Qt6::Core` | `hy_runtime_bridge_test` | EXTERNAL | AUXILIARY_TEST | `tests/runtime_bridge/CMakeLists.txt` |
| `Qt6::Qml` | `HuayanDesignerModuleCheck` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Qml` | `HuayanDesignerShellContract` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Qml` | `HuayanDesignerShellEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Qml` | `HuayanDesignerStateMatrix` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Qml` | `HuayanDesignerStateMatrixEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanDesignerModuleCheck` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanDesignerShellContract` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanDesignerShellEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanDesignerStateMatrix` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Quick` | `HuayanDesignerStateMatrixEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickControls2` | `HuayanDesignerShellContract` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickControls2` | `HuayanDesignerShellEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickLayouts` | `HuayanDesignerShellContract` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickLayouts` | `HuayanDesignerShellEvidence` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::QuickTest` | `HuayanDesignerStateMatrix` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Test` | `HuayanDesignerModuleCheck` | EXTERNAL | AUXILIARY_VERIFICATION | `apps/designer/CMakeLists.txt` |
| `Qt6::Test` | `RUSTFS_INTERFACE_TEST` | EXTERNAL | AUXILIARY_TEST | `tests/rustfs/CMakeLists.txt` |
| `Qt6::Test` | `hy_runtime_bridge_test` | EXTERNAL | AUXILIARY_TEST | `tests/runtime_bridge/CMakeLists.txt` |
| `Qt6::Test` | `test_hy_embedded_bus` | EXTERNAL | AUXILIARY_TEST | `tests/unit/CMakeLists.txt` |
| `libmodbus::libmodbus` | `test_modbus_adapter` | EXTERNAL | AUXILIARY_TEST | `services/hy-service-adapter-modbus/CMakeLists.txt` |
| `open62541` | `test_opcua_adapter` | EXTERNAL | AUXILIARY_TEST | `services/hy-service-adapter-opcua/CMakeLists.txt` |
| `open62541::open62541` | `test_opcua_adapter` | EXTERNAL | AUXILIARY_TEST | `services/hy-service-adapter-opcua/CMakeLists.txt` |
| `paho-mqtt3c` | `test_mqtt_adapter` | EXTERNAL | AUXILIARY_TEST | `services/hy-service-adapter-mqtt/CMakeLists.txt` |
| `paho-mqtt3c-static` | `test_mqtt_adapter` | EXTERNAL | AUXILIARY_TEST | `services/hy-service-adapter-mqtt/CMakeLists.txt` |

### 6.7 Scope 机械 Gate

```text
Canonical Inventory role mismatches            = 0
Inventory-excluded targets in Product Edge Scope = 0
Outside-N41 external misclassified as auxiliary  = 0
N41 non-product edge outside scope definition    = 0
External->External mixed into first-party external = 0

Epp = 66
Et  = 1
Ex  = 43
Eav = 5
Ea  = 53
Ebx = 1
Ee  = 31

total unique direct edges = 200
Scope overlap = 0
Scope missing = 0
Scope definition/member mismatch = 0
Direction terminology conflict = 0

modbus ∈ N41 coverage   = PASS  (modbus -> huayan_modbus_gateway ∈ Ex; ws2_32 -> modbus ∈ Ebx)
N41 X-class edge scope coverage = PASS

Epp red-line (WBS-02 唯一主口径 = PRODUCT -> PRODUCT):
  Epp contains PRODUCT/PRODUCT only   = PASS
  Inventory-excluded target in Epp    = 0
  DEV_TOOL in Epp                     = 0
  PROTOTYPE_REVIEW in Epp             = 0
  EXTERNAL in Epp                     = 0
  Epp PRODUCT/PRODUCT purity          = PASS
```

> 上述数字全部由 extractor 机械产生（role 查表 + scope 唯一归属 + 去重），**未预设**任何历史口径；当前 Epp 仍为 66 系重跑结果，非预设。

---

## 七、四内核 / 六引擎映射

### 7.1 四类架构内核映射（内核 → 逻辑模块 → 编译单元）

| 架构内核 | Target Logical Module | Compilation Unit | 承载说明 |
|---|---|---|---|
| 内核① 统一模型与语义 | M-MODEL | `huayan_iec61499_model`（仅模型语义） | 不拥有 ProjectDocument |
| 内核② 工程与发布 | M-ENG-RELEASE | `hy_application`（契约）+ engineering svc ×5 + `hy_project_model`（ProjectDocument 事实主承载） | ProjectDocument/Revision/Baseline/Package 唯一拥有 |
| 内核③ 运行执行 | M-RUNTIME-EXEC | `hy_runtime_core`、`hy_binding`、`hy_tags` + runtime svc ×3 | 仅生产运行责任 |
| 内核④ 资产与元数据 | M-ASSET-META | `hy-service-engineering-asset`、`hy-service-governance-version`（资产事实主承载）；`hy_storage_core`/`huayan_rustfs_interface` 仅 Secondary 基础设施 | **无 storage-only 映射**；资产事实主承载 = asset/version 服务，不是 storage |

> **架构内核严格 = 4**。M-HISTORY（长期历史事实模块）与 M-AUDIT（审计事实模块）是独立事实域/逻辑模块，**不是第五架构内核**，不并入内核④。History/Audit 事实所有权独立、overlap=0。
> 覆盖确认：4/4 内核均有**非 storage-only** 承载；资产内核事实主承载为 engineering-asset/governance-version。

### 7.2 六类能力引擎跨生命周期投影矩阵

能力引擎是**跨生命周期能力集合**，不是 Runtime 模块或进程。逐引擎给出 Designer / Engineering-Publish / Runtime 投影。

| Engine | Designer Projection | Engineering/Publish Projection | Runtime Projection | Primary Facts / Constraints | Compilation Units |
|---|---|---|---|---|---|
| 模型引擎 | Designer 模型定义/编辑/校验（`HuayanShared` 模型编辑 + `huayan_iec61499_model`） | ProjectDocument 工程投影、发布时版本化模型投影（M-ENG-RELEASE：`hy_project_model` + engineering svc） | Runtime 类型/身份/语义解析（`hy-service-runtime-engine`） | 模型语义事实归 M-MODEL；**模型引擎不拥有 ProjectDocument** | `huayan_iec61499_model`、`hy_application`、engineering svc、`hy-service-runtime-engine` |
| 界面组态引擎 | Designer 页面/布局/组件/交互编辑（`HuayanShared` UI 模型 + `HuayanUiBridge`） | 工程修订中的界面定义、发布后界面投影（M-ENG-RELEASE：`hy_project_model` 页面模型） | Runtime UI 消费固定界面投影（`HuayanRuntime` + `HuayanUiBridge`） | 界面定义事实归工程聚合（M-ENG-RELEASE），Runtime 只读投影 | `HuayanShared`、`HuayanUiBridge`、`HuayanI18n`、`HuayanRuntime` |
| 数据与绑定引擎 | Designer 绑定定义（`HuayanShared` bindingmodel） | 工程修订/发布绑定投影（`hy_project_model` + engineering svc） | Runtime binding 求值（`hy_binding`/`hy_tags` + `hy-service-runtime-binding`）+ Adapter 连接事实消费（`hy_adapters`/adapter svc） | 绑定定义事实归工程聚合；连接事实由 Adapter 提供 | `hy_binding`、`hy_tags`、`hy_adapters`、`hy_gateway`、`hy-service-runtime-binding`、adapter svc ×3 |
| 业务逻辑引擎 | Designer 逻辑设计/校验/仿真（`HuayanShared` actionmodel + `HuayanUiBridge` FlowRuntime/ActionExecutor 设计态） | 发布投影（`hy_project_model` 动作/流程定义 + engineering svc 打包） | Runtime 受控执行 + 监视 + 诊断（`hy-service-runtime-engine` 生产执行，`hy-service-runtime-monitor` 监视/诊断） | **非 Runtime-only**：设计/校验/仿真/发布/执行/监视/诊断全生命周期；仅生产执行责任属 Runtime Engine；**审计事实由 M-AUDIT 独立拥有，不由业务逻辑引擎或 `hy-service-storage-history` 拥有** | `HuayanShared`、`HuayanUiBridge`、`hy_project_model`、`hy_runtime_core`、`hy-service-runtime-engine`、`hy-service-runtime-monitor` |
| 监测诊断引擎 | Designer 监测/诊断规则定义（`HuayanShared` alarm/诊断规则编辑） | 工程/发布投影（`hy_project_model` 监测规则 + engineering svc） | Runtime monitor/diagnosis（`hy-service-runtime-monitor`） | **History 与 Audit 必须拆开**：长期历史事实 → M-HISTORY → `hy-service-storage-history`（独立保存）；责任/审计事实 → M-AUDIT（当前编译投影承载于 `TCU-SHARED`/`TCU-RUNTIME-SHELL`）。二者 fact ownership 独立、compilation projection 可不同，均不被监测诊断引擎笼统拥有 | `HuayanShared`、`hy_project_model`、`hy-service-runtime-monitor`、（消费 History）`hy-service-storage-history` |
| 智能辅助引擎 | Designer 辅助（M-EXT-AI 通过 `HuayanShared` 设计态投影） | 发布辅助校验（M-EXT-AI 通过 `hy_application` 扩展契约投影） | Runtime 建议/解释（M-EXT-AI 通过 `HuayanRuntime` 运行期投影） | 不拥有业务事实；不强行新建微服务 | M-EXT-AI 当前编译投影 = `TCU-APP`(hy_application 扩展契约) + Designer/Runtime 现有投影；独立 `hy_intelligence` target **不在 WBS-01 冻结**（决策延至 WBS-03 / 后续证据） |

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
| `hy-service-storage-history` | M-HISTORY（独立长期 History 事实） | KEEP | History 独立事实所有权，不并入 M-ASSET-META | TD-09 |
| `hy_storage_core`、`huayan_rustfs_interface` | M-PLATFORM-INFRA（Primary 持久化基础设施）；M-ASSET-META/M-HISTORY/M-AUDIT 仅 Secondary Consumer | KEEP | 仅回答"怎么持久化"，不拥有资产/历史/审计事实 | — |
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
| **hy-service-storage-history** | **M-HISTORY** | **Storage/History capability domain（独立长期 History 事实模块，非第五架构内核）** | **长期 History 事实（独立，不等于 Asset Metadata；Audit 归 M-AUDIT）** | **历史存储服务** |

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
Observed repository targets = 41

Role partition:
  First-party product targets (P) = 38
  Developer/CLI tools (D)          = 1   (huayan_model_validator)
  Prototype/review targets (R)     = 1   (HuayanPrototypeReview)
  Bundled/third-party (X)          = 1   (modbus = FetchContent libmodbus)
  Out-of-scope (O)                 = 0
  P + D + R + X + O = 38 + 1 + 1 + 1 + 0 = 41 : PASS

Inventory row count                = 41
Role classification missing        = 0   (41/41 均有唯一 Role)
Disposition missing                = 0   (41/41 均有唯一 Disposition)

Target logical modules (M)         = 17  (含 M-HISTORY、M-AUDIT；内核模块仅 4)
Target logical modules without CU projection = 0  (17/17 均有投影，见 4.2)
Invalid logical module reference   = 0   (所有 M-* 均存在于第三章 Catalog)
Dangling logical module reference  = 0   (无 M-DATA / M-MONITOR 等悬空引用)

History references routed to M-HISTORY only = PASS
Audit references routed to M-AUDIT only    = PASS
storage-history claimed as Audit owner      = 0
History/Audit mixed owner references        = 0

Target product compilation units (K) = 38
  (38 现有 first-party product target 各 1:1 对应一个 Target CU)
Target product CU ledger rows       = 38
Target CU Ledger total rows          = 41  (38 PRODUCT + 1 TOOL + 1 PROTOTYPE + 1 EXTERNAL)
Target CU without primary module   = 0
Target CU with multiple primary module = 0   (Primary 字段无 "M-X / M-Y")
Duplicate proposed target name      = 0

Existing first-party product without target mapping = 0   (38/38 均映射，见 4.3)
Existing first-party product duplicate primary mapping = 0

Audit fact owner                   = M-AUDIT
Audit current compilation projection = existing Hosted targets (TCU-SHARED / TCU-RUNTIME-SHELL)
Unapproved audit service/executable candidate = 0   (WBS-01 不冻结 hy-service-audit)

Approved deployment units          = 13  (ADR-HY-007；不含 audit)
Unapproved deployment unit introduced = 0

hy-service observed = 13
hy-service traced   = 13
hy-service duplicate primary = 0
hy-service-storage-history trace = PASS (M-HISTORY)

ProjectDocument primary fact owner  = 1   (M-ENG-RELEASE)
Model semantic fact owner           = 1   (M-MODEL)
Asset metadata primary fact owner   = 1   (M-ASSET-META: engineering-asset/governance-version)
History primary fact owner          = 1   (M-HISTORY: hy-service-storage-history)
Audit primary fact owner            = 1   (M-AUDIT: 无独立 target，投影承载于 TCU-SHARED/TCU-RUNTIME-SHELL)
History/Audit fact ownership overlap = 0
Engineering ownership overlap        = 0
Model ownership overlap             = 0
Asset ownership overlap             = 0

Architecture kernel count           = 4
Architecture kernel coverage        = 4 / 4
Unauthorized extra architecture kernel = 0   (无第五内核；M-HISTORY/M-AUDIT 非内核)
M-HISTORY classified as architecture kernel = 0

Capability engine lifecycle coverage = 6 / 6
  Model engine                 = PASS
  Interface Configuration      = PASS
  Data & Binding               = PASS
  Business Logic               = PASS
  Monitoring & Diagnosis       = PASS
  Intelligent Assistance        = PASS
Runtime-only engine misclassification = 0
Capability engine fact ownership duplication = 0

Existing dependency unsupported edges = 0  (每条边均有 CMake 证据)
Existing dependency missing edges   = 0  (已知 CMake 边均已入图)
Dependency arrow semantics documented = PASS
Target dependency cycles           = 0

Canonical Role Map (第二章 Existing Inventory 为唯一事实源):
  Canonical Inventory role mismatches = 0
  Role re-guessed from name/path/type = 0

Exact Direct Dependency Ledger (机械扫描, 一条 direct edge 一行, scope 互斥且完备):
  Canonical Product Inventory Scope        = Epp = 66
  Product/InventoryTool relations          = Et  = 1
  Product -> External                      = Ex  = 43
  Inventory Non-product -> External        = Eav = 5
  Product -> Auxiliary                      = Ea  = 53
  N=41 EXTERNAL_BUNDLED <-> External        = Ebx = 1
  External <-> External/Auxiliary (双端 N=41 外) = Ee = 31
  Observed direct edges total              = 200
  Scope overlap                                   = 0
  Scope missing                                   = 0
  Scope definition/member mismatch               = 0
  Inventory-excluded targets in Product Edge Scope = 0
  Outside-N41 external misclassified as auxiliary  = 0
  N41 non-product edge outside scope definition    = 0
  N41 X-class (EXTERNAL_BUNDLED) edge scope coverage = PASS  (modbus ∈ N=41: -> huayan_modbus_gateway ∈ Ex, ws2_32 -> modbus ∈ Ebx)
  External->External mixed into Product External Scope = 0
  Direction terminology conflict                  = 0
  Exact direct dependency edges missing from ledger = 0
  Unsupported direct dependency edges             = 0
  storage-history references to Audit             = 0

PR body stats == document stats    = PASS

Qt policy prematurely frozen = 0
Process assumptions introduced  = 0
Microservice assumptions introduced = 0
Physical restructuring = 0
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
| 0.2 | 2026-08-11 | Final Gate v2：Observed 基数机械拆分（P=37/D=1/R=1/X=1/O=0，合计 40）；ProjectDocument 事实所有权唯一归 M-ENG-RELEASE；资产内核重承载（engineering-asset/governance-version）消除 storage-only；新增 M-HISTORY（独立 History 事实）；六引擎改跨生命周期投影矩阵；13/13 service 追踪；依赖图按 CMake 逐边核对 | 架构负责人 | 项目负责人复验：主体认可，CU 基线仍不达标 |
| 0.3 | 2026-08-11 | Final Gate v3：①Compilation Unit = 一 CMake target 一行，消除 TCU-ENG/TCU-RUNTIME/TCU-PLATFORM/TCU-ASSET 等 Group；②建立 Target CU Ledger（42 行，K=38 product CU）；③两套正交分类 Role+Disposition，Inventory row=40，N=40 算术 PASS；④M-HISTORY 去第五内核化（Storage/History domain），新增 M-AUDIT（审计事实独立 Owner）；⑤四内核恒 4，移出 M-HISTORY；⑥Storage/RustFS Primary 归 M-PLATFORM-INFRA；⑦M-UI-RUNTIME 显式投影；⑧13 hy-service 逐行 exact-one Primary；⑨新增 4.3 Existing→Target 一一追踪；⑩修订 Mechanical Gate 全部指标 | 架构负责人 | 待项目负责人复验 |
| 0.4 | 2026-08-11 | Final Gate v4 收口：①Inventory 机械重算为 N=41（行 1-41），P=38（行 1-38 PRODUCT），删除原 40/37 错误；②删除 TCU-AUDIT 独立 executable candidate（不制造第 14 部署单元，ADR-HY-007 仅 13）；M-AUDIT 改为现有 TCU-SHARED/TCU-RUNTIME-SHELL Hosted 投影；③Target CU Ledger 行=41（38 PRODUCT+1 TOOL+1 PROTO+1 EXT），K=38，删 cross-check；④删除 M-DATA/M-MONITOR dangling 引用（TCU-BINDING/TCU-SVC-RT-MONITOR 仅 Primary M-RUNTIME-EXEC）；⑤智能辅助独立 hy_intelligence target 不在 WBS-01 冻结；⑥新增 Gate：invalid/dangling module ref=0、unapproved audit candidate=0、approved deployment units=13、PR body==doc stats=PASS；⑦PR body 同步最终统计 | 架构负责人 | 待项目负责人复验 |
| 1.0 | 2026-08-11 | 项目负责人最终验收通过；固定 17 个逻辑模块、38 个产品 Target CU、41 个 Observed target、4 类架构内核、6 类能力引擎跨生命周期投影、13 个批准部署单元及 History/Audit 独立事实边界；文档由 in-review 0.4 升级为 effective 1.0 | 架构负责人 | 项目负责人（已生效） |
| 1.1 | 2026-08-11 | Evidence correction（生效版本 1.0 后的证据一致性修正，非 pre-effective 0.x）：①Canonical Role Map 成为唯一角色事实源，修正角色错标（huayan_modbus_gateway/opcua_gateway=PRODUCT、huayan_model_validator=DEV_TOOL、HuayanPrototypeReview=PROTOTYPE_REVIEW、modbus=EXTERNAL_BUNDLED∈N=41 row=41）；②Outside-N41 target 按实际 CMake 来源细分 EXTERNAL/EXTERNAL_BUNDLED/AUXILIARY_TEST/AUXILIARY_VERIFICATION/AUXILIARY_EXAMPLE（废除 `not in N=41 => AUXILIARY` 禁止规则）；③Exact Direct Dependency Ledger 机械重建为七类 scope（Epp/Et/Ex/Eav/Ea/Ebx/Ee），逐行覆盖实际成员，`rapidjson` 归 EXTERNAL（`rapidjson->hy_foundation`∈Ex），`modbus`∈N=41 全量覆盖（`modbus->huayan_modbus_gateway`∈Ex、`ws2_32->modbus`∈新增 Ebx）；④scope partition 互斥且完备（sum=200=total）；⑤History/Audit 事实归属分离（ProjectDocument 唯一归 M-ENG-RELEASE、M-AUDIT 投影仅 TCU-SHARED/TCU-RUNTIME-SHELL）；⑥41/38 统计纠错（Inventory 40→41、Product 37→38） | 架构负责人 | 待项目负责人复验（Owner Gate 前最后收口） |
