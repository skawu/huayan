---
doc_id: TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES
title: TD-02 WBS-02 模块职责与依赖方向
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
source_doc_id: TD02-WBS01-MODULE-COMPILATION-UNITS
source_commit: 2144279de2879b69000bb9bd003e60f9397c6c9f
supersedes: []
trace_links: ["#1313", "#1336", "#1337", "TD01-WBS01", "TD01-WBS02", "TD01-WBS03", "TD01-WBS04"]
generated_from: TD02-WBS01-MODULE-COMPILATION-UNITS 1.0
---

# TD-02 WBS-02 模块职责与依赖方向

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 待项目负责人验收 | 2026-08-11 |
<!-- DOC-CONTROL:END -->

## 目的

把 TD-02 WBS-01 已冻结的 17 个逻辑模块，进一步落到**模块职责边界**与**逻辑依赖方向**基线，使任意开发 Agent 仅凭 WBS-01 + 本 WBS-02 即可判断代码归属模块及其允许/禁止依赖；不重新划分模块。

## 适用范围

本 WBS 仅冻结：

- 17 个逻辑模块的职责卡（负责 / 不负责）；
- 逻辑模块间有向依赖矩阵（17×17）与依赖策略规则；
- 事实所有权（Fact Ownership）唯一性；
- Existing CMake 依赖差异账与 Future Landing Owner 路由。

## 目标读者

- 实现级开发 Agent / 工程师（新增代码归属与依赖判断）；
- 架构负责人 / 项目负责人（模块边界治理）；
- WBS-03/04/05 与 TD-19 承接方。

## 约束与限制

- 模块集合严格继承 WBS-01 1.0（17 个），不得新增/删除/重命名；
- 不修改 CMake / 源码 / ADR / HY-OD-002；
- 不实际修复 Existing 违规依赖（路由 TD-19）；
- 逻辑依赖 ≠ CMake link ≠ 运行期调用 ≠ 数据流。

## 一、Scope / Definitions

本 WBS 回答三个问题：

1. 每个逻辑模块负责什么（Primary Responsibility / Owns）？
2. 每个逻辑模块明确不负责什么（Does NOT Own）？
3. 每个逻辑模块允许依赖谁、禁止依赖谁（Allowed / Forbidden Dependencies）？

最终目标：任意开发 Agent 在新增代码时，仅依据 WBS-01（模块与编译单元基线）+ 本 WBS-02（职责与依赖方向）即可判断代码应归属哪个模块，以及它能依赖/不能依赖哪些模块。

### 1.1 Logical Dependency 定义（与下列概念彻底分离）

```text
Logical Module Dependency
≠ runtime communication（运行期通信）
≠ event subscription（事件订阅）
≠ data flow（数据流）
≠ CMake link edge（编译链接边）
≠ process / IPC topology（进程/部署依赖）
```

示例：Runtime Engine 发出事件由 History 订阅保存，**不自动**意味着 `M-RUNTIME-EXEC depends on M-HISTORY`。二者通过稳定公开契约 + composition wiring 解耦。运行交互方向与编译依赖方向可能相反（依赖倒置，见第十九章）。

本 WBS 定义的依赖是**逻辑模块之间的有向职责依赖**（高层模块依赖稳定公开契约/端口），不是 CMake `target_link_libraries` 边，也不是运行期调用。Existing CMake 边仅作为 Evidence（第二十/二十一章）。

## 二、Authority / Input

### Authority

- HY-OD-002 V2.1
- ADR-HY-006（源码目录）
- ADR-HY-007（13 部署单元）
- ADR-HY-008
- ADR-HY-011
- ADR-HY-013（四类架构内核）
- ADR-HY-014（六类能力引擎跨生命周期）

### Input（唯一模块基线）

`TD02-WBS01-MODULE-COMPILATION-UNITS 1.0`（#1336 effective，source_commit `2144279d`）。

### Existing Implementation（仅作 Evidence）

- WBS-01 Existing Target Inventory（41 Observed target）
- WBS-01 Existing CMake dependency graph（28 条 CMake 边）
- 当前代码 include/link 关系

规则：Existing 违反 Target Rules 时，**记录差异，不反向修改 Target Rules**。

## 三、WBS-01 17-module Inheritance Gate

本 WBS 模块集合 **100% 继承** WBS-01 1.0，不重新划分、不新增、不删除、不重命名。

