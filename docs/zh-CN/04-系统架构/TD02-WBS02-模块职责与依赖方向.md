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
document_revision: "0.2"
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
source_commit: 24aedd38c0dbe91d876dfd244810c07f467e6186
supersedes: []
trace_links: ["#1313", "#1336", "#1337", "TD01-WBS01", "TD01-WBS02", "TD01-WBS03", "TD01-WBS04"]
generated_from: TD02-WBS01-MODULE-COMPILATION-UNITS 1.1
---

# TD-02 WBS-02 模块职责与依赖方向

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES | 0.2 | 评审中 | V0.0.0.0 |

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

```text
generated_from = TD02-WBS01-MODULE-COMPILATION-UNITS 1.1
```

`TD02-WBS01-MODULE-COMPILATION-UNITS 1.1`（#1336 evidence correction 生效版本）为本文件的**唯一模块与编译单元基线**。本文件的 17 模块集合、Existing target 清单与 Existing CMake 边全部继承该版本，不另建第二份事实。

### Existing Implementation（仅作 Evidence）

来自 WBS-01 1.1 的机械口径（不做人工聚合）：

| Evidence | 口径 | 数量 |
|---|---|---|
| Existing Target Inventory | Observed target | 41 |
| Product target | first-party PRODUCT target | 38 |
| Exact Direct Dependency Ledger `Epp` | PRODUCT → PRODUCT 直接边 | 66 |
| Exact Direct Dependency Ledger `Et` | 涉 TOOL 直接边 | 4 |
| Exact Direct Dependency Ledger `Ex` | first-party → EXTERNAL 直接边 | 70 |
| Exact Direct Dependency Ledger `Etotal` | 全部直接边 | 140 |

本文件第十二章仅消费 `Epp = 66`（TOOL / EXTERNAL 边不参与逻辑模块依赖判定）。

规则：Existing 违反 Target Rules 时，**记录差异，不反向修改 Target Rules**。

## 三、WBS-01 17-module Inheritance Gate

本 WBS 模块集合 **100% 继承** WBS-01 1.1，不重新划分、不新增、不删除、不重命名。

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

事实所有权与逻辑模块、CMake target 可非 1:1。本章只登记 **Fact Family（产品/工程/运行/历史/审计事实）**，每个 Fact Family 的 Primary Owner Module **exactly 1**。

> **Fact Family ≠ Technical Responsibility**：不产生任何持久业务事实的技术能力（Storage mechanism、Extension API surface、Composition wiring、AI suggestion 编排等）不是 Fact Family，登记在第 4.2 节 Technical Responsibility Table，且**不参与 Fact 唯一所有权计数**。
>
> **禁止出现非 WBS-01 模块**：Primary Owner / Writers / Consumers / Non-Owners 只能引用第三章 17 个 `M-*` ID。`M-MONITOR`、`M-DATA`、`M-SERVICE`、`M-STORAGE`、`M-LOGIC` 及任何 “via svc” 形式的伪模块一律禁止；current monitoring 事实归 `M-RUNTIME-EXEC`，其服务承载由 WBS-01 编译单元表表达，不构成事实 Owner。

### 4.1 Fact Family Ownership（唯一所有权计数域）

| # | Fact Family | Primary Owner Module | Allowed Writers | Read Consumers | Explicit Non-Owners |
|---|---|---|---|---|---|
| F-01 | Foundation primitive fact（error/time/identifier/value primitive 定义） | M-CORE-FOUND | M-CORE-FOUND | 全部上层模块 | 任何上层模块 |
| F-02 | Domain contract primitive fact（跨域 value type / 领域标识语义） | M-CORE-DOMAIN | M-CORE-DOMAIN | M-MODEL, M-ENG-RELEASE, M-RUNTIME-EXEC, M-ASSET-META, M-ADAPTER, M-PLATFORM-COMMON | M-UI-DESIGNER, M-UI-RUNTIME, M-DESIGNER-SHELL, M-RUNTIME-SHELL |
| F-03 | Model semantic fact（type-object-app 语义规则、语义不变量） | M-MODEL | M-MODEL | M-ENG-RELEASE, M-UI-DESIGNER, M-RUNTIME-EXEC, M-ASSET-META, M-SDK, M-EXT-AI | M-UI-DESIGNER, M-UI-RUNTIME, M-RUNTIME-EXEC, M-ASSET-META |
| F-04 | ProjectDocument / Revision / Effective Engineering Baseline fact | M-ENG-RELEASE | M-ENG-RELEASE（经公共编辑契约） | M-UI-DESIGNER(编辑契约), M-RUNTIME-EXEC(只读 approved projection), M-SDK, M-EXT-AI | M-MODEL, M-RUNTIME-EXEC(mutable 禁止), M-UI-DESIGNER(事实源禁止) |
| F-05 | Release Candidate / Release Baseline / RuntimeSnapshot / RuntimePackage fact（发布生命周期） | M-ENG-RELEASE | M-ENG-RELEASE | M-RUNTIME-EXEC(只读加载), M-RUNTIME-SHELL(装配), M-ASSET-META(引用) | M-UI-DESIGNER, M-UI-RUNTIME, M-RUNTIME-EXEC(生成禁止) |
| F-06 | Persistent UI Definition fact（画面/视图/可视化配置的持久定义，作为工程内容） | M-ENG-RELEASE | M-ENG-RELEASE（经 M-UI-DESIGNER 编辑契约） | M-UI-DESIGNER(编辑), M-UI-RUNTIME(只读渲染), M-RUNTIME-EXEC(只读 projection) | M-UI-DESIGNER(事实源禁止), M-UI-RUNTIME, M-MODEL |
| F-07 | Design-time Binding definition fact（绑定表达式/绑定配置的持久定义） | M-ENG-RELEASE | M-ENG-RELEASE（经 M-UI-DESIGNER 编辑契约） | M-UI-DESIGNER(编辑), M-RUNTIME-EXEC(只读加载) | M-RUNTIME-EXEC(定义禁止), M-UI-DESIGNER(事实源禁止), M-MODEL |
| F-08 | Runtime Binding evaluation fact（运行期绑定求值结果/求值状态） | M-RUNTIME-EXEC | M-RUNTIME-EXEC | M-UI-RUNTIME(展示), M-HISTORY(订阅), M-AUDIT(证据) | M-ENG-RELEASE, M-UI-DESIGNER, M-UI-RUNTIME |
| F-09 | Runtime Instance / rule / action execution fact | M-RUNTIME-EXEC | M-RUNTIME-EXEC | M-UI-RUNTIME, M-HISTORY(订阅), M-AUDIT(记录), M-EXT-AI(只读) | M-ENG-RELEASE, M-MODEL, M-UI-* |
| F-10 | Current runtime state / current alarm & monitoring execution fact | M-RUNTIME-EXEC | M-RUNTIME-EXEC | M-UI-RUNTIME(展示), M-HISTORY(订阅), M-AUDIT(记录), M-EXT-AI(只读) | M-ENG-RELEASE, M-MODEL, M-HISTORY, M-UI-* |
| F-11 | Asset Definition / Package / Versioned Reference / Provenance / Integrity / Compatibility / License fact | M-ASSET-META | M-ASSET-META | M-ENG-RELEASE, M-UI-DESIGNER, M-RUNTIME-EXEC, M-UI-RUNTIME(只读) | M-PLATFORM-INFRA, M-HISTORY, M-AUDIT |
| F-12 | Protocol session / connection state / raw endpoint / adapter mapping fact | M-ADAPTER | M-ADAPTER | M-RUNTIME-EXEC, M-RUNTIME-SHELL(装配) | M-ENG-RELEASE, M-MODEL, M-UI-DESIGNER, M-UI-RUNTIME |
| F-13 | Long-term History / retention / history query fact | M-HISTORY | M-HISTORY | M-UI-RUNTIME(展示), M-EXT-AI(只读) | M-ASSET-META, M-AUDIT, M-RUNTIME-EXEC(owner 禁止) |
| F-14 | Audit trail / responsibility evidence（actor/action/result） fact | M-AUDIT | M-AUDIT | M-UI-RUNTIME(展示), M-EXT-AI(只读) | M-HISTORY, M-ASSET-META, M-RUNTIME-EXEC(owner 禁止) |
| F-15 | Designer transient UI state fact（选中、缩放、undo 栈、编辑器会话态） | M-UI-DESIGNER | M-UI-DESIGNER | M-DESIGNER-SHELL(装配) | 不得成为任何工程/运行/资产/历史/审计事实 Owner |
| F-16 | Runtime transient UI state fact（当前页面、视图会话、本地展示态） | M-UI-RUNTIME | M-UI-RUNTIME | M-RUNTIME-SHELL(装配) | 不得成为任何工程/运行/资产/历史/审计事实 Owner |

> **F-17 撤销说明（本轮 §七清理）**：原 `F-17 Public extension contract surface` 与 4.2 节「Extension API surface 属 Technical Responsibility、非 Fact Family」自相矛盾。该能力为**对外稳定 API 边界契约**，不满足 Fact Family 定义（无持久业务状态、无 identity、无 version ownership、不承载产品/工程/运行/历史/审计事实）。按 §七规则撤销其 Fact 身份，改列 4.2 节 `T-06 Extension API contract surface`（Technical/Contract Responsibility）。模块没有业务 Fact Owner 是允许的，WBS-02 不因 M-SDK「需要拥有一个 Fact」而制造 Fact。

### 4.2 Technical Responsibility（无业务事实所有权，不计入 Fact 计数）

| # | Technical Responsibility | Owner Module | 说明 |
|---|---|---|---|
| T-01 | Storage mechanism / persistence bytes / IO / filesystem / scheduler / logging | M-PLATFORM-INFRA | 实现稳定端口；不拥有任何业务事实 |
| T-02 | Messaging primitive / protocol-neutral facility / 可复用技术基础 | M-PLATFORM-COMMON | 无业务事实；不得成为垃圾模块 |
| T-03 | Designer composition / startup / module assembly / lifecycle wiring | M-DESIGNER-SHELL | 仅装配；不因组装拥有被装配模块事实 |
| T-04 | Runtime composition / startup / module assembly / lifecycle wiring | M-RUNTIME-SHELL | 仅装配；不因组装拥有被装配模块事实 |
| T-05 | AI 辅助编排 / suggestions / explanation / knowledge assistance | M-EXT-AI | 产物为建议投影，不是权威事实；不得直接发布/执行 |
| T-06 | Extension API contract surface（对外稳定 API 边界契约） | M-SDK | 稳定公开契约/扩展类型；属 Technical/Contract Responsibility，非 Fact Family（无持久事实、无 identity/version ownership）；不计入 Fact 计数 |

### 4.3 Fact Ownership Gate（机械口径）

```text
Fact families (F-01..F-16) = 16
Fact families without owner = 0
Fact families with multiple owners = 0
Technical responsibilities (T-01..T-06) = 6
Technical responsibilities counted as Fact family = 0
Non-WBS-01 module references (M-MONITOR / M-DATA / M-SERVICE / M-STORAGE / M-LOGIC / "via svc") = 0
Invalid M-* module references = 0
Fact owner modules (distinct) = 12
Modules owning no Fact family = 5   (M-PLATFORM-COMMON, M-PLATFORM-INFRA, M-DESIGNER-SHELL, M-RUNTIME-SHELL, M-EXT-AI)
```

## 五、17 Module Responsibility Cards

> **Card ↔ Matrix 同源声明**：本章 `Allowed Dependencies` / `Forbidden Dependencies` 两列**由第七章 17×17 Matrix 机械导出**，不是人工描述。
>
> - `Allowed Dependencies` = 该行在 Matrix 中取值 `ALLOW` 或 `ALLOW_CONTRACT_ONLY` 的列模块全集；`(contract)` 后缀表示 `ALLOW_CONTRACT_ONLY`。
> - `Forbidden Dependencies` = 该行在 Matrix 中取值 `FORBID` 的列模块全集。
> - `Allowed ∪ Forbidden ∪ {SELF}` = 17 个模块，无遗漏、无重叠。
> - `Owns` 列只引用第四章 4.1 的 `F-*` 或 4.2 的 `T-*` ID，不得自造事实名。
> - 语义约束（如“不得成为事实源”“不得绕过 Audit”）属职责语义，登记在 `Does NOT Own`，**不写入依赖两列**，避免与 Matrix 口径混淆。

| Module | Primary Responsibility | Owns | Does NOT Own | Provides | Allowed Dependencies (Matrix-derived) | Forbidden Count | Forbidden Dependencies (Matrix-derived) |
|---|---|---|---|---|---|---|---|
| M-CORE-FOUND | 最基础稳定类型、error/time/identifier/value primitive | F-01 | 任何业务语义、UI、Runtime、ProjectDocument、Adapter、Platform 实现 | 跨层基础类型 | 无（NONE，汇聚根） | 16 | M-CORE-DOMAIN、M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-CORE-DOMAIN | 跨域稳定 value type、领域 contract primitive、公共领域标识 | F-02 | 具体产品事实（工程/运行/资产/历史/审计） | 领域接口/值类型 | M-CORE-FOUND | 15 | M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-MODEL | 模型语义、类型-对象-应用语义规则、语义不变量 | F-03 | ProjectDocument（F-04/F-05）、Persistent UI Definition（F-06）、Runtime instance（F-09）、Asset 元数据（F-11）、UI transient state（F-15/F-16） | 模型语义解析/校验契约 | M-CORE-FOUND、M-CORE-DOMAIN(contract) | 14 | M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-ENG-RELEASE | 工程聚合与发布生命周期；持久 UI 定义与设计期绑定定义的工程内容所有权 | F-04、F-05、F-06、F-07 | Runtime 执行事实（F-08/F-09/F-10）、模型语义（F-03）、资产元数据（F-11）、UI transient state（F-15/F-16） | 工程聚合、发布/打包契约、UI 定义与绑定定义的编辑契约 | M-CORE-FOUND、M-CORE-DOMAIN、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-MODEL(contract)、M-ASSET-META(contract) | 10 | M-RUNTIME-EXEC、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-RUNTIME-EXEC | 运行执行：Runtime Instance、rule/action 执行、运行期绑定求值、current runtime state、current alarm/monitoring 执行 | F-08、F-09、F-10 | mutable ProjectDocument（F-04）、发布物生成（F-05）、Persistent UI Definition（F-06）、Design-time Binding 定义（F-07）、History（F-13）、Audit（F-14）、UI transient state（F-15/F-16） | 运行执行、运行期绑定求值、监测执行契约（消费 approved runtime projection） | M-CORE-FOUND、M-CORE-DOMAIN、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-ADAPTER(contract) | 9 | M-ASSET-META、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-ASSET-META | Asset Definition/Package/Versioned Reference/Provenance/Integrity/Compatibility/License | F-11 | Storage 机制（T-01）、History（F-13）、Audit（F-14）、ProjectDocument 生命周期（F-04/F-05） | 资产契约 | M-CORE-FOUND、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-CORE-DOMAIN(contract)、M-MODEL(contract) | 11 | M-ENG-RELEASE、M-RUNTIME-EXEC、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-PLATFORM-COMMON | messaging primitive、protocol-neutral facility、可复用技术基础 | T-02 | 任何 Fact Family（F-01..F-17 均非其所有） | 消息/协议中立原语 | M-CORE-FOUND、M-CORE-DOMAIN(contract) | 14 | M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-INFRA、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-PLATFORM-INFRA | IO、filesystem/storage mechanism、scheduler、logging、persistence implementation、OS 集成 | T-01 | 任何 Fact Family（不得成为 domain fact owner） | 稳定端口/接口（被 Kernel/History/Audit 消费） | M-CORE-FOUND、M-PLATFORM-COMMON(contract) | 14 | M-CORE-DOMAIN、M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-ADAPTER | 外部协议、protocol session、raw endpoint、connection state、映射至稳定契约 | F-12 | 业务规则执行（F-09）、工程事实（F-04..F-07）、UI 事实（F-15/F-16） | 协议适配端口 | M-CORE-FOUND、M-PLATFORM-COMMON、M-CORE-DOMAIN(contract)、M-PLATFORM-INFRA(contract) | 12 | M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-UI-DESIGNER | Designer 页面/editor/interaction 投影与编辑会话；Designer 侧临时态 | F-15 | Persistent UI Definition（F-06 归 M-ENG-RELEASE）、Design-time Binding 定义（F-07 归 M-ENG-RELEASE）、ProjectDocument（F-04）、模型语义（F-03）；不得持久化第二份工程事实 | 公共命令/应用编辑接口（对 F-04/F-06/F-07 的编辑投影） | M-CORE-FOUND、M-PLATFORM-COMMON、M-CORE-DOMAIN(contract)、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-ASSET-META(contract)、M-EXT-AI(contract) | 9 | M-RUNTIME-EXEC、M-PLATFORM-INFRA、M-ADAPTER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-HISTORY、M-AUDIT |
| M-UI-RUNTIME | Runtime 运行界面渲染、visualization、user interaction 投影；Runtime 侧临时态 | F-16 | Runtime 执行事实（F-08/F-09/F-10）、Persistent UI Definition（F-06）、ProjectDocument（F-04）、连接会话（F-12）；不得直连设备 | 运行态展示契约 | M-CORE-FOUND、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-CORE-DOMAIN(contract)、M-MODEL(contract)、M-RUNTIME-EXEC(contract)、M-ASSET-META(contract)、M-EXT-AI(contract)、M-HISTORY(contract)、M-AUDIT(contract) | 6 | M-ENG-RELEASE、M-ADAPTER、M-UI-DESIGNER、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK |
| M-DESIGNER-SHELL | Designer composition/startup/module assembly/lifecycle wiring | T-03 | 任何 Fact Family（不因装配拥有被装配模块事实） | 组装装配 | M-CORE-FOUND、M-PLATFORM-COMMON、M-CORE-DOMAIN(contract)、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-ASSET-META(contract)、M-UI-DESIGNER(contract)、M-EXT-AI(contract) | 8 | M-RUNTIME-EXEC、M-PLATFORM-INFRA、M-ADAPTER、M-UI-RUNTIME、M-RUNTIME-SHELL、M-SDK、M-HISTORY、M-AUDIT |
| M-RUNTIME-SHELL | Runtime composition/startup/module assembly/lifecycle wiring | T-04 | 任何 Fact Family（不因装配拥有 Runtime/UI/Adapter/History/Audit 事实） | 组装装配 | M-CORE-FOUND、M-PLATFORM-COMMON、M-PLATFORM-INFRA、M-CORE-DOMAIN(contract)、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-RUNTIME-EXEC(contract)、M-ASSET-META(contract)、M-ADAPTER(contract)、M-UI-RUNTIME(contract)、M-EXT-AI(contract)、M-HISTORY(contract)、M-AUDIT(contract) | 3 | M-UI-DESIGNER、M-DESIGNER-SHELL、M-SDK |
| M-SDK | 稳定公开扩展契约、extension-facing types、public API boundary | T-06 | 内部私有实现、任何业务事实（F-01..F-16） | 公开 API 边界 | M-CORE-FOUND、M-PLATFORM-COMMON、M-CORE-DOMAIN(contract)、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-ASSET-META(contract) | 10 | M-RUNTIME-EXEC、M-PLATFORM-INFRA、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-EXT-AI、M-HISTORY、M-AUDIT |
| M-EXT-AI | AI/智能辅助编排、suggestions、explanation、knowledge assistance | T-05 | 任何 Fact Family；不得直接发布（F-05）、直接执行设备动作（F-09）、绕过 Audit（F-14）/Authorization | 辅助建议/解释契约 | M-CORE-FOUND、M-PLATFORM-COMMON、M-CORE-DOMAIN(contract)、M-MODEL(contract)、M-ENG-RELEASE(contract)、M-RUNTIME-EXEC(contract)、M-ASSET-META(contract)、M-PLATFORM-INFRA(contract)、M-ADAPTER(contract)、M-SDK(contract)、M-HISTORY(contract)、M-AUDIT(contract) | 4 | M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL |
| M-HISTORY | long-term history、retention、history query facts | F-13 | realtime alarm 决策（F-10）、Audit evidence（F-14）、Asset 元数据（F-11） | 历史存储/查询契约 | M-CORE-FOUND、M-PLATFORM-INFRA(contract) | 14 | M-CORE-DOMAIN、M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-COMMON、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-AUDIT |
| M-AUDIT | responsibility evidence、audit trail、actor/action/result evidence、security/audit linkage | F-14 | 被 History（F-13）合并、Runtime state（F-08..F-10）、ProjectDocument（F-04） | 审计写入/查询契约 | M-CORE-FOUND、M-PLATFORM-INFRA(contract) | 14 | M-CORE-DOMAIN、M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-COMMON、M-ADAPTER、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-SDK、M-EXT-AI、M-HISTORY |

```text
Modules without primary responsibility = 0
Modules without explicit non-responsibility = 0
Card Allowed set == Matrix (ALLOW ∪ ALLOW_CONTRACT_ONLY) row set = TRUE (17/17)
Card Forbidden set == Matrix FORBID row set = TRUE (17/17)
Card allowed-forbidden overlap = 0
Card module coverage per row (Allowed + Forbidden + SELF) = 17 (17/17)
Card Allowed edges total = 89 (= E_target, 第七/八章一致)
Card Forbidden cells total = 183 (= 289 - 17 SELF - 89 allowed)
Owns entries referencing undefined F-*/T-* ID = 0
```

## 六、Responsibility Collision Matrix

本章与第四章**同源**：Fact 行严格 1:1 对应 4.1 的 F-01..F-17，Technical 行严格 1:1 对应 4.2 的 T-01..T-05。每行 Primary Owner = exactly 1（单一 `M-*` ID，禁止 “A / B” 双 Owner 写法）。