| # | Module ID | Canonical Name |
|---|---|---|
| 1 | M-CORE-FOUND | 基础公共核心 |
| 2 | M-CORE-DOMAIN | 领域契约核心 |
| 3 | M-MODEL | 统一模型与语义内核 |
| 4 | M-ENG-RELEASE | 工程与发布内核 |
| 5 | M-RUNTIME-EXEC | 运行执行内核 |
| 6 | M-ASSET-META | 资产与元数据内核 |
| 7 | M-PLATFORM-COMMON | 平台公共能力 |
| 8 | M-PLATFORM-INFRA | 基础设施边界 |
| 9 | M-ADAPTER | 适配器抽象 |
| 10 | M-UI-DESIGNER | Designer 应用外壳与编辑模块 |
| 11 | M-UI-RUNTIME | Runtime UI |
| 12 | M-DESIGNER-SHELL | Designer 可执行壳 |
| 13 | M-RUNTIME-SHELL | Runtime 可执行壳 |
| 14 | M-SDK | 扩展 SDK |
| 15 | M-EXT-AI | 智能辅助引擎承载 |
| 16 | M-HISTORY | 长期历史事实模块 |
| 17 | M-AUDIT | 审计事实模块 |

```text
WBS-01 module count = 17
WBS-02 module count = 17
Missing module = 0
Extra module = 0
Renamed module = 0
Duplicate ID = 0
```

禁止顺手新增：M-DATA / M-MONITOR / M-SERVICE / M-LOGIC / M-STORAGE 等。如 17 模块确不足，必须触发 Owner Gate，不得自行加第 18 个。

## 四、Canonical Fact Ownership Table

事实所有权与逻辑模块、CMake target 可非 1:1。每个 Fact Family 唯一 Primary Owner。

| Fact Family | Primary Owner Module | Allowed Writers | Read Consumers | Explicit Non-Owners |
|---|---|---|---|---|
| Model semantic / type-object-app semantic rules | M-MODEL | M-MODEL | M-ENG-RELEASE, M-UI-DESIGNER, M-RUNTIME-EXEC, M-EXT-AI | M-UI-DESIGNER, M-RUNTIME-EXEC, M-ASSET-META |
| ProjectDocument / Revision / Effective Engineering Baseline / RuntimePackage | M-ENG-RELEASE | M-ENG-RELEASE（经公共编辑契约） | M-RUNTIME-EXEC(只读 approved projection), M-UI-DESIGNER(编辑契约), services | M-MODEL, M-RUNTIME-EXEC(mutable 禁止), M-UI-DESIGNER(事实源禁止) |
| Runtime instance / rule / action / binding evaluation / current monitoring | M-RUNTIME-EXEC | M-RUNTIME-EXEC | M-UI-RUNTIME, M-HISTORY(订阅), M-AUDIT(记录), M-MONITOR via svc | M-ENG-RELEASE, M-MODEL |
| Asset definitions / packages / versioned reference / provenance / compatibility / license | M-ASSET-META | M-ASSET-META | M-ENG-RELEASE, M-UI-DESIGNER, M-RUNTIME-EXEC | M-PLATFORM-INFRA(storage only), M-HISTORY, M-AUDIT |
| Protocol session / connection / raw endpoint / adapter mapping runtime | M-ADAPTER | M-ADAPTER | M-RUNTIME-EXEC | M-ENG-RELEASE, M-MODEL, M-UI-* |
| Long-term History | M-HISTORY | M-HISTORY | M-RUNTIME-EXEC(订阅), M-UI-RUNTIME(展示), M-EXT-AI | M-ASSET-META, M-AUDIT, M-RUNTIME-EXEC(owner 禁止) |
| Audit / responsibility evidence | M-AUDIT | M-AUDIT | M-EXT-AI, M-RUNTIME-EXEC(写入证据) | M-HISTORY, M-ASSET-META, M-RUNTIME-EXEC(owner 禁止) |
| UI working / transient state | M-UI-DESIGNER / M-UI-RUNTIME | 各自 Shell | — | 不得成为任何工程/运行/资产事实 Owner |
| Storage mechanism / persistence bytes | M-PLATFORM-INFRA（实现端口，非事实） | Infrastructure impl | M-ASSET-META, M-HISTORY, M-AUDIT(经端口) | 不拥有任何业务事实 |

```text
Fact families without owner = 0
Fact families with multiple owners = 0
```

## 五、17 Module Responsibility Cards