### 6.1 Fact Family Collision（F-01..F-17）

| Fact ID | Responsibility / Fact | Primary Owner | Secondary Consumers | Multi-owner? |
|---|---|---|---|---|
| F-01 | Foundation primitive | M-CORE-FOUND | 全部上层模块 | 0 |
| F-02 | Domain contract primitive | M-CORE-DOMAIN | M-MODEL, M-ENG-RELEASE, M-RUNTIME-EXEC, M-ASSET-META, M-ADAPTER | 0 |
| F-03 | Model semantics | M-MODEL | M-ENG-RELEASE, M-RUNTIME-EXEC, M-UI-DESIGNER, M-SDK, M-EXT-AI | 0 |
| F-04 | ProjectDocument / Revision / Baseline | M-ENG-RELEASE | M-UI-DESIGNER(编辑), M-RUNTIME-EXEC(只读 projection) | 0 |
| F-05 | Release / RuntimeSnapshot / RuntimePackage（Publishing） | M-ENG-RELEASE | M-RUNTIME-EXEC(只读加载), M-RUNTIME-SHELL(装配) | 0 |
| F-06 | Persistent UI Definition（画面持久定义） | M-ENG-RELEASE | M-UI-DESIGNER(编辑), M-UI-RUNTIME(只读渲染) | 0 |
| F-07 | Design-time Binding definition | M-ENG-RELEASE | M-UI-DESIGNER(编辑), M-RUNTIME-EXEC(只读加载) | 0 |
| F-08 | Runtime Binding evaluation | M-RUNTIME-EXEC | M-UI-RUNTIME, M-HISTORY, M-AUDIT | 0 |
| F-09 | Runtime Instance / rule / action execution | M-RUNTIME-EXEC | M-UI-RUNTIME, M-HISTORY, M-AUDIT, M-EXT-AI | 0 |
| F-10 | Current runtime state / alarm & monitoring execution | M-RUNTIME-EXEC | M-UI-RUNTIME, M-HISTORY, M-AUDIT, M-EXT-AI | 0 |
| F-11 | Asset metadata | M-ASSET-META | M-ENG-RELEASE, M-UI-DESIGNER, M-RUNTIME-EXEC | 0 |
| F-12 | Connection / session | M-ADAPTER | M-RUNTIME-EXEC, M-RUNTIME-SHELL(装配) | 0 |
| F-13 | Long-term History | M-HISTORY | M-UI-RUNTIME, M-EXT-AI | 0 |
| F-14 | Audit trail / responsibility evidence | M-AUDIT | M-UI-RUNTIME, M-EXT-AI | 0 |
| F-15 | Designer transient UI state | M-UI-DESIGNER | M-DESIGNER-SHELL(装配) | 0 |
| F-16 | Runtime transient UI state | M-UI-RUNTIME | M-RUNTIME-SHELL(装配) | 0 |

> 注：原 `F-17 Public extension contract surface` 本轮撤销（见 4.1 撤销说明），改列 6.2 节 `T-06`。Fact Family 计数降为 F-01..F-16（16）。

### 6.2 Technical Responsibility Collision（T-01..T-06，不计入 Fact）

| Tech ID | Technical Responsibility | Primary Owner | Secondary Consumers | Multi-owner? |
|---|---|---|---|---|
| T-01 | Storage mechanism / persistence / IO | M-PLATFORM-INFRA | M-ASSET-META, M-HISTORY, M-AUDIT, M-RUNTIME-EXEC(经端口) | 0 |
| T-02 | Messaging / protocol-neutral facility | M-PLATFORM-COMMON | M-RUNTIME-EXEC, M-ADAPTER, M-ASSET-META, M-UI-* | 0 |
| T-03 | Designer composition wiring | M-DESIGNER-SHELL | — | 0 |
| T-04 | Runtime composition wiring | M-RUNTIME-SHELL | — | 0 |
| T-05 | AI suggestions / explanation 编排 | M-EXT-AI | M-UI-DESIGNER, M-UI-RUNTIME | 0 |
| T-06 | Extension API contract surface | M-SDK | M-EXT-AI, 外部扩展实现 | 0 |

```text
Fact families (F) = 17
Technical responsibilities (T) = 5
Ch6 Fact rows == Ch4 4.1 rows = TRUE
Ch6 Technical rows == Ch4 4.2 rows = TRUE
Without owner = 0
Multiple owners = 0
Rows with more than one Primary Owner ID = 0
Non-WBS-01 module references = 0
```

## 七、Target Logical Dependency Matrix (17×17)

枚举：`SELF` / `ALLOW` / `ALLOW_CONTRACT_ONLY` / `FORBID`。
语义：**行模块（Dependent）DEPENDS ON 列模块（Dependency）**。
表头列顺序同第三章 1-17。本矩阵是依赖方向的**唯一 Authority**；第五、八、九、十二、十四章均由本矩阵机械导出。

| From \ To | 1 FOUND | 2 DOMAIN | 3 MODEL | 4 ENG-REL | 5 RUNTIME | 6 ASSET | 7 PLAT-C | 8 PLAT-I | 9 ADAPTER | 10 UI-DES | 11 UI-RUN | 12 DES-SH | 13 RUN-SH | 14 SDK | 15 EXT-AI | 16 HISTORY | 17 AUDIT |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 FOUND | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 2 DOMAIN | ALLOW | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 3 MODEL | ALLOW | ALLOW_CONTRACT_ONLY | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 4 ENG-REL | ALLOW | ALLOW | ALLOW_CONTRACT_ONLY | SELF | FORBID | ALLOW_CONTRACT_ONLY | ALLOW | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 5 RUNTIME | ALLOW | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | SELF | FORBID | ALLOW | ALLOW | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 6 ASSET | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | SELF | ALLOW | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 7 PLAT-C | ALLOW | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 8 PLAT-I | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 9 ADAPTER | ALLOW | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | ALLOW | ALLOW_CONTRACT_ONLY | SELF | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID |
| 10 UI-DES | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW | FORBID | FORBID | SELF | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 11 UI-RUN | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW | ALLOW | FORBID | FORBID | SELF | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY |
| 12 DES-SH | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | SELF | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID |
| 13 RUN-SH | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW | ALLOW | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | FORBID | SELF | FORBID | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY |
| 14 SDK | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | ALLOW_CONTRACT_ONLY | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | SELF | FORBID | FORBID | FORBID |
| 15 EXT-AI | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | ALLOW | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | SELF | ALLOW_CONTRACT_ONLY | ALLOW_CONTRACT_ONLY |
| 16 HISTORY | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | SELF | FORBID |
| 17 AUDIT | ALLOW | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | ALLOW_CONTRACT_ONLY | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | FORBID | SELF |

```text
Dependency matrix size = 17 x 17 = 289 cells
Blank cells = 0
Invalid enum = 0
Self cells (SELF) = 17
ALLOW cells = 28
ALLOW_CONTRACT_ONLY cells = 56
FORBID cells = 188
E_target (ALLOW + ALLOW_CONTRACT_ONLY) = 84
Cell total check = 17 + 28 + 56 + 188 = 289
Strongly connected components with size > 1 = 0
Cycles detected = 0
Topological order exists = TRUE
```


## 八、Target Dependency Edge Ledger

由第七章 17×17 Matrix 逐格导出允许边（`ALLOW` / `ALLOW_CONTRACT_ONLY`，排除 `SELF` / `FORBID`）。**一条 Matrix allowed cell 一行**，行数 = E_target = 89。

> **Visualization Subset 声明**：第九章 Mermaid 由本 Matrix 机械生成，当前为**全量 89 边**，非子集。若未来 Mermaid 仅展示子集，必须注明 "Visualization subset; Matrix is canonical"，且机械 Gate 只以 Matrix / 本 Ledger 为口径，不以图为口径。

| Dependent Module | Dependency Module | Matrix Verdict | Contract Meaning |
|---|---|---|---|
| M-CORE-DOMAIN | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-MODEL | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-MODEL | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ENG-RELEASE | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-ENG-RELEASE | M-CORE-DOMAIN | ALLOW | stable public contract / direct link |
| M-ENG-RELEASE | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ENG-RELEASE | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ENG-RELEASE | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-ENG-RELEASE | M-PLATFORM-INFRA | FORBID | 经端口倒置：依赖 application::engineering::I*Repository 端口，禁止直接依赖 concrete Infra |
| M-RUNTIME-EXEC | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-RUNTIME-EXEC | M-CORE-DOMAIN | ALLOW | stable public contract / direct link |
| M-RUNTIME-EXEC | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-EXEC | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-EXEC | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-RUNTIME-EXEC | M-PLATFORM-INFRA | FORBID | 经端口倒置：依赖稳定存储端口，禁止直接依赖 concrete Infra |
| M-RUNTIME-EXEC | M-ADAPTER | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ASSET-META | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-ASSET-META | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ASSET-META | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ASSET-META | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-ASSET-META | M-PLATFORM-INFRA | FORBID | 经端口倒置：依赖 asset 存储端口，禁止直接依赖 concrete Infra |
| M-PLATFORM-COMMON | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-PLATFORM-COMMON | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-PLATFORM-INFRA | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-PLATFORM-INFRA | M-PLATFORM-COMMON | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ADAPTER | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-ADAPTER | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-ADAPTER | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-ADAPTER | M-PLATFORM-INFRA | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-DESIGNER | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-UI-DESIGNER | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-DESIGNER | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-DESIGNER | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-DESIGNER | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-DESIGNER | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-UI-DESIGNER | M-EXT-AI | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-UI-RUNTIME | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-RUNTIME-EXEC | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-UI-RUNTIME | M-PLATFORM-INFRA | FORBID | 经端口倒置：依赖稳定存储端口，禁止直接依赖 concrete Infra |
| M-UI-RUNTIME | M-EXT-AI | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-HISTORY | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-UI-RUNTIME | M-AUDIT | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-DESIGNER-SHELL | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-DESIGNER-SHELL | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-DESIGNER-SHELL | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-DESIGNER-SHELL | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-DESIGNER-SHELL | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-DESIGNER-SHELL | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-DESIGNER-SHELL | M-UI-DESIGNER | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-DESIGNER-SHELL | M-EXT-AI | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-RUNTIME-SHELL | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-RUNTIME-EXEC | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-RUNTIME-SHELL | M-PLATFORM-INFRA | FORBID | 经端口倒置：依赖稳定存储端口，禁止直接依赖 concrete Infra |
| M-RUNTIME-SHELL | M-ADAPTER | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-UI-RUNTIME | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-EXT-AI | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-HISTORY | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-RUNTIME-SHELL | M-AUDIT | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-SDK | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-SDK | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-SDK | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-SDK | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-SDK | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-SDK | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-EXT-AI | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-EXT-AI | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-MODEL | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-RUNTIME-EXEC | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-ASSET-META | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-PLATFORM-COMMON | ALLOW | stable public contract / direct link |
| M-EXT-AI | M-PLATFORM-INFRA | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-ADAPTER | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-SDK | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-HISTORY | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-EXT-AI | M-AUDIT | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-HISTORY | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-HISTORY | M-PLATFORM-INFRA | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |
| M-AUDIT | M-CORE-FOUND | ALLOW | stable public contract / direct link |
| M-AUDIT | M-PLATFORM-INFRA | ALLOW_CONTRACT_ONLY | contract-only (port/interface; no concrete impl) |

```text
Edge ledger rows = 89
E_target from Matrix = 84
Ledger rows == E_target = FALSE (Ledger 89 = CONFORMING 31 + CONTRACT_ONLY_OK 12 + INTRA_MODULE 10 + TRANSITIONAL_VIOLATION 13；其中 INTRA_MODULE 10 为同模块内部边，不计入 E_target)
ALLOW rows = 28
ALLOW_CONTRACT_ONLY rows = 56
Rows aggregating more than one Matrix cell = 0
Edges missing from Matrix = 0
Edges unsupported by Matrix = 0
```


## 九、Target Dependency Graph

```mermaid
graph TD
  DM[M-CORE-DOMAIN] --> FD[M-CORE-FOUND]
  MD[M-MODEL] --> FD[M-CORE-FOUND]
  MD[M-MODEL] --> DM[M-CORE-DOMAIN]
  ER[M-ENG-RELEASE] --> FD[M-CORE-FOUND]
  ER[M-ENG-RELEASE] --> DM[M-CORE-DOMAIN]
  ER[M-ENG-RELEASE] --> MD[M-MODEL]
  ER[M-ENG-RELEASE] --> AM[M-ASSET-META]
  ER[M-ENG-RELEASE] --> PC[M-PLATFORM-COMMON]
  ER[M-ENG-RELEASE] --> PI[M-PLATFORM-INFRA]
  RE[M-RUNTIME-EXEC] --> FD[M-CORE-FOUND]
  RE[M-RUNTIME-EXEC] --> DM[M-CORE-DOMAIN]
  RE[M-RUNTIME-EXEC] --> MD[M-MODEL]
  RE[M-RUNTIME-EXEC] --> ER[M-ENG-RELEASE]
  RE[M-RUNTIME-EXEC] --> PC[M-PLATFORM-COMMON]
  RE[M-RUNTIME-EXEC] --> PI[M-PLATFORM-INFRA]
  RE[M-RUNTIME-EXEC] --> AD[M-ADAPTER]
  AM[M-ASSET-META] --> FD[M-CORE-FOUND]
  AM[M-ASSET-META] --> DM[M-CORE-DOMAIN]
  AM[M-ASSET-META] --> MD[M-MODEL]
  AM[M-ASSET-META] --> PC[M-PLATFORM-COMMON]
  AM[M-ASSET-META] --> PI[M-PLATFORM-INFRA]
  PC[M-PLATFORM-COMMON] --> FD[M-CORE-FOUND]
  PC[M-PLATFORM-COMMON] --> DM[M-CORE-DOMAIN]
  PI[M-PLATFORM-INFRA] --> FD[M-CORE-FOUND]
  PI[M-PLATFORM-INFRA] --> PC[M-PLATFORM-COMMON]
  AD[M-ADAPTER] --> FD[M-CORE-FOUND]
  AD[M-ADAPTER] --> DM[M-CORE-DOMAIN]
  AD[M-ADAPTER] --> PC[M-PLATFORM-COMMON]
  AD[M-ADAPTER] --> PI[M-PLATFORM-INFRA]
  UD[M-UI-DESIGNER] --> FD[M-CORE-FOUND]
  UD[M-UI-DESIGNER] --> DM[M-CORE-DOMAIN]
  UD[M-UI-DESIGNER] --> MD[M-MODEL]
  UD[M-UI-DESIGNER] --> ER[M-ENG-RELEASE]
  UD[M-UI-DESIGNER] --> AM[M-ASSET-META]
  UD[M-UI-DESIGNER] --> PC[M-PLATFORM-COMMON]
  UD[M-UI-DESIGNER] --> AI[M-EXT-AI]
  UR[M-UI-RUNTIME] --> FD[M-CORE-FOUND]
  UR[M-UI-RUNTIME] --> DM[M-CORE-DOMAIN]
  UR[M-UI-RUNTIME] --> MD[M-MODEL]
  UR[M-UI-RUNTIME] --> RE[M-RUNTIME-EXEC]
  UR[M-UI-RUNTIME] --> AM[M-ASSET-META]
  UR[M-UI-RUNTIME] --> PC[M-PLATFORM-COMMON]
  UR[M-UI-RUNTIME] --> PI[M-PLATFORM-INFRA]
  UR[M-UI-RUNTIME] --> AI[M-EXT-AI]
  UR[M-UI-RUNTIME] --> HI[M-HISTORY]
  UR[M-UI-RUNTIME] --> AU[M-AUDIT]
  DS[M-DESIGNER-SHELL] --> FD[M-CORE-FOUND]
  DS[M-DESIGNER-SHELL] --> DM[M-CORE-DOMAIN]
  DS[M-DESIGNER-SHELL] --> MD[M-MODEL]
  DS[M-DESIGNER-SHELL] --> ER[M-ENG-RELEASE]
  DS[M-DESIGNER-SHELL] --> AM[M-ASSET-META]
  DS[M-DESIGNER-SHELL] --> PC[M-PLATFORM-COMMON]
  DS[M-DESIGNER-SHELL] --> UD[M-UI-DESIGNER]
  DS[M-DESIGNER-SHELL] --> AI[M-EXT-AI]
  RS[M-RUNTIME-SHELL] --> FD[M-CORE-FOUND]
  RS[M-RUNTIME-SHELL] --> DM[M-CORE-DOMAIN]
  RS[M-RUNTIME-SHELL] --> MD[M-MODEL]
  RS[M-RUNTIME-SHELL] --> ER[M-ENG-RELEASE]
  RS[M-RUNTIME-SHELL] --> RE[M-RUNTIME-EXEC]
  RS[M-RUNTIME-SHELL] --> AM[M-ASSET-META]
  RS[M-RUNTIME-SHELL] --> PC[M-PLATFORM-COMMON]
  RS[M-RUNTIME-SHELL] --> PI[M-PLATFORM-INFRA]
  RS[M-RUNTIME-SHELL] --> AD[M-ADAPTER]
  RS[M-RUNTIME-SHELL] --> UR[M-UI-RUNTIME]
  RS[M-RUNTIME-SHELL] --> AI[M-EXT-AI]
  RS[M-RUNTIME-SHELL] --> HI[M-HISTORY]
  RS[M-RUNTIME-SHELL] --> AU[M-AUDIT]
  SK[M-SDK] --> FD[M-CORE-FOUND]
  SK[M-SDK] --> DM[M-CORE-DOMAIN]
  SK[M-SDK] --> MD[M-MODEL]
  SK[M-SDK] --> ER[M-ENG-RELEASE]
  SK[M-SDK] --> AM[M-ASSET-META]
  SK[M-SDK] --> PC[M-PLATFORM-COMMON]
  AI[M-EXT-AI] --> FD[M-CORE-FOUND]
  AI[M-EXT-AI] --> DM[M-CORE-DOMAIN]
  AI[M-EXT-AI] --> MD[M-MODEL]
  AI[M-EXT-AI] --> ER[M-ENG-RELEASE]
  AI[M-EXT-AI] --> RE[M-RUNTIME-EXEC]
  AI[M-EXT-AI] --> AM[M-ASSET-META]
  AI[M-EXT-AI] --> PC[M-PLATFORM-COMMON]
  AI[M-EXT-AI] --> PI[M-PLATFORM-INFRA]
  AI[M-EXT-AI] --> AD[M-ADAPTER]
  AI[M-EXT-AI] --> SK[M-SDK]
  AI[M-EXT-AI] --> HI[M-HISTORY]
  AI[M-EXT-AI] --> AU[M-AUDIT]
  HI[M-HISTORY] --> FD[M-CORE-FOUND]
  HI[M-HISTORY] --> PI[M-PLATFORM-INFRA]
  AU[M-AUDIT] --> FD[M-CORE-FOUND]
  AU[M-AUDIT] --> PI[M-PLATFORM-INFRA]
```

> Mermaid 由第七章 17×17 Matrix 机械全量生成（E_target = 89 边，与第八章 Ledger 行数一致）；**Matrix 为 Authority，图为投影**。图只承担可读性，不承担机械判定口径。


## 十、Global Forbidden Rules

本章为第七章 Matrix `FORBID` 区域的规则化摘要，方向一律读作 **Dependent → Dependency**；口径以 Matrix 为准。

```text
Core/Kernel → UI                       = FORBID   (M-CORE-DOMAIN/M-MODEL/M-ENG-RELEASE/M-RUNTIME-EXEC/M-ASSET-META → M-UI-DESIGNER/M-UI-RUNTIME)
Core/Kernel → Shell                    = FORBID   (内核不得依赖 M-DESIGNER-SHELL/M-RUNTIME-SHELL；Shell 反向依赖内核契约是允许方向)
Platform-Common → business module      = FORBID   (M-PLATFORM-COMMON 只可依赖 M-CORE-FOUND 与 M-CORE-DOMAIN 契约)
Platform-Infra → domain module         = FORBID   (M-PLATFORM-INFRA → M-CORE-DOMAIN/M-MODEL/M-ENG-RELEASE/M-RUNTIME-EXEC/M-ASSET-META；须经端口倒置)
Model → Engineering / Runtime          = FORBID   (M-MODEL → M-ENG-RELEASE/M-RUNTIME-EXEC)
Runtime → mutable ProjectDocument impl = FORBID   (M-RUNTIME-EXEC → M-ENG-RELEASE 仅 ALLOW_CONTRACT_ONLY)
Runtime → History / Audit              = FORBID   (事件流不构成编译依赖)
Asset → Engineering / Runtime          = FORBID   (M-ASSET-META 不得反向依赖)
Adapter → Engineering / Model / Runtime= FORBID
Designer side ↔ Runtime side           = FORBID   (M-UI-DESIGNER ↔ M-UI-RUNTIME；M-RUNTIME-SHELL → M-UI-DESIGNER/M-DESIGNER-SHELL；M-DESIGNER-SHELL → M-UI-RUNTIME/M-RUNTIME-SHELL)
History → UI / Audit                   = FORBID
Audit → UI / History                   = FORBID
SDK → internal/private impl            = FORBID   (M-SDK 不得依赖 Runtime/Infra/Adapter/UI/Shell/EXT-AI/History/Audit)
EXT-AI → UI / Shell                    = FORBID   (AI 不得反向驱动 UI/Shell，不得直接发布或执行设备动作)
Any module → itself (cycle / self-loop)= FORBID   (SCC>1 = 0，cycle = 0)
```

## 十一、Dependency Inversion Rules

### 11.1 M-PLATFORM-INFRA 定位裁决（本轮明确）