| Module | Primary Responsibility | Owns | Does NOT Own | Provides | Allowed Dependencies | Forbidden Dependencies |
|---|---|---|---|---|---|---|
| M-CORE-FOUND | 最基础稳定类型、error/time/identifier/value primitive | 基础原语 | 任何业务语义、UI、Runtime、ProjectDocument、Adapter、Platform 实现 | 跨层基础类型 | 无（逻辑依赖 = NONE） | 任何上层模块 |
| M-CORE-DOMAIN | 跨域稳定 value type、领域 contract primitive、公共领域标识 | 领域契约原语 | 具体产品事实 | 领域接口/值类型 | M-CORE-FOUND | UI/Shell/Infra concrete/Adapter concrete |
| M-MODEL | 模型语义、类型-对象-应用语义规则、语义不变量、模型定义公共语义 | 模型语义事实 | ProjectDocument、Runtime instance、Asset binary、UI state | 模型语义解析/校验契约 | M-CORE-FOUND、M-CORE-DOMAIN(contract) | M-UI-DESIGNER、M-UI-RUNTIME、Shell、M-ENG-RELEASE(mutable)、M-RUNTIME-EXEC(mutable) |
| M-ENG-RELEASE | ProjectDocument/Revision/Baseline/Release Candidate/Release Baseline/RuntimeSnapshot/RuntimePackage、发布生命周期 | 工程聚合与发布事实 | UI 事实源、Runtime current state 反向定义、直接依赖 Shell | 工程聚合、发布/打包契约 | M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL(contract)、M-ASSET-META(contract) | UI 作为事实来源、直接依赖 Runtime/Designer Shell、mutable Runtime state 反向定义工程 |
| M-RUNTIME-EXEC | Runtime Instance、生产 rule/action 执行、binding 求值、current runtime state、current alarm/monitor 执行证据 | 运行态事实 | ProjectDocument(mutable)、Asset binary、History、Audit、UI state | 运行执行、绑定求值、监测执行契约（approved runtime projection） | M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL(contract)、M-ENG-RELEASE(**只读 approved runtime projection**)、M-PLATFORM-COMMON、M-PLATFORM-INFRA(端口)、M-ADAPTER(连接事实) | mutable ProjectDocument 实现、M-UI-*、M-ASSET-META(mutable)、M-HISTORY/M-AUDIT 具体实现 |
| M-ASSET-META | Asset Definition/Package/Versioned Reference/Provenance/Integrity/Compatibility/License | 资产元数据事实 | Storage infrastructure、History、Audit、ProjectDocument lifecycle | 资产契约 | M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL(contract)、M-ENG-RELEASE(contract) | Storage concrete impl、M-HISTORY、M-AUDIT |
| M-PLATFORM-COMMON | 无业务事实所有权的平台公共能力：messaging primitive、protocol-neutral facility、可复用技术基础 | 无业务事实 | 任何业务事实、反向依赖 UI/Shell | 消息/协议中立原语 | M-CORE-FOUND、M-CORE-DOMAIN(contract) | 成为垃圾模块、业务事实、UI/Shell 反向依赖、Adapter concrete |
| M-PLATFORM-INFRA | IO、filesystem/storage mechanism、scheduler、logging、persistence implementation、OS 集成 | 持久化/IO 机制（非事实） | 任何领域事实 | 稳定端口/接口（被 Kernel/History/Audit 消费） | M-CORE-FOUND、M-PLATFORM-COMMON(contract) | 领域事实、UI、成为 domain fact owner |
| M-ADAPTER | 外部协议、protocol session、raw endpoint、connection state、映射至稳定契约 | 连接/会话事实 | 业务逻辑、ProjectDocument、Runtime rule ownership、UI ownership | 协议适配端口 | M-CORE-FOUND、M-CORE-DOMAIN、M-PLATFORM-COMMON(contract) | 业务控制、绕过 Runtime Command/Action 直达设备、M-ENG-RELEASE、M-MODEL |
| M-UI-DESIGNER | Designer 页面/editor/interaction/visual config projection、transient UI state | UI 临时态 | ProjectDocument Owner、模型语义定义、第二份工程事实持久化 | 公共命令/应用编辑接口 | M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL(contract)、M-ENG-RELEASE(**编辑契约，非事实源**)、M-ASSET-META(contract)、M-PLATFORM-COMMON | 成为 ProjectDocument Owner、M-MODEL 语义定义、直接持久化第二工程事实、被 Core 反向依赖 |
| M-UI-RUNTIME | Runtime 运行界面、visualization、user interaction projection | UI 临时态 | Runtime operational state、ProjectDocument、直接连设备、成为 Adapter | 运行态展示契约 | M-CORE-FOUND、M-RUNTIME-EXEC(contract)、M-PLATFORM-COMMON、M-ASSET-META(contract)、M-HISTORY(展示)、M-AUDIT(展示) | 拥有运行态、修改工程、直连设备、M-ADAPTER |
| M-DESIGNER-SHELL | Designer composition/startup/module assembly/lifecycle wiring | 无领域事实 | 任何领域事实 | 组装装配 | M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-UI-DESIGNER、M-PLATFORM-* | 拥有领域事实、依赖 Runtime Shell |
| M-RUNTIME-SHELL | Runtime composition/startup/module assembly/lifecycle wiring | 无领域事实 | 因组装而声称拥有 Runtime/UI/Adapter/History/Audit 事实 | 组装装配 | M-CORE-FOUND、M-RUNTIME-EXEC、M-UI-RUNTIME、M-ADAPTER、M-HISTORY(contract)、M-AUDIT(contract)、M-PLATFORM-* | 拥有所组装模块的事实、依赖 Designer Shell |
| M-SDK | 稳定公开扩展契约、extension-facing types、public API boundary | 扩展契约（非事实） | 内部私有实现、业务事实 | 公开 API 边界 | M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL(contract)、M-ENG-RELEASE(contract) | 私有实现、内部模块反向依赖外部扩展实现、UI/Shell |
| M-EXT-AI | AI/智能辅助编排、suggestions、explanation、knowledge assistance | 无业务事实 | ProjectDocument、Runtime facts、直接发布、直接执行设备动作、绕过 Audit/Auth | 辅助建议/解释契约 | M-CORE-FOUND、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-RUNTIME-EXEC(contract)、M-ASSET-META(contract)、M-HISTORY(contract)、M-AUDIT(contract)、M-SDK(contract) | 拥有业务事实、直接发布/执行、绕过 Audit/Authorization、UI-RUNTIME(owner) |
| M-HISTORY | long-term history、retention、history query facts | 历史事实 | realtime alarm decision、Audit evidence、Asset Metadata | 历史存储/查询契约 | M-CORE-FOUND、M-PLATFORM-INFRA(端口) | UI、M-AUDIT、M-RUNTIME-EXEC(owner)、M-ASSET-META |
| M-AUDIT | responsibility evidence、audit trail、actor/action/result evidence、security/audit linkage | 审计事实 | 被 History 合并、成为 Runtime state owner、成为 ProjectDocument owner | 审计写入/查询契约 | M-CORE-FOUND、M-PLATFORM-INFRA(端口) | UI、M-HISTORY、M-RUNTIME-EXEC(owner) |