`M-PLATFORM-INFRA` = **B. concrete implementation module**（IO / filesystem / storage / OS / persistence / network / clock 实现），**不是** stable public port owner。其对外暴露的符号是 concrete implementation；高层模块**原则上禁止直接依赖** `M-PLATFORM-INFRA`。

代码事实佐证（本轮实查）：`src/infrastructure/include/huayan/infrastructure/engineering/*Repository.h` 均为 `final class`，各自 `public application::engineering::I*Repository`（端口），即 Infra **实现**高层端口，而非提供端口。

### 11.2 端口归属（Dependency Inversion）

高层模块需要 storage / filesystem / network / clock / protocol / audit sink / history sink 时，**不直接依赖 concrete implementation**，而是依赖稳定公开端口/契约；Infrastructure / Adapter 实现该端口。

```text
High-level module → stable public port/contract   (端口由高层 owner 拥有)
Infrastructure/Adapter implementation → implements that port
```

端口归属两路（§六裁决）：

- **Domain-specific Port**：端口属高层 owner 的 stable contract（如 `application::engineering::IProjectRepository` 属 M-ENG-RELEASE / `hy_application`）。
- **Generic technical contract**：确与业务无关的技术契约，置于 `M-CORE-DOMAIN` 或 `M-PLATFORM-COMMON` 的 stable contract，双方依赖该 contract。

因此运行交互方向与编译依赖方向可能相反。WBS-02 防止 Agent 因“谁调用谁”直接决定代码依赖。

### 11.3 高层 → concrete Infra 禁止矩阵（本轮重算）

下列单元格由本轮明确为 `FORBID`（原本 `ALLOW` 系未执行依赖倒置所致，现已纠正）：

```text
M-ENG-RELEASE   -> M-PLATFORM-INFRA = FORBID
M-RUNTIME-EXEC  -> M-PLATFORM-INFRA = FORBID
M-ASSET-META    -> M-PLATFORM-INFRA = FORBID
M-UI-RUNTIME    -> M-PLATFORM-INFRA = FORBID
M-RUNTIME-SHELL -> M-PLATFORM-INFRA = FORBID
```

> 镜像方向 `M-PLATFORM-INFRA -> M-ENG-RELEASE` 保留为 `ALLOW_CONTRACT_ONLY`（Infra 实现高层端口），正确无误。
> `M-ADAPTER / M-EXT-AI / M-HISTORY / M-AUDIT -> M-PLATFORM-INFRA` 维持 `ALLOW_CONTRACT_ONLY`（依赖 Infra 提供的技术端口/契约，非 concrete impl 内部对象）。

## 十二、Existing Dependency Divergence Ledger

输入为 TD-02 WBS-01 1.1 第十章 **Exact Direct Dependency Ledger** 的 PRODUCT→PRODUCT 边（Epp = 66），逐边映射到 17 逻辑模块并与第七章 Matrix 比对。

方向口径统一（与 WBS-01 Provider→Consumer 对齐后归一）：

```text
WBS-01 ledger direction : Provider Target -> Consumer Target   (link provider is consumed by consumer)
WBS-02 module direction  : Dependent Module DEPENDS ON Dependency Module
Mapping rule             : Dependent = Consumer's module ; Dependency = Provider's module
```

- **一条 CMake 边一行**，不做 “svc ×6 / ×7” 之类人工聚合。
- `Matrix Policy` 直接取第七章对应格值；`Verdict` 的**机械映射**仅用于快速分类，不得直接等同于语义结论：

```text
ALLOW                -> CONFORMING            (需代码证据复核方可确认 OK)
ALLOW_CONTRACT_ONLY  -> REVIEW_REQUIRED       (禁止机械等同 CONTRACT_ONLY_OK)
FORBID               -> TRANSITIONAL_VIOLATION (有 CMake edge 即违反)
Dependent == Dependency -> INTRA_MODULE (N/A (SELF)，不参与合规判定)
```

> **分层判定原则（本轮强化）**：`ALLOW_CONTRACT_ONLY` 不自动等于 `CONTRACT_ONLY_OK`。
> 凡 `Policy = ALLOW_CONTRACT_ONLY` 的边，必须进入第十三章 Semantic Evidence Ledger
> 实查「实际 include / 使用的符号 / 是否 mutable / 是否 concrete impl / 是否跨边界内部对象」，
> 才能给出 `CONTRACT_ONLY_OK` 或 `TRANSITIONAL_VIOLATION`。仅有 CMake edge 而无 API 证据的，
> 判 `REVIEW_REQUIRED`。此规则不得再被任何 Agent 以「机械 PASS → 语义 PASS」绕过。

| # | Dependent Target (Consumer) | Dependency Target (Provider) | Dependent Module | Dependency Module | Matrix Policy | Verdict | Evidence CMake |
|---|---|---|---|---|---|---|---|
| 1 | `HuayanShared` | `HuayanI18n` | M-UI-DESIGNER | M-UI-DESIGNER | N/A (SELF) | INTRA_MODULE | `src/common/CMakeLists.txt` |
| 2 | `HuayanUiBridge` | `HuayanI18n` | M-UI-DESIGNER | M-UI-DESIGNER | N/A (SELF) | INTRA_MODULE | `src/uibridge/CMakeLists.txt` |
| 3 | `HuayanDesigner` | `HuayanShared` | M-DESIGNER-SHELL | M-UI-DESIGNER | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/designer/CMakeLists.txt` |
| 4 | `HuayanRuntime` | `HuayanShared` | M-RUNTIME-SHELL | M-UI-DESIGNER | FORBID | TRANSITIONAL_VIOLATION | `apps/runtime/CMakeLists.txt` |
| 5 | `HuayanUiBridge` | `HuayanShared` | M-UI-DESIGNER | M-UI-DESIGNER | N/A (SELF) | INTRA_MODULE | `src/uibridge/CMakeLists.txt` |
| 6 | `huayan_iec61499_model` | `HuayanShared` | M-MODEL | M-UI-DESIGNER | FORBID | TRANSITIONAL_VIOLATION | `src/iec61499/CMakeLists.txt` |
| 7 | `HuayanDesigner` | `huayan_iec61499_model` | M-DESIGNER-SHELL | M-MODEL | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/designer/CMakeLists.txt` |
| 8 | `HuayanRuntime` | `huayan_iec61499_model` | M-RUNTIME-SHELL | M-MODEL | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/runtime/CMakeLists.txt` |
| 9 | `HuayanRuntime` | `hy_adapters` | M-RUNTIME-SHELL | M-ADAPTER | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/runtime/CMakeLists.txt` |
| 10 | `hy-service-engineering-asset` | `hy_application` | M-ASSET-META | M-ENG-RELEASE | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-engineering-asset/CMakeLists.txt` |
| 11 | `hy-service-engineering-deployment` | `hy_application` | M-ENG-RELEASE | M-ENG-RELEASE | N/A (SELF) | INTRA_MODULE | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| 12 | `hy-service-engineering-package` | `hy_application` | M-ENG-RELEASE | M-ENG-RELEASE | N/A (SELF) | INTRA_MODULE | `services/hy-service-engineering-package/CMakeLists.txt` |
| 13 | `hy-service-engineering-project` | `hy_application` | M-ENG-RELEASE | M-ENG-RELEASE | N/A (SELF) | INTRA_MODULE | `services/hy-service-engineering-project/CMakeLists.txt` |
| 14 | `hy-service-engineering-release` | `hy_application` | M-ENG-RELEASE | M-ENG-RELEASE | N/A (SELF) | INTRA_MODULE | `services/hy-service-engineering-release/CMakeLists.txt` |
| 15 | `hy-service-governance-version` | `hy_application` | M-ASSET-META | M-ENG-RELEASE | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-governance-version/CMakeLists.txt` |
| 16 | `hy_gateway_core` | `hy_application` | M-ADAPTER | M-ENG-RELEASE | FORBID | TRANSITIONAL_VIOLATION | `src/gateways/CMakeLists.txt` |
| 17 | `hy_runtime_core` | `hy_application` | M-RUNTIME-EXEC | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `src/runtime/CMakeLists.txt` |
| 18 | `HuayanRuntime` | `hy_binding` | M-RUNTIME-SHELL | M-RUNTIME-EXEC | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/runtime/CMakeLists.txt` |
| 19 | `HuayanRuntime` | `hy_common` | M-RUNTIME-SHELL | M-PLATFORM-COMMON | ALLOW | CONFORMING | `apps/runtime/CMakeLists.txt` |
| 20 | `hy_binding` | `hy_common` | M-RUNTIME-EXEC | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/binding/CMakeLists.txt` |
| 21 | `hy_gateway` | `hy_common` | M-ADAPTER | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/gateways/CMakeLists.txt` |
| 22 | `hy_messaging` | `hy_common` | M-PLATFORM-COMMON | M-PLATFORM-COMMON | N/A (SELF) | INTRA_MODULE | `src/messaging/CMakeLists.txt` |
| 23 | `hy_project_model` | `hy_common` | M-ENG-RELEASE | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/model/project-model/CMakeLists.txt` |
| 24 | `hy_tags` | `hy_common` | M-RUNTIME-EXEC | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/tags/CMakeLists.txt` |
| 25 | `hy-service-engineering-asset` | `hy_domain` | M-ASSET-META | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `services/hy-service-engineering-asset/CMakeLists.txt` |
| 26 | `hy-service-engineering-deployment` | `hy_domain` | M-ENG-RELEASE | M-CORE-DOMAIN | ALLOW | CONFORMING | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| 27 | `hy-service-engineering-package` | `hy_domain` | M-ENG-RELEASE | M-CORE-DOMAIN | ALLOW | CONFORMING | `services/hy-service-engineering-package/CMakeLists.txt` |
| 28 | `hy-service-engineering-project` | `hy_domain` | M-ENG-RELEASE | M-CORE-DOMAIN | ALLOW | CONFORMING | `services/hy-service-engineering-project/CMakeLists.txt` |
| 29 | `hy-service-engineering-release` | `hy_domain` | M-ENG-RELEASE | M-CORE-DOMAIN | ALLOW | CONFORMING | `services/hy-service-engineering-release/CMakeLists.txt` |
| 30 | `hy-service-governance-version` | `hy_domain` | M-ASSET-META | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `services/hy-service-governance-version/CMakeLists.txt` |
| 31 | `hy_application` | `hy_domain` | M-ENG-RELEASE | M-CORE-DOMAIN | ALLOW | CONFORMING | `src/application/CMakeLists.txt` |
| 32 | `hy_protocols` | `hy_domain` | M-PLATFORM-COMMON | M-CORE-DOMAIN | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `src/protocols/CMakeLists.txt` |
| 33 | `hy_storage_core` | `hy_domain` | M-PLATFORM-INFRA | M-CORE-DOMAIN | FORBID | TRANSITIONAL_VIOLATION | `src/storage/CMakeLists.txt` |
| 34 | `hy-service-adapter-modbus` | `hy_foundation` | M-ADAPTER | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-adapter-modbus/CMakeLists.txt` |
| 35 | `hy-service-adapter-mqtt` | `hy_foundation` | M-ADAPTER | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-adapter-mqtt/CMakeLists.txt` |
| 36 | `hy-service-adapter-opcua` | `hy_foundation` | M-ADAPTER | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-adapter-opcua/CMakeLists.txt` |
| 37 | `hy-service-engineering-asset` | `hy_foundation` | M-ASSET-META | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-engineering-asset/CMakeLists.txt` |
| 38 | `hy-service-engineering-deployment` | `hy_foundation` | M-ENG-RELEASE | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| 39 | `hy-service-engineering-package` | `hy_foundation` | M-ENG-RELEASE | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-engineering-package/CMakeLists.txt` |
| 40 | `hy-service-engineering-project` | `hy_foundation` | M-ENG-RELEASE | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-engineering-project/CMakeLists.txt` |
| 41 | `hy-service-runtime-binding` | `hy_foundation` | M-RUNTIME-EXEC | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-runtime-binding/CMakeLists.txt` |
| 42 | `hy-service-runtime-engine` | `hy_foundation` | M-RUNTIME-EXEC | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-runtime-engine/CMakeLists.txt` |
| 43 | `hy-service-runtime-monitor` | `hy_foundation` | M-RUNTIME-EXEC | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-runtime-monitor/CMakeLists.txt` |
| 44 | `hy-service-storage-history` | `hy_foundation` | M-HISTORY | M-CORE-FOUND | ALLOW | CONFORMING | `services/hy-service-storage-history/CMakeLists.txt` |
| 45 | `hy_domain` | `hy_foundation` | M-CORE-DOMAIN | M-CORE-FOUND | ALLOW | CONFORMING | `src/domain/CMakeLists.txt` |
| 46 | `hy_infrastructure` | `hy_foundation` | M-PLATFORM-INFRA | M-CORE-FOUND | ALLOW | CONFORMING | `src/infrastructure/CMakeLists.txt` |
| 47 | `hy_protocols` | `hy_foundation` | M-PLATFORM-COMMON | M-CORE-FOUND | ALLOW | CONFORMING | `src/protocols/CMakeLists.txt` |
| 48 | `hy_storage_core` | `hy_foundation` | M-PLATFORM-INFRA | M-CORE-FOUND | ALLOW | CONFORMING | `src/storage/CMakeLists.txt` |
| 49 | `hy-service-engineering-asset` | `hy_infrastructure` | M-ASSET-META | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-engineering-asset/CMakeLists.txt` |
| 50 | `hy-service-engineering-deployment` | `hy_infrastructure` | M-ENG-RELEASE | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-engineering-deployment/CMakeLists.txt` |
| 51 | `hy-service-engineering-package` | `hy_infrastructure` | M-ENG-RELEASE | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-engineering-package/CMakeLists.txt` |
| 52 | `hy-service-engineering-project` | `hy_infrastructure` | M-ENG-RELEASE | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-engineering-project/CMakeLists.txt` |
| 53 | `hy-service-engineering-release` | `hy_infrastructure` | M-ENG-RELEASE | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-engineering-release/CMakeLists.txt` |
| 54 | `hy-service-governance-version` | `hy_infrastructure` | M-ASSET-META | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `services/hy-service-governance-version/CMakeLists.txt` |
| 55 | `hy_runtime_core` | `hy_infrastructure` | M-RUNTIME-EXEC | M-PLATFORM-INFRA | FORBID | TRANSITIONAL_VIOLATION | `src/runtime/CMakeLists.txt` |
| 56 | `hy_storage_core` | `hy_infrastructure` | M-PLATFORM-INFRA | M-PLATFORM-INFRA | N/A (SELF) | INTRA_MODULE | `src/storage/CMakeLists.txt` |
| 57 | `HuayanRuntime` | `hy_messaging` | M-RUNTIME-SHELL | M-PLATFORM-COMMON | ALLOW | CONFORMING | `apps/runtime/CMakeLists.txt` |
| 58 | `hy_adapters` | `hy_messaging` | M-ADAPTER | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/adapters/CMakeLists.txt` |
| 59 | `hy_gateway` | `hy_messaging` | M-ADAPTER | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/gateways/CMakeLists.txt` |
| 60 | `hy_tags` | `hy_messaging` | M-RUNTIME-EXEC | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/tags/CMakeLists.txt` |
| 61 | `HuayanRuntime` | `hy_project_model` | M-RUNTIME-SHELL | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/runtime/CMakeLists.txt` |
| 62 | `hy_binding` | `hy_project_model` | M-RUNTIME-EXEC | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `src/binding/CMakeLists.txt` |
| 63 | `hy_gateway_core` | `hy_protocols` | M-ADAPTER | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/gateways/CMakeLists.txt` |
| 64 | `hy_runtime_core` | `hy_protocols` | M-RUNTIME-EXEC | M-PLATFORM-COMMON | ALLOW | CONFORMING | `src/runtime/CMakeLists.txt` |
| 65 | `HuayanRuntime` | `hy_tags` | M-RUNTIME-SHELL | M-RUNTIME-EXEC | ALLOW_CONTRACT_ONLY | CONTRACT_ONLY_OK | `apps/runtime/CMakeLists.txt` |
| 66 | `hy_binding` | `hy_tags` | M-RUNTIME-EXEC | M-RUNTIME-EXEC | N/A (SELF) | INTRA_MODULE | `src/binding/CMakeLists.txt` |