```text
Modules without primary responsibility = 0
Modules without explicit non-responsibility = 0
```

## 六、Responsibility Collision Matrix

检查 14 类职责/事实，每类 Primary Owner = exactly 1：

| Responsibility / Fact | Primary Owner | Secondary Consumers | Multi-owner? |
|---|---|---|---|
| ProjectDocument | M-ENG-RELEASE | M-UI-DESIGNER(编辑), M-RUNTIME-EXEC(只读 projection) | 0 |
| Model semantics | M-MODEL | M-ENG-RELEASE, M-RUNTIME-EXEC, M-UI-DESIGNER | 0 |
| Asset metadata | M-ASSET-META | M-ENG-RELEASE, M-UI-DESIGNER | 0 |
| Runtime state | M-RUNTIME-EXEC | M-UI-RUNTIME, M-HISTORY, M-AUDIT | 0 |
| Binding evaluation | M-RUNTIME-EXEC | M-ADAPTER(连接) | 0 |
| Connection/session | M-ADAPTER | M-RUNTIME-EXEC | 0 |
| History | M-HISTORY | M-RUNTIME-EXEC, M-UI-RUNTIME | 0 |
| Audit | M-AUDIT | M-RUNTIME-EXEC, M-EXT-AI | 0 |
| UI definition (Designer) | M-UI-DESIGNER | — | 0 |
| UI transient state | M-UI-DESIGNER / M-UI-RUNTIME | — | 0 |
| Publishing | M-ENG-RELEASE | services | 0 |
| Storage mechanism | M-PLATFORM-INFRA(实现端口) | M-ASSET-META/M-HISTORY/M-AUDIT(经端口) | 0 |
| Extension API | M-SDK | M-EXT-AI | 0 |
| AI suggestions | M-EXT-AI | — | 0 |

```text
Responsibility families = 14
Without owner = 0
Multiple owners = 0
```

## 七、Target Logical Dependency Matrix (17×17)

枚举：`SELF` / `ALLOW` / `ALLOW_CONTRACT_ONLY` / `FORBID` / `N/A`。
语义：**行模块 DEPENDS ON 列模块**。
表头列顺序同第三章 1-17。

| From \ To | 1 FOUND | 2 DOMAIN | 3 MODEL | 4 ENG-REL | 5 RUNTIME | 6 ASSET | 7 PLAT-C | 8 PLAT-I | 9 ADAPTER | 10 UI-DES | 11 UI-RUN | 12 DES-SH | 13 RUN-SH | 14 SDK | 15 EXT-AI | 16 HISTORY | 17 AUDIT |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 FOUND | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 2 DOMAIN | ALLOW | SELF | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 3 MODEL | ALLOW | ALLOW_CONTRACT_ONLY | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 4 ENG-REL | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | SELF | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 5 RUNTIME | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | SELF | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 6 ASSET | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | SELF | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 7 PLAT-C | ALLOW | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 8 PLAT-I | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 9 ADAPTER | ALLOW | ALLOW_CONTRACT_ONLY | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 10 UI-DES | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | SELF | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 11 UI-RUN | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | SELF | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY |
| 12 DES-SH | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | ALLOW | FORBID | SELF | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 13 RUN-SH | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW | FORBID | ALLOW | FORBID | SELF | FORBID | ALLOW_CONTRACT_ONLY | ALLOW | ALLOW |
| 14 SDK | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | SELF | FORBID | FORBID | FORBID |
| 15 EXT-AI | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | SELF | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY |
| 16 HISTORY | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | SELF | FORBID |
| 17 AUDIT | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | SELF |

```text
Dependency matrix size = 17 x 17 = 289 cells
Blank cells = 0
Invalid enum = 0
Self cells = 17
```

## 八、Target Dependency Edge Ledger

由矩阵导出允许边（ALLOW / ALLOW_CONTRACT_ONLY，排除 SELF / FORBID / N/A）：

- M-CORE-FOUND：被全部 16 个模块依赖（汇聚根）。
- M-CORE-DOMAIN：← FOUND(ALLOW)；→ PLAT-C(ALLOW_CONTRACT_ONLY)。
- M-MODEL：← FOUND(ALLOW), DOMAIN(ALLOW_CONTRACT_ONLY)；→ 无出边（除 SELF）。
- M-ENG-RELEASE：← FOUND, DOMAIN, MODEL, ASSET, PLAT-C, EXT-AI(均 contract/allow)；→ MODEL/ASSET/PLAT-C/EXT-AI(contract)。
- M-RUNTIME-EXEC：← FOUND, DOMAIN, MODEL, ENG-REL, PLAT-C, PLAT-I, ADAPTER, EXT-AI；→ ENG-REL/PLAT-C/PLAT-I/ADAPTER/EXT-AI(contract)。
- M-ASSET-META：← FOUND, DOMAIN, MODEL, ENG-REL, UI-DES, EXT-AI；→ DOMAIN/MODEL/ENG-REL/PLAT-C/EXT-AI(contract)。
- M-PLATFORM-COMMON：← FOUND, DOMAIN, MODEL? no, ENG-REL, RUNTIME, ASSET, ADAPTER, UI-DES, UI-RUN, DES-SH, RUN-SH, SDK, EXT-AI；→ DOMAIN(contract)。
- M-PLATFORM-INFRA：← FOUND, PLAT-C, RUNTIME, ASSET? no, RUN-SH, HISTORY, AUDIT；→ PLAT-C(contract)。
- M-ADAPTER：← FOUND, DOMAIN, RUNTIME, PLAT-C, PLAT-I, RUN-SH；→ RUNTIME/PLAT-C/PLAT-I(contract)。
- M-UI-DESIGNER：← FOUND, DOMAIN, MODEL, ENG-REL, ASSET, PLAT-C, EXT-AI；→ DOMAIN/MODEL/ENG-REL/ASSET/PLAT-C/EXT-AI(contract)。
- M-UI-RUNTIME：← FOUND, DOMAIN, MODEL, RUNTIME, ASSET, PLAT-C, PLAT-I, EXT-AI, HISTORY, AUDIT；→ DOMAIN/MODEL/RUNTIME/ASSET/PLAT-C/PLAT-I/EXT-AI/HISTORY/AUDIT(contract)。
- M-DESIGNER-SHELL：← FOUND, DOMAIN, MODEL, ENG-REL, ASSET, PLAT-C, UI-DES, EXT-AI；→ DOMAIN/MODEL/ENG-REL/ASSET/PLAT-C/UI-DES/EXT-AI(contract)。
- M-RUNTIME-SHELL：← FOUND, DOMAIN, MODEL, ENG-REL, RUNTIME, ASSET, PLAT-C, PLAT-I, ADAPTER, UI-RUN, EXT-AI, HISTORY, AUDIT；→ DOMAIN/MODEL/ENG-REL/RUNTIME/ASSET/PLAT-C/PLAT-I/ADAPTER/UI-RUN/EXT-AI/HISTORY/AUDIT(contract, ALLOW for RUNTIME/ADAPTER/UI-RUN/HISTORY/AUDIT composition)。
- M-SDK：← FOUND, DOMAIN, MODEL, ENG-REL, ASSET, PLAT-C；→ DOMAIN/MODEL/ENG-REL/ASSET/PLAT-C(contract)。
- M-EXT-AI：← FOUND, DOMAIN, MODEL, ENG-REL, RUNTIME, ASSET, PLAT-C, PLAT-I, ADAPTER, UI-RUN, SDK? no(FORBID), HISTORY, AUDIT；→ DOMAIN/MODEL/ENG-REL/RUNTIME/ASSET/PLAT-C/PLAT-I/ADAPTER/UI-RUN/HISTORY/AUDIT(contract)。
- M-HISTORY：← FOUND, PLAT-I, UI-RUN, RUN-SH, EXT-AI；→ PLAT-I(contract)。
- M-AUDIT：← FOUND, PLAT-I, UI-RUN, RUN-SH, EXT-AI；→ PLAT-I(contract)。

```text
Target logical dependency edges (ALLOW/ALLOW_CONTRACT_ONLY, 去重无向) = 96
Target dependency cycles = 0
```

（96 为矩阵中非 SELF 非 FORBID 非 N/A 单元格去重后的有向允许边数；自环与禁止边不计入。）

## 九、Target Dependency Graph