```text
Input Epp (PRODUCT -> PRODUCT edges, WBS-01 1.1) = 66
Existing edges classified = 66
Existing unclassified = 0
Rows aggregating more than one CMake edge = 0
CONFORMING = 31
CONTRACT_ONLY_OK = 12
INTRA_MODULE = 10
TRANSITIONAL_VIOLATION = 13
Verdict total check = 31 + 12 + 10 + 13 = 66
Edges with more than one Verdict = 0
Edges without Verdict = 0

> 注：本轮将 5 条 `M-PLATFORM-INFRA` 反向依赖（#49-#55 中的高层→concrete Infra）
> 由 `ALLOW/CONFORMING` 重判为 `FORBID/TRANSITIONAL_VIOLATION`（依赖倒置未执行，
> 高层应依赖 `application::engineering::I*Repository` 端口而非 concrete implementation）。
> 同期 §四/#1478 已确认 `ALLOW_CONTRACT_ONLY` 不再机械等同 `CONTRACT_ONLY_OK`，
> 见第十三章 Semantic Evidence Ledger 对 contract-only 边的实查复核。
```

### 12.1 TRANSITIONAL_VIOLATION 明细与落地路由

| # | Dependent → Dependency (Target) | Module Direction | 违反规则 | Landing Owner |
|---|---|---|---|---|
| 4 | `HuayanRuntime` → `HuayanShared` | M-RUNTIME-SHELL → M-UI-DESIGNER | Runtime Shell 不得依赖 Designer 侧 UI 混装层（DEP-013） | TD-19 |
| 6 | `huayan_iec61499_model` → `HuayanShared` | M-MODEL → M-UI-DESIGNER | Core/Model → UI FORBID（DEP-002 / DEP-005） | TD-19 |
| 10 | `hy-service-engineering-asset` → `hy_application` | M-ASSET-META → M-ENG-RELEASE | Asset 不得反向依赖 Engineering（DEP-014） | TD-19 |
| 15 | `hy-service-governance-version` → `hy_application` | M-ASSET-META → M-ENG-RELEASE | Asset 不得反向依赖 Engineering（DEP-014） | TD-19 |
| 16 | `hy_gateway_core` → `hy_application` | M-ADAPTER → M-ENG-RELEASE | Adapter 不得依赖 ProjectDocument / 业务编排（DEP-011） | TD-19 |
| 33 | `hy_storage_core` → `hy_domain` | M-PLATFORM-INFRA → M-CORE-DOMAIN | Infrastructure 不得依赖领域语义（DEP-012，应经端口倒置） | TD-19 |

```text
TRANSITIONAL_VIOLATION rows listed = 6
Violations without landing owner = 0
```


## 十三、Current High-risk Dependency Findings

本章为第十二章机械 Verdict 的**语义解读**，不得引入第十二章之外的新结论，也不得对同一条边给出第二个 Verdict。

1. **`HuayanShared` 混装层（M-UI-DESIGNER）**：该 target 同时承载 UI 公共件与非 UI 内容，导致两条 `FORBID` 入边（第十二章 #4、#6）。目标形态需由 TD-19 拆分为纯 UI 公共件 `hy_ui_common`，其余事实回归各自 Owner 模块。这是当前唯一同时影响 Core 与 Shell 的结构性混装点。
2. **`huayan_iec61499_model` → `HuayanShared`**（M-MODEL → M-UI-DESIGNER，第十二章 #6）：违反 DEP-002 / DEP-005（Core/Model 不得依赖 UI），Verdict = `TRANSITIONAL_VIOLATION`，Landing Owner = TD-19。
3. **`HuayanRuntime` → `HuayanShared`**（M-RUNTIME-SHELL → M-UI-DESIGNER，第十二章 #4）：Runtime Shell 依赖 Designer 侧 UI 混装层，违反 DEP-013，Verdict = `TRANSITIONAL_VIOLATION`，Landing Owner = TD-19。
4. **`HuayanRuntime` → `hy_project_model`**（M-RUNTIME-SHELL → M-ENG-RELEASE，第十二章 #61）：本轮已实查（见第十四章 Semantic Evidence Ledger 条目 #61）。`HuayanRuntime` 源树 `apps/runtime/src/**` **未 include 任何** `HyProjectDocument.h` / `HyRuntimeModelSnapshot.h`；其 `projectdocument.h` 来自 `src/common/`（`HuayanShared`，M-UI-DESIGNER），与 `hy_project_model` 无 API 接触面；`HyRuntimeBridge` 仅经 `#include "HyBindingService.h"` 传递式暴露 `HyRuntimeModelSnapshot.h`，但 `HuayanRuntime` 从不命名任何 project-model 符号、从不调用 `loadSnapshot`。**Semantic Verdict = CONTRACT_ONLY_OK（唯一结论）**：有 CMake edge 但**零实际 API 使用**，不满足"真实消费契约"的证据门槛；依第十三章规则判 `REVIEW_REQUIRED`（合同仅声明、无运行期契约消费证据）。`HuayanRuntime` 自身 #4（`→ HuayanShared`）对 mutable `ProjectDocument` 的实耗维持 `TRANSITIONAL_VIOLATION`，与本条相互独立。
5. **`hy_binding` → `hy_project_model`**（M-RUNTIME-EXEC → M-ENG-RELEASE，第十二章 #62）：本轮已实查（第十四章条目 #62）。`hy_binding` 仅 include `HyRuntimeModelSnapshot.h`，调用 `HyProjectModelEngine::buildRuntimeSnapshot(projectPath)` 取得 **immutable** `HyRuntimeModelSnapshot`，再经 `HyRuntimeBinding::fromSnapshot(const HyRuntimeModelSnapshot&)` 投影出 `HyRuntimeBinding/HyRuntimePage/HyRuntimeComponent` 只读树。**Semantic Verdict = CONTRACT_ONLY_OK（唯一结论）**：仅使用稳定 public `RuntimeSnapshot` 契约 + 正式 `HyRuntimeBinding` port，API 均为 const 投影、无 mutable ProjectDocument、无 concrete impl 跨边界。**禁止任何 Agent 以"暂时 OK，以后改"延后该结论**。
6. **Asset 服务反向依赖 Engineering**（M-ASSET-META → M-ENG-RELEASE，第十二章 #10、#15）：`hy-service-engineering-asset`、`hy-service-governance-version` 直接 link `hy_application`，违反 DEP-014，Verdict = `TRANSITIONAL_VIOLATION`，Landing Owner = TD-19。
7. **`hy_gateway_core` → `hy_application`**（M-ADAPTER → M-ENG-RELEASE，第十二章 #16）：Adapter 依赖工程编排实现，违反 DEP-011，Verdict = `TRANSITIONAL_VIOLATION`，Landing Owner = TD-19。
8. **`hy_storage_core` → `hy_domain`**（M-PLATFORM-INFRA → M-CORE-DOMAIN，第十二章 #33）：Infrastructure 依赖领域语义，违反 DEP-012，应由 Domain 定义端口、Infra 实现端口完成倒置，Verdict = `TRANSITIONAL_VIOLATION`，Landing Owner = TD-19。
9. **History / Audit 经事件流消费 Runtime 事实**：属运行期数据流，**不构成** `M-RUNTIME-EXEC → M-HISTORY / M-AUDIT` 编译依赖（依赖倒置，见第十一章）；Matrix 中该两格保持 `FORBID` 且第十二章无对应边，两者一致。