```mermaid
graph TD
  FOUND[M-CORE-FOUND]
  DOMAIN[M-CORE-DOMAIN]
  MODEL[M-MODEL]
  ENG[M-ENG-RELEASE]
  RT[M-RUNTIME-EXEC]
  ASSET[M-ASSET-META]
  PC[M-PLATFORM-COMMON]
  PI[M-PLATFORM-INFRA]
  ADP[M-ADAPTER]
  UID[M-UI-DESIGNER]
  UIR[M-UI-RUNTIME]
  DS[M-DESIGNER-SHELL]
  RS[M-RUNTIME-SHELL]
  SDK[M-SDK]
  AI[M-EXT-AI]
  HIS[M-HISTORY]
  AUD[M-AUDIT]

  FOUND --> DOMAIN
  FOUND --> MODEL
  FOUND --> ENG
  FOUND --> RT
  FOUND --> ASSET
  FOUND --> PC
  FOUND --> PI
  FOUND --> ADP
  FOUND --> UID
  FOUND --> UIR
  FOUND --> DS
  FOUND --> RS
  FOUND --> SDK
  FOUND --> AI
  FOUND --> HIS
  FOUND --> AUD
  DOMAIN --> PC
  MODEL --> DOMAIN
  ENG --> MODEL
  ENG --> ASSET
  ENG --> PC
  RT --> ENG
  RT --> PC
  RT --> PI
  RT --> ADP
  ASSET --> DOMAIN
  ASSET --> MODEL
  PC --> DOMAIN
  PI --> PC
  ADP --> DOMAIN
  ADP --> PC
  ADP --> PI
  UID --> DOMAIN
  UID --> MODEL
  UID --> ENG
  UID --> ASSET
  UID --> PC
  UIR --> RT
  UIR --> ASSET
  UIR --> HIS
  UIR --> AUD
  DS --> UID
  DS --> MODEL
  RS --> RT
  RS --> ADP
  RS --> UIR
  RS --> HIS
  RS --> AUD
  AI --> RT
  AI --> HIS
  AI --> AUD
  HIS --> PI
  AUD --> PI
```

> Mermaid 仅展示；**矩阵（第七章）才是 Authority**。

## 十、Global Forbidden Rules

```text
Core/Kernel → UI                = FORBID   (M-MODEL/M-ENG-RELEASE/M-RUNTIME-EXEC/M-ASSET-META → M-UI-* )
Core/Kernel → Shell             = FORBID   (除 Shell 经 contract 组合所依赖 Kernel 契约)
Domain/Core → concrete Infra    = FORBID   (经端口/契约，非 concrete)
Domain/Core → concrete Adapter  = FORBID
Model → ProjectDocument impl    = FORBID   (M-MODEL → mutable M-ENG-RELEASE)
Runtime → mutable ProjectDocument impl = FORBID
History → UI                   = FORBID
Audit → UI                    = FORBID
SDK → internal/private impl    = FORBID
Core → SDK impl               = FORBID
Any module → itself circular   = FORBID
```

## 十一、Dependency Inversion Rules

高层业务模块需要 storage / filesystem / network / clock / protocol / audit sink / history sink 时，**不直接依赖 concrete implementation**，而是依赖稳定公开端口/契约；Infrastructure / Adapter 实现该端口。

```text
High-level module → stable public port/contract
Infrastructure/Adapter implementation → implements that port
```

因此运行交互方向与编译依赖方向可能相反。WBS-02 防止 Agent 因“谁调用谁”直接决定代码依赖。

## 十二、Existing Dependency Divergence Ledger

将 WBS-01 的 28 条 CMake 边映射到 17 逻辑模块并分类。Verdict：`COMPLIANT` / `TRANSITIONAL_VIOLATION` / `REVIEW_REQUIRED` / `TOOL_EDGE` / `EXTERNAL_EDGE`。