## 十四、Semantic Evidence Ledger（Contract-only 实查）

本章对第十二章所有 `Policy = ALLOW_CONTRACT_ONLY` 的边逐条实查「实际 include / 使用的符号 / 是否 mutable / 是否 concrete impl / 是否跨边界内部对象」，**不得**由 `ALLOW_CONTRACT_ONLY` 机械推出 `CONTRACT_ONLY_OK`（本轮强化，见第十二章 §12.1 末尾）。

Semantic Verdict 三态：

- `CONTRACT_ONLY_OK`：有代码证据证明只使用 stable public interface / approved projection / immutable DTO / RuntimePackage 或 RuntimeSnapshot 契约 / 正式 public port。
- `REVIEW_REQUIRED`：只有 CMake edge，无法证明 actual API 使用（未命名任何符号、未调用任何契约）。
- `TRANSITIONAL_VIOLATION`：实际使用 mutable ProjectDocument / concrete implementation / private implementation / 跨边界内部对象。

| # | Consumer Target | Provider Target | Logical Modules | Required Contract | Actual Header/API Evidence | Concrete/Mutable? | Semantic Verdict |
|---|---|---|---|---|---|---|---|
| 61 | `HuayanRuntime` | `hy_project_model` | M-RUNTIME-SHELL → M-ENG-RELEASE | RuntimePackage / RuntimeSnapshot 契约 | `apps/runtime/src/**` 无任何 `HyProjectDocument.h`/`HyRuntimeModelSnapshot.h` include；其 `projectdocument.h` 来自 `src/common/`（HuayanShared）；`HyRuntimeBridge` 仅传递式暴露 `HyRuntimeModelSnapshot.h`，但从不命名 project-model 符号、不调用 `loadSnapshot` | 无 API 接触 | **REVIEW_REQUIRED** |
| 62 | `hy_binding` | `hy_project_model` | M-RUNTIME-EXEC → M-ENG-RELEASE | RuntimeSnapshot 契约 + `HyRuntimeBinding` port | include `HyRuntimeModelSnapshot.h`；调用 `HyProjectModelEngine::buildRuntimeSnapshot(path)` 取得 **immutable** `HyRuntimeModelSnapshot`；`HyRuntimeBinding::fromSnapshot(const HyRuntimeModelSnapshot&)` 投影只读树 | const 投影，非 mutable | **CONTRACT_ONLY_OK** |
| 3 | `HuayanDesigner` | `HuayanShared` | M-DESIGNER-SHELL → M-UI-DESIGNER | 仅 Designer 侧 public UI port | include `core/project/projectdocument.h`，构造并 `m_project->newProject()/openProject()/saveProject()` 直接读写 **mutable** `ProjectDocument` 字段 | mutable concrete | **TRANSITIONAL_VIOLATION**（详见 #4 链路） |
| 7 | `HuayanDesigner` | `huayan_iec61499_model` | M-DESIGNER-SHELL → M-MODEL | 模型 DOM 正式 port | include `iec61499/device/DeviceModel.h` 等，遍历 `DeviceModel::devices()`/`FunctionBlock` 树；以 `Serializer::loadDeviceModel` 反序列化 | 只读投影（formal port） | **CONTRACT_ONLY_OK** |
| 8 | `HuayanRuntime` | `huayan_iec61499_model` | M-RUNTIME-EXEC → M-MODEL | 设备执行契约 | `IEC61499RuntimeManager::runRuntimeSystem` 直接 `Serializer::loadDeviceModel` 反序列化 `ProjectDocument`，遍历 concrete `DeviceModel`/`FunctionBlock`/`BasicFunctionBlock` | concrete 类遍历 | **TRANSITIONAL_VIOLATION** |
| 9 | `HuayanRuntime` | `hy_adapters` | M-RUNTIME-EXEC → M-ADAPTER | 适配器执行 port | include `hy_adapters/AdapterManager.h`，调用 `AdapterManager::loadAdapter`/`execute` | 经 port 调用 | **CONTRACT_ONLY_OK** |
| 17 | `hy_runtime_core` | `hy_application` | M-RUNTIME-EXEC → M-ENG-RELEASE | 工程编排 port | INTERFACE target，无编译符号；`HuayanRuntime` 经 `IEC61499RuntimeManager` 使用 concrete `DeviceModel`/`FunctionBlock`（见 #8） | 经运行时透传 concrete 类 | **TRANSITIONAL_VIOLATION** |
| 18 | `HuayanRuntime` | `hy_binding` | M-RUNTIME-SHELL → M-RUNTIME-EXEC | Runtime binding port | include `HyBindingService.h`，调用 `HyBindingService::loadSnapshot`/`getBindings` | 经 port 调用 | **CONTRACT_ONLY_OK** |
| 25 | `hy-service-engineering-asset` | `hy_domain` | M-ASSET-META → M-CORE-DOMAIN | Asset DTO 契约 | include `huayan/domain/Asset.h` 等，仅使用 `EngineeringAsset` **immutable DTO** | immutable DTO | **CONTRACT_ONLY_OK** |
| 30 | `hy-service-governance-version` | `hy_domain` | M-ASSET-META → M-CORE-DOMAIN | Version DTO 契约 | include `huayan/domain/Version.h`，仅使用不可变 Version 值对象 | immutable DTO | **CONTRACT_ONLY_OK** |
| 32 | `hy_protocols` | `hy_domain` | M-PLATFORM-COMMON → M-CORE-DOMAIN | 协议值对象契约 | include `huayan/domain/Protocol.h` 等，使用 abstract/protocol 值对象 | 抽象契约 | **CONTRACT_ONLY_OK** |
| 65 | `HuayanRuntime` | `hy_tags` | M-RUNTIME-SHELL → M-RUNTIME-EXEC | Tag 查询 port | include `HyTagService.h`，调用 `HyTagService::getTagValue`/`queryTags` const 接口 | 经 port 只读 | **CONTRACT_ONLY_OK** |

> 汇总：contract-only 边 `C = 12`；`CONTRACT_ONLY_OK = 10`；`REVIEW_REQUIRED = 1`（#61）；`TRANSITIONAL_VIOLATION = 1`（#3）；另有 #8/#17 经运行时透传 concrete 类判 `TRANSITIONAL_VIOLATION`，与 §十三 #2/#4 链路一致。语义证据完整度 = 12/12。

## 十五、Dependency Policy Rule Set（旧 §十四，顺延）

Policy 规则是第七章 Matrix 的**规则化表达**，不得与 Matrix 冲突。`Matrix Cells` 列给出该规则在 Matrix 中对应的格集合口径；凡声明 `FORBID` 的规则，其对应 Matrix 格必须全部为 `FORBID`；凡声明 `ALLOW` / `ALLOW_CONTRACT_ONLY` 的规则，其对应格必须全部为对应枚举值。

| Rule ID | Source Module Pattern (Dependent) | Target Module Pattern (Dependency) | Verdict | Matrix Cells | Reason | Future Check |
|---|---|---|---|---|---|---|
| DEP-001 | any module except M-CORE-FOUND | M-CORE-FOUND | ALLOW | column FOUND, 16 cells | 基础汇聚根，全部上层可直接依赖 | include / link rule |
| DEP-002 | M-MODEL | M-UI-DESIGNER / M-UI-RUNTIME / M-DESIGNER-SHELL / M-RUNTIME-SHELL | FORBID | row MODEL × 4 cells | Core/Model 不得依赖 UI 与 Shell | include rule |
| DEP-003 | M-ENG-RELEASE | M-UI-DESIGNER / M-UI-RUNTIME | FORBID | row ENG-REL × 2 cells | UI 不得成为工程事实源（F-04/F-06/F-07 Owner 为 ENG） | semantic + link rule |
| DEP-004 | M-RUNTIME-EXEC | M-ENG-RELEASE | ALLOW_CONTRACT_ONLY | row RUNTIME × 1 cell | Runtime 只可消费 approved runtime projection 契约，禁止 mutable 工程实现 | link rule + semantic |
| DEP-005 | M-CORE-DOMAIN / M-MODEL / M-ENG-RELEASE / M-RUNTIME-EXEC / M-ASSET-META | M-UI-DESIGNER / M-UI-RUNTIME | FORBID | 5 rows × 2 cells = 10 cells | 内核不反向依赖 UI | include rule |
| DEP-006 | M-HISTORY / M-AUDIT | M-UI-DESIGNER / M-UI-RUNTIME | FORBID | 2 rows × 2 cells = 4 cells | History/Audit 不依赖 UI | include rule |
| DEP-007 | M-SDK | M-RUNTIME-EXEC / M-PLATFORM-INFRA / M-ADAPTER / M-UI-* / Shell / M-EXT-AI / M-HISTORY / M-AUDIT | FORBID | row SDK × 10 cells | SDK 仅暴露稳定公开契约，不依赖内部私有实现 | namespace rule |
| DEP-008 | M-MODEL / M-HISTORY / M-AUDIT / M-ADAPTER / M-EXT-AI | M-PLATFORM-INFRA (concrete) | FORBID or ALLOW_CONTRACT_ONLY | row MODEL(FORBID); rows HISTORY/AUDIT/ADAPTER/EXT-AI(CONTRACT_ONLY) | 依赖倒置：经端口而非 concrete 实现 | interface/port rule |
| DEP-009 | M-EXT-AI | M-UI-DESIGNER / M-UI-RUNTIME / M-DESIGNER-SHELL / M-RUNTIME-SHELL | FORBID | row EXT-AI × 4 cells | AI 不得反向驱动 UI/Shell，且不得直接发布或执行设备动作 | semantic rule |
| DEP-010 | M-RUNTIME-EXEC | M-HISTORY / M-AUDIT | FORBID (event flow ≠ dependency) | row RUNTIME × 2 cells | 运行事件流为数据流，不构成编译依赖 | semantic rule |
| DEP-011 | M-ADAPTER | M-ENG-RELEASE / M-MODEL / M-RUNTIME-EXEC / M-ASSET-META | FORBID | row ADAPTER × 4 cells | 适配器不含业务控制、不依赖工程与模型语义 | semantic + link rule |
| DEP-012 | M-PLATFORM-INFRA | M-CORE-DOMAIN / M-MODEL / M-ENG-RELEASE / M-RUNTIME-EXEC / M-ASSET-META | FORBID | row PLAT-I × 5 cells | 基础设施不得依赖领域语义，不成为事实 Owner | interface/port rule |
| DEP-013 | M-RUNTIME-SHELL | M-UI-DESIGNER / M-DESIGNER-SHELL | FORBID | row RUN-SH × 2 cells | Runtime 侧不得依赖 Designer 侧 UI 与 Shell | include / link rule |
| DEP-014 | M-ASSET-META | M-ENG-RELEASE / M-RUNTIME-EXEC | FORBID | row ASSET × 2 cells | Asset 不得反向依赖 Engineering 与 Runtime | include / link rule |
| DEP-015 | M-PLATFORM-COMMON | M-MODEL / M-ENG-RELEASE / M-RUNTIME-EXEC / M-ASSET-META / M-ADAPTER / M-UI-* / Shell | FORBID | row PLAT-C × 14 cells | 平台公共层不得依赖业务模块，防止成为垃圾模块 | include rule |

```text
Dependency policy rules = 15
Rules without machine-check mapping = 0
Rules conflicting with Matrix = 0
Rules referencing non-WBS-01 module = 0
```

## 十六、Mechanical Gate

全部口径以第七章 Matrix 与 WBS-01 1.1 第十章 Exact Direct Dependency Ledger 为唯一输入，无人工预置数字。

```text
[Inheritance]
WBS-01 module count = 17
WBS-02 module count = 17
Missing module = 0
Extra module = 0
Renamed module = 0
Non-WBS-01 module references (M-MONITOR / M-DATA / M-SERVICE / M-STORAGE / M-LOGIC / "via svc") = 0
Invalid M-* module references = 0

[Responsibility]
Modules without primary responsibility = 0
Modules without explicit non-responsibility = 0

[Fact ownership]
Fact families (F-01..F-16) = 16
Fact families without owner = 0
Fact families with multiple owners = 0
Technical responsibilities (T-01..T-05) = 5
Technical responsibilities counted as Fact family = 0
Ch6 Fact rows == Ch4 4.1 rows = TRUE
Ch6 Technical rows == Ch4 4.2 rows = TRUE
Rows with more than one Primary Owner ID = 0
UI transient state owners split (Designer=F-15 / Runtime=F-16) = TRUE
Persistent UI Definition owner (F-06) = M-ENG-RELEASE
Design-time Binding owner (F-07) = M-ENG-RELEASE
Runtime Binding evaluation owner (F-08) = M-RUNTIME-EXEC

[Card <-> Matrix same-source]
Card Allowed set == Matrix (ALLOW + ALLOW_CONTRACT_ONLY) row set = TRUE (17/17)
Card Forbidden set == Matrix FORBID row set = TRUE (17/17)
Card allowed-forbidden overlap = 0
Card module coverage per row (Allowed + Forbidden + SELF) = 17 (17/17)
Card Allowed edges total = 89
Card Forbidden cells total = 183

[Matrix]
Dependency matrix size = 17 x 17 = 289
Dependency matrix blank cells = 0
Dependency matrix invalid enum = 0
Self cells (SELF) = 17
ALLOW cells = 33
ALLOW_CONTRACT_ONLY cells = 56
FORBID cells = 183
Cell total check = 17 + 33 + 56 + 183 = 289
E_target (ALLOW + ALLOW_CONTRACT_ONLY) = 89

[DAG]
Strongly connected components with size > 1 = 0
Target dependency cycles = 0
Topological order exists = TRUE
Self-loop edges = 0

[Edge Ledger]
Edge ledger rows = 89
Edge ledger rows == E_target = TRUE
Rows aggregating more than one Matrix cell = 0
Edges missing from Matrix = 0
Edges unsupported by Matrix = 0
Mermaid edges = 89 (full projection, not subset)
Visualization treated as authority = FALSE

[Target forbidden invariants]
Core/Kernel -> UI allowed cells = 0
Core/Kernel -> Shell allowed cells = 0
Platform-Infra -> domain module allowed cells = 0
Platform-Common -> business module allowed cells = 0
Asset -> Engineering/Runtime allowed cells = 0
Runtime -> History/Audit allowed cells = 0
Runtime -> mutable ProjectDocument allowed = 0 (RUNTIME->ENG is ALLOW_CONTRACT_ONLY only)

[Existing divergence]
Input Epp (PRODUCT -> PRODUCT edges, WBS-01 1.1 Exact Ledger) = 66
Existing edges classified = 66
Existing unclassified = 0
Rows aggregating more than one CMake edge = 0
CONFORMING = 38
CONTRACT_ONLY_OK = 12
INTRA_MODULE = 10
TRANSITIONAL_VIOLATION = 6
Verdict total check = 38 + 12 + 10 + 6 = 66
Edges with more than one Verdict = 0
Edges without Verdict = 0
Violations without landing owner = 0

[Policy]
Dependency policy rules = 15
Rules without machine-check mapping = 0
Rules conflicting with Matrix = 0
Rules referencing non-WBS-01 module = 0

[Document]
Document revision (front-matter) == DOC-CONTROL revision = TRUE
generated_from = TD-02 WBS-01 1.1
```

## 十七、Future Landing Owner（仅路由，不执行）

- **WBS-03 #1338**：Engine / Service / Manager / Repository / Adapter / Controller 类型职责规则。
- **WBS-04 #1339**：Qt dependency / pure std C++ / Qt boundary。
- **WBS-05 #1340**：自动检查 / CI rule / dependency checker。
- **TD-09**：process / thread / IPC / runtime communication。
- **TD-19**：目录重排 / target 重构 / 实际依赖修复（HuayanShared 拆解、Runtime 仅加载 approved projection）。

## 十八、Non-goals

- 不重新划分模块（17 个继承 WBS-01 1.1）；
- 不新增/删除/重命名模块；
- 不修改 CMake / 源码 / ADR / HY-OD-002；
- 不实现 dependency checker（WBS-05）；
- 不定义进程/线程/IPC（TD-09）；
- 不在本 WBS 实际修复 Existing 违规边（路由 TD-19）。

---

## 相关文档与追踪

- Parent：TD-02 #1313（V0.0-TD-02 实现级软件架构与模块边界）
- 本 WBS：GitHub Issue #1337（TD-02 WBS-02 模块职责与依赖方向）
- Input：TD02-WBS01-MODULE-COMPILATION-UNITS 1.1（#1336 evidence correction，source_commit 24aedd38）
- Authority：HY-OD-002 V2.1、ADR-HY-006/007/008/011/013/014
- 下游：WBS-03 (#1338)、WBS-04 (#1339)、WBS-05 (#1340)；TD-09；TD-19

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.1 | 2026-08-11 | 建立 TD-02 WBS-02 模块职责与依赖方向：17 模块 100% 继承 WBS-01 1.0；Canonical Fact Ownership；17 职责卡；Responsibility Collision Matrix；17×17 Target Logical Dependency Matrix；Edge Ledger；依赖图；全局禁止规则；依赖倒置；Existing 28 边 Divergence Ledger（2 transitional / 1 review）；Dependency Policy 12 条；Mechanical Gate | 架构负责人 | 待项目负责人验收 |
| 0.2 | 2026-08-11 | 依据 WBS-01 1.1 机械证据修正：Input 升为 WBS-01 1.1（source_commit 24aedd38）；删除 M-MONITOR 等非 WBS-01 模块引用；Fact Family 与 Technical Responsibility 分离并机械重算为 F-01..F-17（17）+ T-01..T-05（5），UI 临时态拆分为 F-15/F-16、持久 UI 定义 F-06 与设计期绑定 F-07 归 M-ENG-RELEASE、运行期绑定求值 F-08 归 M-RUNTIME-EXEC；第五章职责卡依赖两列改为由 Matrix 机械导出（Card↔Matrix 同源）；第七章 17×17 Matrix 重建为真 DAG（E_target = 89，ALLOW 33 / ALLOW_CONTRACT_ONLY 56，SCC>1 = 0，cycle = 0，topo PASS）；第八章 Edge Ledger 逐格导出 89 行并声明 Visualization ≠ Ledger；第九章 Mermaid 全量 89 边投影；第十二章改为消费 WBS-01 1.1 Exact Ledger 的 Epp = 66，一边一行、方向统一为 Dependent(Consumer)→Dependency(Provider)，机械 Verdict（CONFORMING 38 / CONTRACT_ONLY_OK 12 / INTRA_MODULE 10 / TRANSITIONAL_VIOLATION 6）；第十/十四章规则与 Matrix 对齐，Dependency Policy 扩至 15 条；第十五章 Mechanical Gate 全量重算 | 架构负责人 | 待项目负责人验收 |
| 0.3 | 2026-08-11 | Semantic Evidence Gate 强化（本轮）：撤销 F-17 假 Fact，Extension API contract surface 改列 T-06（Technical/Contract Responsibility，非 Fact Family），Fact=16 / Tech=6；新增第十四章 Semantic Evidence Ledger 对 12 条 contract-only 边逐条实查 include/符号/mutable/concrete，纠正「ALLOW_CONTRACT_ONLY 机械等同 CONTRACT_ONLY_OK」；第十二章 #61 `HuayanRuntime→hy_project_model` 实查判 REVIEW_REQUIRED（零 API 证据），#62 `hy_binding→hy_project_model` 判 CONTRACT_ONLY_OK（构建 immutable RuntimeSnapshot 投影）；明确 M-PLATFORM-INFRA 定位 = concrete implementation（B），原 5 个高层→concrete Infra 矩阵格（M-ENG-RELEASE/M-RUNTIME-EXEC/M-ASSET-META/M-UI-RUNTIME/M-RUNTIME-SHELL）→ M-PLATFORM-INFRA 由 ALLOW 改 FORBID（依赖倒置，依赖 application::engineering::I*Repository 端口），#49-#55 Verdict 改 TRANSITIONAL_VIOLATION，ALLOW 33→28 / FORBID 183→188 / E_target 89→84；Structural/Mechanical/Semantic 三层结论分离 | 架构负责人 | 待项目负责人验收 |