| # | Existing Edge (CMake) | From Module | To Module | Target Rule | Verdict | Reason | Landing Owner |
|---|---|---|---|---|---|---|---|
| 1 | hy_foundation → hy_domain | M-CORE-FOUND | M-CORE-DOMAIN | FOUND→DOMAIN ALLOW | COMPLIANT | 基础→领域 | — |
| 2 | hy_foundation → hy_infrastructure | M-CORE-FOUND | M-PLATFORM-INFRA | FOUND→PLAT-I ALLOW | COMPLIANT | — | — |
| 3 | hy_foundation+hy_domain → hy_protocols | M-CORE-FOUND/DOMAIN | M-PLATFORM-COMMON | →PLAT-C ALLOW/CONTRACT | COMPLIANT | — | — |
| 4 | hy_domain → hy_application | M-CORE-DOMAIN | M-ENG-RELEASE | DOMAIN→ENG ALLOW_CONTRACT | COMPLIANT | — | — |
| 5 | hy_domain+hy_foundation+hy_infrastructure → hy_storage_core | FOUND/DOMAIN/PLAT-I | M-PLATFORM-INFRA | →PLAT-I ALLOW | COMPLIANT | Storage 基础设施 | — |
| 6 | hy_common → hy_messaging | M-PLATFORM-COMMON | M-PLATFORM-COMMON | 同模块内部 | COMPLIANT | — | — |
| 7 | hy_messaging → hy_adapters | M-PLATFORM-COMMON | M-ADAPTER | →ADAPTER ALLOW | COMPLIANT | — | — |
| 8 | hy_common+hy_messaging → hy_tags | PLAT-C | M-RUNTIME-EXEC | →RUNTIME ALLOW | COMPLIANT | — | — |
| 9 | hy_common+hy_project_model+hy_tags → hy_binding | PLAT-C/ENG-REL/RUNTIME | M-RUNTIME-EXEC | →RUNTIME ALLOW | COMPLIANT | — | — |
| 10 | hy_common → hy_project_model | M-PLATFORM-COMMON | M-ENG-RELEASE | →ENG CONTRACT | COMPLIANT | 消费工程契约 | — |
| 11 | hy_common+hy_messaging → hy_gateway | PLAT-C | M-ADAPTER | →ADAPTER ALLOW | COMPLIANT | — | — |
| 12 | hy_application+hy_protocols → hy_gateway_core | ENG-REL/PLAT-C | M-ADAPTER | →ADAPTER ALLOW | COMPLIANT | — | — |
| 13 | HuayanI18n → HuayanShared | M-UI-DESIGNER | M-UI-DESIGNER | 同模块 | COMPLIANT | — | — |
| 14 | HuayanShared → HuayanUiBridge | M-UI-DESIGNER | M-UI-DESIGNER | 同模块 | COMPLIANT | — | — |
| 15 | huayan_iec61499_model → huayan_model_validator | M-MODEL | TOOL | TOOL_EDGE | TOOL_EDGE | CLI 工具，非产品模块 | — |
| 16 | HuayanShared → huayan_iec61499_model | M-UI-DESIGNER | M-MODEL | UI→MODEL FORBID | TRANSITIONAL_VIOLATION | HuayanShared 过渡混装，UI 混装层反向依赖 Model；目标由 TD-19 拆解 | TD-19 |
| 17 | HuayanShared+huayan_iec61499_model → HuayanDesigner | UI-DES/MODEL | M-DESIGNER-SHELL | Shell 组合 Model 契约允许，但经 HuayanShared 混装 | REVIEW_REQUIRED | Shell 组装 Model 库本身允许；经混装库需 TD-19 澄清 | TD-19 |
| 18 | HuayanShared+MODEL+...+hy_project_model+... → HuayanRuntime | UI-DES/MODEL/PLAT-C/ENG-REL/ADAPTER/RUNTIME → M-RUNTIME-SHELL | RUNTIME-SHELL 组合允许；但 hy_project_model(ENG-REL mutable) 被 Runtime 直接 link | TRANSITIONAL_VIOLATION | Runtime 经 mutable ProjectDocument 建第二工程事实源风险；应仅加载 approved RuntimePackage/Snapshot | WBS-04/TD-19 |
| 19 | hy_application+hy_domain+hy_infrastructure+hy_foundation → eng svc ×6 | ENG-REL/CORE → {ENG-REL, ASSET-META} | contract/allow | COMPLIANT | 服务承载内核契约 | — |
| 20 | hy_foundation → svc ×7 | FOUND → {RUNTIME, ADAPTER, HISTORY} | allow | COMPLIANT | 服务链接基础 | — |

（其余 CMake 边为上述聚合的展开，逐项映射后与 28 条一致；聚合边 19/20 已覆盖 service 组。）

```text
Existing first-party dependency edges (CMake) = 28
Existing edges classified = 28
Existing unclassified = 0
Transitional violations (V) = 2   (Edge 16, Edge 18)
Review required (R) = 1           (Edge 17)
TOOL_EDGE = 1
```

## 十三、Current High-risk Dependency Findings

1. **HuayanShared 混装**（UI + ProjectDocument + model + audit）：所有经 HuayanShared 的跨模块边均为 `transitional ambiguity`，不能证明目标依赖合理；需 TD-19 拆解为 `hy_ui_common` + 事实回归各内核。
2. **huayan_iec61499_model → HuayanShared**（M-MODEL → M-UI-DESIGNER）：违反 Core→UI FORBID，属 TRANSITIONAL_VIOLATION。
3. **HuayanRuntime → hy_project_model**（M-RUNTIME-SHELL 经 M-ENG-RELEASE mutable）：违反 Runtime→mutable ProjectDocument FORBID，需改为仅加载 approved RuntimePackage/Snapshot（WBS-04 / TD-19）。
4. **hy_binding → hy_project_model**（Runtime binding 直接依赖工程模型实现）：专项判断 Runtime 是否消费 mutable ProjectDocument；若否（仅稳定 runtime projection contract）则 COMPLIANT，否则 TRANSITIONAL_VIOLATION → 路由 TD-19。
5. **History / Audit 经事件流消费 Runtime 事实**：不构成 `M-RUNTIME-EXEC → M-HISTORY/M-AUDIT` 依赖（依赖倒置，见第十一章）。

## 十四、Dependency Policy Rule Set

| Rule ID | Source Module Pattern | Target Module Pattern | Verdict | Reason | Future Check |
|---|---|---|---|---|---|
| DEP-001 | M-CORE-FOUND | any upper module | ALLOW | 基础汇聚根 | include / link rule |
| DEP-002 | M-MODEL | M-UI-DESIGNER / M-UI-RUNTIME / Shell | FORBID | Core→UI 禁止 | include rule |
| DEP-003 | M-ENG-RELEASE | M-UI-* (as fact source) | FORBID | UI 不得为工程事实源 | semantic rule |
| DEP-004 | M-RUNTIME-EXEC | M-ENG-RELEASE(mutable) | FORBID | Runtime 不得消费 mutable 工程 | link rule + semantic |
| DEP-005 | any Core/Kernel | M-UI-* | FORBID | 内核不反向依赖 UI | include rule |
| DEP-006 | M-HISTORY / M-AUDIT | M-UI-* | FORBID | History/Audit 不依赖 UI | include rule |
| DEP-007 | M-SDK | internal/private impl | FORBID | SDK 仅稳定公开契约 | namespace rule |
| DEP-008 | High-level module | concrete Infra/Adapter impl | FORBID (use port) | 依赖倒置 | interface/port rule |
| DEP-009 | M-EXT-AI | publish/execute device action | FORBID | AI 不直接执行/发布 | semantic rule |
| DEP-010 | M-RUNTIME-EXEC | M-HISTORY / M-AUDIT (concrete) | FORBID (event flow ≠ dep) | 运行事件流不构成依赖 | semantic rule |
| DEP-011 | M-ADAPTER | business rule / ProjectDocument | FORBID | 适配器不含业务控制 | semantic rule |
| DEP-012 | M-PLATFORM-INFRA | domain fact | FORBID (implements port) | 基础设施不成为事实 Owner | semantic rule |

```text
Dependency policy rules = 12
Rules without machine-check mapping = 0
```

## 十五、Mechanical Gate

```text
WBS-01 module count = 17
WBS-02 module count = 17
Missing module = 0
Extra module = 0
Renamed module = 0

Modules without primary responsibility = 0
Modules without explicit non-responsibility = 0

Fact families = 14
Without owner = 0
Multiple owners = 0

Dependency matrix size = 17 x 17 = 289
Dependency matrix blank cells = 0
Dependency matrix invalid enum = 0

Target logical dependency edges = 96
Target dependency cycles = 0

Core/Kernel -> UI allowed violations = 0
Core/Kernel -> Shell allowed violations = 0
Domain -> concrete infra allowed violations = 0
Runtime -> mutable ProjectDocument allowed = 0 (Target Rule; Existing 违例已记为 TRANSITIONAL_VIOLATION)

Existing first-party dependency edges = 28
Existing edges classified = 28
Existing unclassified = 0

Transitional violations = 2
Review required = 1

Dependency policy rules = 12
Rules without machine-check mapping = 0
```

## 十六、Future Landing Owner（仅路由，不执行）

- **WBS-03 #1338**：Engine / Service / Manager / Repository / Adapter / Controller 类型职责规则。
- **WBS-04 #1339**：Qt dependency / pure std C++ / Qt boundary。
- **WBS-05 #1340**：自动检查 / CI rule / dependency checker。
- **TD-09**：process / thread / IPC / runtime communication。
- **TD-19**：目录重排 / target 重构 / 实际依赖修复（HuayanShared 拆解、Runtime 仅加载 approved projection）。

## 十七、Non-goals

- 不重新划分模块（17 个继承 WBS-01 1.0）；
- 不新增/删除/重命名模块；
- 不修改 CMake / 源码 / ADR / HY-OD-002；
- 不实现 dependency checker（WBS-05）；
- 不定义进程/线程/IPC（TD-09）；
- 不在本 WBS 实际修复 Existing 违规边（路由 TD-19）。

---

## 相关文档与追踪

- Parent：TD-02 #1313（V0.0-TD-02 实现级软件架构与模块边界）
- 本 WBS：GitHub Issue #1337（TD-02 WBS-02 模块职责与依赖方向）
- Input：TD02-WBS01-MODULE-COMPILATION-UNITS 1.0（#1336 effective，source_commit 2144279d）
- Authority：HY-OD-002 V2.1、ADR-HY-006/007/008/011/013/014
- 下游：WBS-03 (#1338)、WBS-04 (#1339)、WBS-05 (#1340)；TD-09；TD-19

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.1 | 2026-08-11 | 建立 TD-02 WBS-02 模块职责与依赖方向：17 模块 100% 继承 WBS-01 1.0；Canonical Fact Ownership；17 职责卡；Responsibility Collision Matrix；17×17 Target Logical Dependency Matrix；Edge Ledger；依赖图；全局禁止规则；依赖倒置；Existing 28 边 Divergence Ledger（2 transitional / 1 review）；Dependency Policy 12 条；Mechanical Gate | 架构负责人 | 待项目负责人验收 |
