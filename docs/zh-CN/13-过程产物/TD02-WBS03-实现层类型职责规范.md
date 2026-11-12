---
doc_id: TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES
title: TD-02 WBS-03 实现层类型职责规范
locale: zh-CN
document_type: design-deliverable
source_role: canonical
normative_level: informational
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: version-bound
document_revision: "1.0"
product_baseline: V0.0.0.0
product_stage: V0.0
owner: architecture-owner
author: 架构负责人
reviewers:
  - project-owner
approver: 项目负责人
approved_on: 2026-08-12
effective_on: 2026-08-12
last_reviewed: 2026-08-12
review_due: 2027-02-12
classification: internal
retention_class: product-lifecycle
source_doc_id: TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES
source_commit: 8513c8a3c799178166051727f5fd8c5cc666c5ce
supersedes: []
trace_links: ["#1313", "#1338", "TD01-WBS03"]
generated_from: TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES 1.0
---

# TD-02 WBS-03 实现层类型职责规范

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES | 1.0 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-12 | 2026-08-12 |
<!-- DOC-CONTROL:END -->

## 目的

在 TD-02 WBS-01（模块与编译单元基线）与 WBS-02（模块职责与依赖方向基线）之上，冻结**实现层类型职责规范**：对代码中实际存在的 `Engine / Service / Manager / Repository / Adapter / Controller` 六类类型给出职责定义、生命周期与状态所有权约束、依赖/协作规则、命名规则与反模式，并对现有代码逐一登记证据、给出分类结论。本 WBS 不重新划分模块，不新增类型类别，不修改任何源码 / CMake / ADR / HY-OD-002。

本修订版（revision 0.1，Final Gate 修复版）核心变更：

1. 建立 **Evidence Universe**（NamedSuffixCandidates ∪ RoleEquivalentImplementations），覆盖全部 90 项证据；
2. **两轴分离**：Type Responsibility Verdict 与 Architecture Conformance 独立判定；
3. Canonical Category 严格闭合为 8 终态，Specialization 独立枚举；
4. Mechanical Gate 分层：Normative（全 0 FAIL）+ Existing Gap Metrics（当前代码债务事实）；
5. 验证命令使用真实仓库路径，Validation 结果如实记录（含 `FAIL / EXISTING BASELINE DRIFT` 分类，不伪造 PASS）。

## 适用范围

本 WBS 仅冻结：

- 六类实现层类型（Engine / Service / Manager / Repository / Adapter / Controller）的 Responsibility Card（负责 / 不负责）；
- 类型生命周期与状态所有权（State Ownership）要求；
- 类型间依赖 / 协作规则与命名规则；
- Canonical Category 闭合终态（8 个）与 Specialization 枚举；
- 两轴 Verdict 体系（Type Responsibility Verdict 与 Architecture Conformance）；
- Evidence Universe（90 项）的 Evidence Ledger 与两轴分类 Verdict；
- Manager 专项证据 Gate（两轴输出）；
- Mechanical Gate（Normative 全 0 + Existing Gap Metrics）与 Gap Ledger；
- WBS-05 / TD-19 交接路由。

## 目标读者

- 实现级开发 Agent / 工程师（新增类型命名与职责归属判断）；
- 架构负责人 / 项目负责人（类型治理与评审）；
- WBS-05（类型职责治理）与 TD-19（依赖治理）承接方。

## 约束与限制

- Canonical Category 集合严格闭合为 8 终态（六类 + `SPLIT_RESPONSIBILITY` + `REVIEW_REQUIRED`），不得新增类别；`SPLIT_REQUIRED` 为废弃术语；
- 模块集合严格继承 WBS-01 1.1（17 个）与 WBS-02 1.0 的全部事实（Fact F=16、Technical T=6）；
- 本修订版仅允许修改 `TD02-WBS03-实现层类型职责规范.md` 一个文件；不修改源码 / CMake / schema / tests / WBS-01 / WBS-02 / HY-OD-002 / ADR；
- 本 WBS 只做**证据登记与分类判定**；MISNAMED_OR_OVERLOADED、TRANSITIONAL_VIOLATION 与证据缺口是 Gap 记录项，路由 WBS-05 / TD-19，不是本任务的停止条件；
- 不新建 PR、不启动 #1339、不 merge、不 close #1338；保持 PR OPEN / Draft；
- Qt / pure C++ 边界属 #1339 WBS-04 范围，本 WBS 不处理。

## 一、规范来源与优先级

执行优先级（高 → 低）：

1. 当前 Project Owner 明确裁决；
2. 根 `AGENTS.md`；
3. `.agents/registry.json` 任务路由；
4. `.agents/rules/`；
5. 当前 GitHub Atomic Task 与 Pull Request；
6. 具体 Skill / 模板 / 共享记忆摘要。

产品与工程事实源（正式所有者）：

- 产品定义、需求规格、模型体系设计 → 对应正式文档；
- 架构与 ADR → 架构决策记录；
- Schema / 代码 / CMake / 部署 / 测试 → 机器事实；
- 当前 GitHub Issue / PR → 任务事实。

> 本规范派生自 WBS-01（`TD02-WBS01-MODULE-COMPILATION-UNITS 1.1`）与 WBS-02（`TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES 1.0`，source_commit `8513c8a3`）。两份已生效事实互斥时，列出冲突并停止相关设计，不得自行选择。

## 二、Canonical Category 闭合体系

Canonical Category 为**严格闭合枚举**，仅允许以下 8 个终态：

| # | Canonical Category | 含义 |
| --- | --- | --- |
| 1 | `Engine` | 承担状态机 / 求值 / 执行循环等引擎职责 |
| 2 | `Service` | 承担应用用例编排 / 领域服务契约实现职责 |
| 3 | `Manager` | 承担资源集合管理与生命周期协调职责 |
| 4 | `Repository` | 承担持久化 / 状态存储访问职责 |
| 5 | `Adapter` | 承担外部系统 / 协议 / 网关接入适配职责 |
| 6 | `Controller` | 承担 UI 交互 / 命令分发 / 会话控制职责 |
| 7 | `SPLIT_RESPONSIBILITY` | 单一类型实际混合 ≥2 个 Canonical 职责，需拆分 |
| 8 | `REVIEW_REQUIRED` | 证据不足以机械归类，需人工复核 |

### 2.1 禁止出现的"伪类别"

以下写法**禁止**作为 Canonical Category 出现（必须拆到 Specialization 与 Verdict 表达）：

```text
Engine(port)        →  Canonical=Engine, Specialization=port
Service(port)       →  Canonical=Service, Specialization=port
Repository(port)    →  Canonical=Repository, Specialization=port
Repository(impl)    →  Canonical=Repository, Specialization=impl
Adapter(port)       →  Canonical=Adapter, Specialization=port
非 Manager          →  不成立，分类必须以证据为准
非 Repository       →  不成立，分类必须以证据为准
```

### 2.2 闭合检查

- 任何类型的 Canonical Category 必须属于上表 8 终态；
- `SPLIT_REQUIRED` 为废弃术语，全文统一使用 `SPLIT_RESPONSIBILITY`（本文件仅在此处与第 10 章作"废弃声明"性提及，无有效引用，stale refs = 0）；
- Decision Tree 中不得把"禁止 / 禁用 Manager / Repository(port)"等**动作**当作 terminal，这些必须以 `Canonical Category + Specialization + Current Name Verdict` 表达（见第 10 章）。

## 三、Specialization 枚举

Specialization 描述类型的**实现形态**，**不是第七类职责**。当前使用枚举（可按证据扩展）：

| Specialization | 含义 | 示例 |
| --- | --- | --- |
| `port` | 抽象接口 / 契约端口（纯虚或 INTERFACE） | `IProjectRepository` |
| `impl` | 接口的具体实现（concrete class） | `ProjectRepository` |
| `mock` | 测试 / 仿真桩实现 | `MockTagService` |
| `static` | 显式单例 / 静态注册表实现 | `I18nManager`、`FBTypeRegistry` |
| `memory` | 内存态存储 / 无持久化字节实现 | `RuntimeRepository` |
| `protocol-internal` | 协议客户端内部实现（非仓库语义） | `ModbusRepository` |
| `none` | 不适用（无特定形态） | `CanvasController` |

## 四、六类 Responsibility Card

> 本六卡方向已确认，本修订版**不改变基本方向**，仅补充 Specialization 与两轴 Verdict 输出要求。

### 4.1 Engine Card

- **职责**：状态机求值、表达式/规则求值、执行循环、事件路由与数据传播的执行内核。
- **owned_resource**：执行上下文、状态机实例、调度状态。
- **lifecycle**：与承载进程/执行会话一致。
- **invariant**：执行不变量（如 ECC 状态合法、无悬空事件）。
- **命名**：以 `Engine` 结尾或名实相符（如 `ECCEngine`）。
- **Specialization 适用**：`port`（引擎契约）、`impl`（引擎实现）。
- **禁止**：把"执行"责任混入模型语义模块（M-MODEL 不拥有运行执行事实，见 WBS-02 F-09）。

### 4.2 Service Card

- **职责**：应用用例编排 / 领域服务契约实现；依赖**端口**（I\*Service / I\*Repository），不依赖具体持久化实现。
- **owned_resource**：用例会话状态。
- **lifecycle**：与服务进程一致。
- **invariant**：用例不变量（如命令执行事务一致）。
- **命名**：以 `Service` 结尾或名实相符。
- **Specialization 适用**：`port`、`impl`、`mock`、`memory`。
- **依赖倒置**：`ServiceImpl` 类不得直接 include / 持有 concrete Repository；必须经 `I*Repository` 端口。
- **禁止**：把协议客户端 / 持久化细节塞进 Service；Service 不得自行承担 Engine 语义（规则求值 / 执行循环）。

### 4.3 Manager Card

- **职责**：资源集合管理、注册中心、生命周期协调（owned_resource + lifecycle + invariant 三要素）。
- **owned_resource**：所管理的资源集合。
- **lifecycle**：与承载进程一致（显式单例需声明生命周期与不变量）。
- **invariant**：集合一致性（如注册表无重复、引用合法）。
- **命名**：以 `Manager` 结尾或名实相符（`*Registry` 可视为 Manager 语义）。
- **Specialization 适用**：`static`（显式单例）。
- **Manager Gate**：每个 Manager 必须登记三要素，并额外输出两轴 Verdict（见第 9 章）。三要素齐全**不自动**推出 `WBS02_CONFORMING`。

### 4.4 Repository Card

- **职责**：持久化 / 状态存储访问；`port` 为存储契约，`impl` 为存储实现。
- **owned_resource**：持久化数据 / 存储句柄。
- **lifecycle**：与承载进程/存储会话一致。
- **invariant**：存储一致性、幂等读写。
- **命名**：以 `Repository` 结尾；**禁止**把协议客户端命名为 Repository（见第 10 章 Repository 决策树）。
- **Specialization 适用**：`port`、`impl`、`memory`、`protocol-internal`。
- **WBS-02 T-01**：持久化字节 / IO / 文件系统机制 Owner = `M-PLATFORM-INFRA`；具体 repository 实现可位于 M-PLATFORM-INFRA 或各领域模块经稳定端口。

### 4.5 Adapter Card

- **职责**：外部系统 / 协议 / 网关接入适配（协议 client、网关适配、端口映射）。
- **owned_resource**：协议会话 / 连接状态。
- **lifecycle**：与连接/网关会话一致。
- **invariant**：连接不变量、协议状态机合法。
- **命名**：以 `Adapter` / `Client` / `Gateway` 结尾或名实相符；协议客户端**不得**命名为 `Repository` 或 `Service`（名实错位）。
- **Specialization 适用**：`port`、`impl`、`mock`、`protocol-internal`。

### 4.6 Controller Card

- **职责**：UI 交互控制、命令分发、会话 / 画布 / 编辑器控制。
- **owned_resource**：界面会话状态。
- **lifecycle**：与视图/编辑器会话一致。
- **invariant**：UI 状态一致性（无悬空引用、命令队列有序）。
- **命名**：以 `Controller` 结尾或名实相符（如 `CanvasController` 承担画布交互控制）。
- **Specialization 适用**：`none`、`impl`。

## 五、两轴 Verdict 体系

本规范**明确分离**两个独立判定轴，禁止合并：

### 5.1 轴一：Type Responsibility Verdict

只回答一个问题：**这个类型的实际职责是否符合其 Canonical Category？**

枚举（严格）：

```text
CONFORMING                   职责与类别一致
ACCEPTABLE_SPECIALIZATION    职责一致，且以合法 Specialization 呈现
REVIEW_REQUIRED              证据不足 / 职责与命名轻微偏差，需复核
MISNAMED_OR_OVERLOADED       名称与职责明显不符，或单一类型承担多职责
```

### 5.2 轴二：Architecture Conformance

单独回答：**它当前所在模块、事实所有权、依赖方向是否符合 WBS-01 / WBS-02？**

枚举（严格）：

```text
WBS02_CONFORMING        模块归属 + 事实所有权 + 依赖方向均符合
TRANSITIONAL_VIOLATION  存在模块错位 / 依赖倒置违反 / 事实所有权越界（当前代码债务）
REVIEW_REQUIRED         证据不足以机械判定，需人工核对
```

### 5.3 判定独立性

- `CONFORMING` 只用于轴一，**不得**承载"模块位置正确 / 事实所有权正确 / 依赖倒置正确"等轴二语义；
- 两轴可组合出现，例如：
  - `CONFORMING + WBS02_CONFORMING`：类型与模块均正确；
  - `CONFORMING + TRANSITIONAL_VIOLATION`：类型职责正确，但所在模块 / 依赖方向违反 WBS-02（如 `ProjectServiceImpl`）；
  - `MISNAMED_OR_OVERLOADED + TRANSITIONAL_VIOLATION`：类型名实不符且模块/依赖违规（如协议类 Repository）。

## 六、Evidence Universe：定义与扫描方法

### 6.1 定义

```text
EvidenceUniverse = NamedSuffixCandidates
                 UNION
                 RoleEquivalentImplementations
```

- **NamedSuffixCandidates**：类名以 `Engine / Service / Manager / Repository / Adapter / Controller` 结尾的既有类型（排除前置声明与 export 宏误报）。
- **RoleEquivalentImplementations**：名称不以六类后缀结尾、但实际承担六类核心职责的关键实现（全量 `*ServiceImpl` 及扫描确认的 Registry / Client / Executor 等）。

### 6.2 本轮扫描结果（可复现，脚本见 6.3）

```text
NamedSuffixCandidates          = 70
  ├─ Engine                    = 4
  ├─ Service                   = 29
  ├─ Manager                   = 7
  ├─ Repository                = 20
  ├─ Adapter                   = 7
  └─ Controller                = 3

RoleEquivalentImplementations  = 20
  ├─ *ServiceImpl (全量)       = 13
  │   MqttServiceImpl  ModbusServiceImpl  OpcuaServiceImpl
  │   RuntimeServiceImpl  BindingServiceImpl  MonitorServiceImpl
  │   HistoryServiceImpl  ProjectServiceImpl  AssetServiceImpl
  │   DeploymentServiceImpl  PackageServiceImpl
  │   ReleaseServiceImpl  VersionServiceImpl
  ├─ ModbusClient   (src/common/core/services/impl/modbusclient.h)
  ├─ ActionExecutor (apps/runtime/src/control/ActionExecutor.h)
  ├─ RustFSClient   (src/storage/rustfs/rustfs_client.h)
  ├─ TagRegistry    (src/runtime/include/huayan/runtime/tag/TagRegistry.h)
  ├─ FBTypeRegistry (src/iec61499/FBTypeRegistry.h)
  ├─ SIFBRegistry   (src/iec61499/SIFBRegistry.h)
  └─ HyGatewayRegistry (src/gateways/core/hy_gateway_registry.h)

EvidenceUniverse              = 90
  duplicate symbol / path     = 0
  unclassified                = 0
  Classified                  = 90
```

> 说明：`*ServiceImpl` 必须独立登记证据，不得以"ServiceImpl 语义继承 I\*Service，因此不检查"豁免。每个实现均需读取 header / constructor / base class / member dependencies / include / actual calls / state ownership / repository 依赖（见第 8 章证据摘录）。

### 6.3 可复现扫描脚本

扫描逻辑（等价实现）位于 `/tmp/wbs03_scan.py`（临时统计脚本，不进入仓库），其正则：

- NamedSuffix：`\b(?:class|struct)\s+((?:[A-Z][A-Z0-9_]*\s+){0,2}[A-Za-z_][A-Za-z0-9_]*(?:Engine|Service|Manager|Repository|Adapter|Controller))\b`，排除以 `;` 结尾的前置声明行；
- RoleEquivalent：6.2 所列 20 个 symbol 在指定路径逐一核对 `class/struct <Name>` 定义存在。

## 七、Evidence Ledger（90 项）

> 每个 Existing candidate / implementation 登记 15 个字段：
> `ID / Symbol / File Path / CMake Target / Current WBS-01 Module / Canonical Category / Specialization / Actual Responsibility Evidence / Actual State Ownership / Actual Lifecycle / Type Responsibility Verdict / Architecture Conformance / Target Landing Module / Evidence Confidence / Known Issue or Gap Reference`

### 7.1 Service（40 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| S01 | IAssetService | src/application/include/huayan/application/engineering/IAssetService.h | hy_application (INTERFACE) | M-CORE-DOMAIN (契约候选) | Service | port | 资产服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ASSET-META | high | — |
| S02 | IDeploymentService | src/application/include/huayan/application/engineering/IDeploymentService.h | hy_application | M-CORE-DOMAIN | Service | port | 部署服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S03 | IPackageService | src/application/include/huayan/application/engineering/IPackageService.h | hy_application | M-CORE-DOMAIN | Service | port | 打包服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S04 | IProjectService | src/application/include/huayan/application/engineering/IProjectService.h | hy_application | M-CORE-DOMAIN | Service | port | 工程服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S05 | IReleaseService | src/application/include/huayan/application/engineering/IReleaseService.h | hy_application | M-CORE-DOMAIN | Service | port | 发布服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S06 | IVersionService | src/application/include/huayan/application/governance/IVersionService.h | hy_application | M-CORE-DOMAIN | Service | port | 版本服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ASSET-META | high | — |
| S07 | IProjectQueryService | src/application/include/huayan/application/project/ProjectService.h | hy_application | M-CORE-DOMAIN | Service | port | 工程查询服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S08 | IProjectCommandService | src/application/include/huayan/application/project/ProjectService.h | hy_application | M-CORE-DOMAIN | Service | port | 工程命令服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S09 | IEngineService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 引擎运行服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S10 | IStateService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 状态服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S11 | IRuleService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 规则服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S12 | IActionService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 动作服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S13 | IAlarmService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 告警服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S14 | ITrendService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 趋势服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S15 | IBindingService | src/application/include/huayan/application/runtime/IRuntimeServices.h | hy_application | M-CORE-DOMAIN | Service | port | 绑定服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S16 | ITagQueryService | src/application/include/huayan/application/tag/TagService.h | hy_application | M-CORE-DOMAIN | Service | port | 标签查询服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S17 | ITagCommandService | src/application/include/huayan/application/tag/TagService.h | hy_application | M-CORE-DOMAIN | Service | port | 标签命令服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S18 | ITagSubscriptionService | src/application/include/huayan/application/tag/TagService.h | hy_application | M-CORE-DOMAIN | Service | port | 标签订阅服务契约接口 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S19 | IAlarmService | src/common/core/services/ialarmservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | port | 告警契约接口承载于共享库 | 无 | 接口 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G8 |
| S20 | IHistoryService | src/common/core/services/ihistoryservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | port | 历史契约接口承载于共享库 | 无 | 接口 | CONFORMING | TRANSITIONAL_VIOLATION | M-HISTORY | high | G8 |
| S21 | ITagService | src/common/core/services/itagservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | port | 标签契约接口承载于共享库 | 无 | 接口 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G8 |
| S22 | IAuthService | src/contracts/services/iauthservice.h | contracts 契约库 | M-CORE-DOMAIN (候选) | Service | port | 认证服务契约接口 | 无 | 接口 | CONFORMING | REVIEW_REQUIRED | M-CORE-DOMAIN | medium | G9 |
| S23 | HyBindingService | src/binding/hy_binding_service.h | hy_binding | M-RUNTIME-EXEC (TCU-BINDING) | Service | impl | 绑定管理/求值服务实现 | 绑定内存状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S24 | HyTagService | src/tags/hy_tag_service.h | hy_tags | M-RUNTIME-EXEC (TCU-TAGS) | Service | impl | 标签服务实现 | tag 注册表状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| S25 | AlarmService | src/common/core/services/impl/alarmservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | impl | 告警服务实现（rule CRUD/评估） | 告警集合 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G8 |
| S26 | HistoryService | src/common/core/services/impl/historyservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | impl | 历史服务实现 | 历史记录 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-HISTORY | high | G8 |
| S27 | MemoryTrendService | src/common/core/services/impl/memorytrendservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | memory | 内存趋势服务 | 内存趋势缓冲 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G8 |
| S28 | MockTagService | src/common/core/services/mocktagservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | mock | 测试标签服务桩 | 无 | 测试 | CONFORMING | REVIEW_REQUIRED | M-RUNTIME-EXEC | medium | G8/G9 |
| S29 | StaticTagService | src/common/core/services/statictagservice.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Service | static | 静态标签服务 | 静态表 | 进程内 | CONFORMING | REVIEW_REQUIRED | M-RUNTIME-EXEC | medium | G8/G9 |
| S30 | ProjectServiceImpl | services/hy-service-engineering-project/src/ProjectServiceImpl.h | hy-service-engineering-project | M-ENG-RELEASE | Service | impl | 工程用例服务；**header 直接 include `ProjectRepository.h`**（concrete infra）而 member 为 IProjectRepository → 依赖倒置违反 | 工程聚合状态经 IProjectRepository | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-ENG-RELEASE | high | G4 |
| S31 | AssetServiceImpl | services/hy-service-engineering-asset/src/AssetServiceImpl.h | hy-service-engineering-asset | M-ASSET-META | Service | impl | 资产用例服务，依赖 IAssetRepository 端口 | 资产状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ASSET-META | high | — |
| S32 | DeploymentServiceImpl | services/hy-service-engineering-deployment/src/DeploymentServiceImpl.h | hy-service-engineering-deployment | M-ENG-RELEASE | Service | impl | 部署用例服务，依赖端口 | 部署状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S33 | PackageServiceImpl | services/hy-service-engineering-package/src/PackageServiceImpl.h | hy-service-engineering-package | M-ENG-RELEASE | Service | impl | 打包用例服务，依赖端口 | 打包状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S34 | ReleaseServiceImpl | services/hy-service-engineering-release/src/ReleaseServiceImpl.h | hy-service-engineering-release | M-ENG-RELEASE | Service | impl | 发布用例服务，依赖端口 | 发布状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| S35 | VersionServiceImpl | services/hy-service-governance-version/src/VersionServiceImpl.h | hy-service-governance-version | M-ASSET-META | Service | impl | 版本用例服务，依赖 IVersionRepository 端口 | 版本状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ASSET-META | high | — |
| S36 | RuntimeServiceImpl | services/hy-service-runtime-engine/src/RuntimeServiceImpl.h | hy-service-runtime-engine | M-RUNTIME-EXEC | Service | impl | "运行引擎服务"，namespace `huayan::infrastructure::runtime`；直接持有 **concrete RuntimeRepository**；含规则求值 `evaluateAndAct` / 启动语义 → Engine 语义嫌疑 | 运行时状态 | 进程内 | REVIEW_REQUIRED | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G4 |
| S37 | BindingServiceImpl | services/hy-service-runtime-binding/src/BindingServiceImpl.h | hy-service-runtime-binding | M-RUNTIME-EXEC | Service | impl | namespace infrastructure::runtime；直接持有 **concrete BindingRepository** | 绑定状态 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G4 |
| S38 | MonitorServiceImpl | services/hy-service-runtime-monitor/src/MonitorServiceImpl.h | hy-service-runtime-monitor | M-RUNTIME-EXEC | Service | impl | namespace infrastructure::runtime；直接持有 **concrete MonitorRepository** | 监测状态 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G4 |
| S39 | HistoryServiceImpl | services/hy-service-storage-history/src/HistoryServiceImpl.h | hy-service-storage-history | M-HISTORY | Service | impl | 直接持有 **concrete HistoryRepository**（非 IHistoryRepository port） | 历史记录 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-HISTORY | high | G4 |
| S40 | TagRegistry | src/runtime/include/huayan/runtime/tag/TagRegistry.h | hy_runtime_core (INTERFACE) | M-RUNTIME-EXEC | Service | memory | 实现 `ITagQueryService` / `ITagCommandService`，内部 unordered_map 内存存储 | tag 值状态 | 进程内 | ACCEPTABLE_SPECIALIZATION | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |

### 7.2 Manager（8 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M01 | I18nManager | apps/common/i18n/I18nManager.h | TCU-I18N (apps) | M-UI-DESIGNER | Manager | static | 翻译资源管理；显式单例 `instance()`，私有构造，**无 invariant 声明**（header 仅单例 + 资源成员，未声明一致性约束） | 翻译表/基目录 | 进程级单例 | REVIEW_REQUIRED | WBS02_CONFORMING | M-UI-DESIGNER | high | G7 |
| M02 | MqttConnectionManager | apps/designer/src/online/MqttConnectionManager.h | TCU-DESIGNER (apps) | M-UI-DESIGNER | Manager | none | 设计器在线 MQTT 连接管理 | 连接状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-UI-DESIGNER | high | — |
| M03 | OnlineConfigManager | apps/designer/src/online/OnlineConfigManager.h | TCU-DESIGNER (apps) | M-UI-DESIGNER | Manager | none | 在线配置管理 | 配置状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-UI-DESIGNER | high | — |
| M04 | DataSourceManager | src/common/core/services/datasourcemanager.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Manager | none | 数据源集合管理 | 数据源集合 | 进程内 | CONFORMING | REVIEW_REQUIRED | M-RUNTIME-EXEC | medium | G8/G9 |
| M05 | SeqManager | src/gateways/mqtt-bus/sparkplug_contract.h | hy_gateway | M-ADAPTER | Manager | none | Sparkplug 消息序号管理 | 序号状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ADAPTER | high | — |
| M06 | FBTypeRegistry | src/iec61499/FBTypeRegistry.h | huayan_iec61499_model | M-MODEL | Manager | static | FB 类型注册/工厂；显式单例 `instance()` | 类型注册表 | 进程级单例 | CONFORMING | WBS02_CONFORMING | M-MODEL | high | — |
| M07 | SIFBRegistry | src/iec61499/SIFBRegistry.h | huayan_iec61499_model | M-MODEL | Manager | static | SIFB 注册/工厂；显式单例 | 注册表 | 进程级单例 | CONFORMING | WBS02_CONFORMING | M-MODEL | high | — |
| M08 | HyGatewayRegistry | src/gateways/core/hy_gateway_registry.h | hy_gateway_core (INTERFACE) | M-ADAPTER | Manager | none | 网关适配器集合注册 | 适配器集合 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ADAPTER | high | — |

### 7.3 Repository（17 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R01 | IAssetRepository | src/application/include/huayan/application/engineering/IAssetRepository.h | hy_application | M-CORE-DOMAIN | Repository | port | 资产持久化契约 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ASSET-META | high | — |
| R02 | IDeploymentRepository | src/application/include/huayan/application/engineering/IDeploymentRepository.h | hy_application | M-CORE-DOMAIN | Repository | port | 部署持久化契约 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| R03 | IPackageRepository | src/application/include/huayan/application/engineering/IPackageRepository.h | hy_application | M-CORE-DOMAIN | Repository | port | 打包持久化契约 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| R04 | IProjectRepository | src/application/include/huayan/application/engineering/IProjectRepository.h | hy_application | M-CORE-DOMAIN | Repository | port | 工程持久化契约 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| R05 | IReleaseRepository | src/application/include/huayan/application/engineering/IReleaseRepository.h | hy_application | M-CORE-DOMAIN | Repository | port | 发布持久化契约 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| R06 | IVersionRepository | src/application/include/huayan/application/governance/IVersionRepository.h | hy_application | M-CORE-DOMAIN | Repository | port | 版本持久化契约 | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-ASSET-META | high | — |
| R07 | ProjectRepository | src/infrastructure/include/huayan/infrastructure/engineering/ProjectRepository.h | hy_infrastructure (INTERFACE) | M-PLATFORM-INFRA | Repository | impl | 工程持久化实现 | 工程持久化状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | 被 S30 header 直接 include（gap 在调用方，G4） |
| R08 | AssetRepository | src/infrastructure/include/huayan/infrastructure/engineering/AssetRepository.h | hy_infrastructure | M-PLATFORM-INFRA | Repository | impl | 资产持久化实现 | 资产持久化状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | — |
| R09 | DeploymentRepository | src/infrastructure/include/huayan/infrastructure/engineering/DeploymentRepository.h | hy_infrastructure | M-PLATFORM-INFRA | Repository | impl | 部署持久化实现 | 部署持久化状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | — |
| R10 | PackageRepository | src/infrastructure/include/huayan/infrastructure/engineering/PackageRepository.h | hy_infrastructure | M-PLATFORM-INFRA | Repository | impl | 打包持久化实现 | 打包持久化状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | — |
| R11 | ReleaseRepository | src/infrastructure/include/huayan/infrastructure/engineering/ReleaseRepository.h | hy_infrastructure | M-PLATFORM-INFRA | Repository | impl | 发布持久化实现 | 发布持久化状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | — |
| R12 | VersionRepository | src/infrastructure/include/huayan/infrastructure/governance/VersionRepository.h | hy_infrastructure | M-PLATFORM-INFRA | Repository | impl | 版本持久化实现 | 版本持久化状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | — |
| R13 | RuntimeRepository | services/hy-service-runtime-engine/src/RuntimeRepository.h | hy-service-runtime-engine | M-RUNTIME-EXEC | Repository | memory | 运行时状态内存存储 | 运行时状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | 被 S36 直接持有（gap 在调用方，G4） |
| R14 | MonitorRepository | services/hy-service-runtime-monitor/src/MonitorRepository.h | hy-service-runtime-monitor | M-RUNTIME-EXEC | Repository | memory | 监测状态内存存储 | 监测状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-RUNTIME-EXEC | high | — |
| R15 | BindingRepository | services/hy-service-runtime-binding/src/BindingRepository.h | hy-service-runtime-binding | M-RUNTIME-EXEC | Repository | memory | 绑定存储 + `evaluate`/`evaluateOutput` **表达式求值逻辑**（职责越界） | 绑定状态 | 进程内 | REVIEW_REQUIRED | WBS02_CONFORMING | M-RUNTIME-EXEC | high | G6 |
| R16 | RuntimeBindingRepository | services/hy-service-runtime-binding/src/RuntimeRepository.h | hy-service-runtime-binding | M-RUNTIME-EXEC | Repository | memory | 与 BindingRepository **同服务并存、职责重叠**；文件名为 `RuntimeRepository.h`（类名/文件名错位）；`loadFromDisk` 空实现（假持久化） | 绑定状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G6 |
| R17 | HistoryRepository | services/hy-service-storage-history/src/HistoryRepository.h | hy-service-storage-history | M-HISTORY | Repository | memory | 历史记录内存存储；`storageRoot` 仅 `create_directories`，`write()` 仅 push_back 内存，**无实际字节 IO** | 历史记录内存缓冲 | 进程内 | ACCEPTABLE_SPECIALIZATION | WBS02_CONFORMING | M-HISTORY | high | G5 |

### 7.4 Adapter（15 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A01 | IProtocolAdapter | src/common/core/services/iprotocoladapter.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Adapter | port | 协议适配端口 | 无 | 接口 | CONFORMING | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G8 |
| A02 | ModbusAdapter | src/common/core/services/impl/modbusadapter.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Adapter | impl | Modbus 协议适配实现 | 连接状态 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G8 |
| A03 | MockProtocolAdapter | src/common/core/services/impl/mockprotocoladapter.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Adapter | mock | 测试协议适配桩 | 无 | 测试 | CONFORMING | TRANSITIONAL_VIOLATION | M-ADAPTER | medium | G8 |
| A04 | HyMqttAdapter | src/gateways/adapters/mqtt/hy_mqtt_adapter.h | hy_gateway | M-ADAPTER | Adapter | impl | MQTT 网关适配 | 连接状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ADAPTER | high | — |
| A05 | HyGatewayAdapter | src/gateways/core/hy_gateway_adapter.h | hy_gateway_core (INTERFACE) | M-ADAPTER | Adapter | impl | 网关适配器基类 | 会话状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ADAPTER | high | — |
| A06 | HyMockSparkplugAdapter | src/adapters/mock-sparkplug/hy_mock_sparkplug_adapter.h | hy_adapters | M-ADAPTER | Adapter | mock | 模拟 Sparkplug 适配 | 无 | 仿真 | CONFORMING | WBS02_CONFORMING | M-ADAPTER | high | — |
| A07 | ProjectDocumentModelAdapter | src/iec61499/adapter/ProjectDocumentModelAdapter.h | huayan_iec61499_model | M-MODEL | Adapter | impl | DeviceModel ↔ ProjectDocument 投影适配 | 投影状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-MODEL | high | — |
| A08 | ModbusClient | src/common/core/services/impl/modbusclient.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Adapter | protocol-internal | libmodbus 封装：TCP connect/read/write，无 Qt 依赖 | 连接状态 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G8 |
| A09 | RustFSClient | src/storage/rustfs/rustfs_client.h | hy_storage_core / huayan_rustfs_interface | M-PLATFORM-INFRA | Adapter | port | 对象存储抽象端口（纯虚接口） | 无 | 接口 | CONFORMING | WBS02_CONFORMING | M-PLATFORM-INFRA | high | — |
| A10 | ModbusServiceImpl | services/hy-service-adapter-modbus/src/ModbusServiceImpl.h | hy-service-adapter-modbus | M-ADAPTER | Adapter | impl | 设备/寄存器 CRUD + 读写编排门面；直接持有 **concrete ModbusRepository**（无 port）；namespace infrastructure::adapter | 设备配置状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G3/G4 |
| A11 | MqttServiceImpl | services/hy-service-adapter-mqtt/src/MqttServiceImpl.h | hy-service-adapter-mqtt | M-ADAPTER | Adapter | impl | 同 A10（MQTT） | 设备配置状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G3/G4 |
| A12 | OpcuaServiceImpl | services/hy-service-adapter-opcua/src/OpcuaServiceImpl.h | hy-service-adapter-opcua | M-ADAPTER | Adapter | impl | 同 A10（OPC UA） | 设备配置状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G3/G4 |
| A13 | ModbusRepository | services/hy-service-adapter-modbus/src/ModbusRepository.h | hy-service-adapter-modbus | M-ADAPTER | Adapter | protocol-internal | libmodbus 连接管理（openConnection/readValue/writeValue, `modbus_t*`）+ 设备/寄存器配置存储；**命名 Repository 实为协议客户端** | 连接/配置状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G3 |
| A14 | MqttRepository | services/hy-service-adapter-mqtt/src/MqttRepository.h | hy-service-adapter-mqtt | M-ADAPTER | Adapter | protocol-internal | MQTT 协议客户端 + 配置存储；命名 Repository 实为协议客户端 | 连接/配置状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G3 |
| A15 | OpcuaRepository | services/hy-service-adapter-opcua/src/OpcuaRepository.h | hy-service-adapter-opcua | M-ADAPTER | Adapter | protocol-internal | OPC UA 协议客户端 + 配置存储；命名 Repository 实为协议客户端 | 连接/配置状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-ADAPTER | high | G3 |

### 7.5 Engine（4 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| E01 | ECCEngine | src/iec61499/ECCEngine.h | huayan_iec61499_model | M-MODEL | Engine | impl | IEC61499 ECC 状态机求值 / cycle execution | 状态机状态 | 进程内 | CONFORMING | REVIEW_REQUIRED | M-RUNTIME-EXEC | medium | G9 |
| E02 | BindingEngine | src/common/core/services/impl/bindingengine.h | HuayanShared | M-UI-DESIGNER (TCU-SHARED) | Engine | impl | 绑定表达式求值引擎 | 求值上下文 | 进程内 | CONFORMING | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G8 |
| E03 | HyProjectModelEngine | src/model/project-model/hy_project_model_engine.h | TCU-PROJECT-MODEL (apps/src) | M-ENG-RELEASE | Engine | impl | 工程模型引擎 | 模型状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-ENG-RELEASE | high | — |
| E04 | IBindingEngine | src/contracts/services/ibindingengine.h | contracts 契约库 | M-CORE-DOMAIN (候选) | Engine | port | 绑定引擎契约 | 无 | 接口 | CONFORMING | REVIEW_REQUIRED | M-RUNTIME-EXEC | medium | G9 |

### 7.6 Controller（3 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| C01 | CanvasController | apps/designer/src/canvas/CanvasController.h | TCU-DESIGNER (apps) | M-UI-DESIGNER | Controller | none | 画布交互控制 | 画布状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-UI-DESIGNER | high | — |
| C02 | DeviceModelEditorController | apps/designer/src/editor/DeviceModelEditorController.h | TCU-DESIGNER (apps) | M-UI-DESIGNER | Controller | none | 设备模型编辑控制 | 编辑状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-UI-DESIGNER | high | — |
| C03 | ProjectDocumentController | apps/designer/src/projectdocumentcontroller.h | TCU-DESIGNER (apps) | M-UI-DESIGNER | Controller | none | 工程文档控制 | 文档状态 | 进程内 | CONFORMING | WBS02_CONFORMING | M-UI-DESIGNER | high | — |

### 7.7 SPLIT_RESPONSIBILITY（3 项）

| ID | Symbol | File Path | CMake Target | WBS-01 Module | Canonical | Specialization | Responsibility Evidence | State Ownership | Lifecycle | Type Verdict | Arch Conformance | Target Landing | Confidence | Issue / Gap |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| X01 | AlarmManager | apps/runtime/src/alarm/AlarmManager.h/.cpp | HuayanRuntime | M-RUNTIME-EXEC (Hosted in shell) | SPLIT_RESPONSIBILITY | none | alarm rule CRUD + 事件评估 + acknowledge/clear + active alarms + history + **JSON 文件持久化**（QFile 原子写 tmp→rename）+ QML 投影（Q_PROPERTY/Q_INVOKABLE）→ 混合 F-10 / F-13 / T-01 / F-16 职责 | 告警规则/事件/历史 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC（主）＋M-HISTORY（历史）＋M-UI-RUNTIME（投影） | high | G1 |
| X02 | IEC61499RuntimeManager | apps/runtime/src/core/iec61499/IEC61499RuntimeManager.h | HuayanRuntime | M-RUNTIME-EXEC (Hosted in shell) | SPLIT_RESPONSIBILITY | none | DeviceModel load + ECCEngine 初始化 + FB 集合 + event routing + data propagation + cycle execution + sendEvent + start/stop → **Manager + Engine 混合** | 运行时实例状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-RUNTIME-EXEC | high | G2 |
| X03 | ActionExecutor | apps/runtime/src/control/ActionExecutor.h | HuayanRuntime | M-UI-RUNTIME (TCU-UIBRIDGE) | SPLIT_RESPONSIBILITY | impl | Q_INVOKABLE `executeAction/executeActionEx/toggleTag/setSetpoint/cancelAction`（UI inbound）+ `processActionResult`（MQTT result 订阅处理）+ pending/retry/history 执行状态 + `doPublishAction/doPublishActionJson`（**MQTT write-back**，`huayan/v1/action/{area}/{device}/{tag}`）+ Q_PROPERTY QML 投影 → 混合 F-16 / F-09 / M-ADAPTER 职责 | 动作 pending/history 状态 | 进程内 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | M-UI-RUNTIME（投影）＋M-RUNTIME-EXEC（执行）＋M-ADAPTER（协议 write-back） | high | G10 |

### 7.8 汇总（由上述逐项登记派生，非预填）

```text
Canonical Category:
  Engine                = 4
  Service               = 40
  Manager               = 8
  Repository            = 17
  Adapter               = 15
  Controller            = 3
  SPLIT_RESPONSIBILITY  = 3
  REVIEW_REQUIRED       = 0
  sum                   = 90

Type Responsibility Verdict:
  CONFORMING                = 75
  ACCEPTABLE_SPECIALIZATION = 2
  REVIEW_REQUIRED           = 3
  MISNAMED_OR_OVERLOADED    = 10
  sum                       = 90

Architecture Conformance:
  WBS02_CONFORMING      = 58
  TRANSITIONAL_VIOLATION = 26
  REVIEW_REQUIRED       = 6
  sum                   = 90
```

## 八、重点实现审查（Evidence 摘录）

> 以下为第 7 章关键证据的实码摘录。所有结论以实码为准，禁止"凭资源集合 + lifecycle + invariant 直接 CONFORMING"。

### 8.1 AlarmManager（X01）

- **实际代码职责**：alarm rule CRUD（`addRule/removeRule/setRuleEnabled/updateRule/allRules/rulesForTag`）、alarm event evaluation（`evaluateTag`）、acknowledge / clear、active alarms、alarm history、load/save rules、load/save events、**JSON filesystem persistence**（`AlarmManager.cpp` 中 `QFile::rename` 原子写、`loadFromDisk/saveToDisk`）、QML projection（`Q_PROPERTY/Q_INVOKABLE`）。
- **WBS-02 对照**：
  - `F-10 current runtime state / alarm & monitoring execution` → Owner = `M-RUNTIME-EXEC`；
  - `F-13 Long-term History` → Owner = `M-HISTORY`（`M-RUNTIME-EXEC` 为 Owner 禁止方）；
  - `T-01 Storage mechanism / persistence bytes / IO / filesystem` → Owner = `M-PLATFORM-INFRA`；
  - `F-16 Runtime transient UI state` → Owner = `M-UI-RUNTIME`。
- **判定**：
  - Type Responsibility Verdict = `MISNAMED_OR_OVERLOADED`（多职责混合）；
  - Canonical = `SPLIT_RESPONSIBILITY`；
  - Architecture Conformance = `TRANSITIONAL_VIOLATION`（JSON 持久化越界至 T-01 / F-13，alarm 执行与 UI 投影跨 M-RUNTIME-EXEC / M-UI-RUNTIME）；
  - Target / Landing = `M-RUNTIME-EXEC`（执行主责）＋ 历史部分拆至 `M-HISTORY`（经稳定端口）＋ 投影部分留 `M-UI-RUNTIME`。

### 8.2 IEC61499RuntimeManager（X02）

- **实际代码职责**：`loadFromProject`（DeviceModel load）、ECCEngine 初始化、FB instance collection、event routing（`routeEvent`）、data propagation、cycle execution（`executeCycle`）、`sendEvent`、`start/stop`。
- **判定**：
  - 类型本身为 Manager 命名，但实际 **Manager + Engine responsibilities 混合**（集合管理 + 执行循环）；
  - Type Responsibility Verdict = `MISNAMED_OR_OVERLOADED`；
  - Canonical = `SPLIT_RESPONSIBILITY`；
  - Architecture Conformance = `TRANSITIONAL_VIOLATION`；
  - Current Module（apps/runtime, Hosted in shell）符合 M-RUNTIME-EXEC 承载，但需拆分：执行循环/事件路由/data propagation 归 Engine（M-RUNTIME-EXEC），FB 集合/生命周期管理归 Manager；
  - Target / Landing = `M-RUNTIME-EXEC`。

### 8.3 concrete file repositories

| Symbol | 证据 | T-01 判定 |
| --- | --- | --- |
| HistoryRepository (R17) | `write()` 仅 `push_back` 内存 `m_records`；`storageRoot` 仅 `create_directories`；**无 ofstream/ifstream 实际 IO** | 当前无持久化字节 → 无直接 T-01 违反；memory specialization 与 F-13 长期历史预期不符 → `ACCEPTABLE_SPECIALIZATION`（Gap G5） |
| RuntimeRepository / MonitorRepository (R13/R14) | 内存 map 存储，模块内合法实现 | `WBS02_CONFORMING`（M-RUNTIME-EXEC 内部） |
| BindingRepository (R15) | 存储 + `evaluate/evaluateOutput` 表达式求值 | 存储合法，求值职责越界 → `REVIEW_REQUIRED`（G6） |
| RuntimeBindingRepository (R16) | 与 BindingRepository 同服务并存、功能重叠；文件 `RuntimeRepository.h` 内类名 `RuntimeBindingRepository`；`loadFromDisk` 空实现 | 重复实现 + 命名错位 → `MISNAMED_OR_OVERLOADED` + `TRANSITIONAL_VIOLATION`（G6） |
| ProjectRepository 等 6 个 infra repos (R07-R12) | 位于 `src/infrastructure`（`hy_infrastructure`，M-PLATFORM-INFRA）的 concrete persistence 实现 | 属于 T-01 合法 module-internal implementation → `WBS02_CONFORMING` |

> 若某 concrete persistence 证据不足，应为 `REVIEW_REQUIRED`，禁止猜 PASS。本表全部以实码核对。

### 8.4 ServiceImpl 专项

| Symbol | 是否 application/use-case Service | 是否实为 Adapter | 是否承担 Engine 语义 | 是否直接持有 concrete Repository | 判定 |
| --- | --- | --- | --- | --- | --- |
| ProjectServiceImpl (S30) | 是（工程用例） | 否 | 否 | member 为 `IProjectRepository`，但 **header 直接 include `ProjectRepository.h`** | Type=CONFORMING；Arch=TRANSITIONAL_VIOLATION（G4） |
| Asset/Deployment/Package/Release/Version ServiceImpl (S31-S35) | 是 | 否 | 否 | 否（依赖 I\*Repository port） | Type=CONFORMING；Arch=WBS02_CONFORMING |
| RuntimeServiceImpl (S36) | 部分（infrastructure namespace） | 否 | **是（规则求值 evaluateAndAct / 启动语义）** | 是（`RuntimeRepository` concrete） | Type=REVIEW_REQUIRED；Arch=TRANSITIONAL_VIOLATION（G4） |
| Binding/Monitor/History ServiceImpl (S37-S39) | 部分（infrastructure namespace） | 否 | 否 | 是（concrete Repository） | Type=CONFORMING；Arch=TRANSITIONAL_VIOLATION（G4） |
| Modbus/Mqtt/Opcua ServiceImpl (A10-A12) | 否（infrastructure::adapter 门面） | **是** | 否 | 是（concrete 协议 Repository） | Type=MISNAMED_OR_OVERLOADED；Arch=TRANSITIONAL_VIOLATION（G3/G4） |

> 结论：`*ServiceImpl` 均独立形成 evidence；不实现 `I*Service` 接口、位于 `huayan::infrastructure::*` 命名空间、直接依赖 concrete Repository 的 ServiceImpl 与 WBS-03 Service 定义（application/use-case + 端口依赖）冲突，属 **Infrastructure Service 过渡形态**，全部登记为 Existing Gap。

### 8.5 ActionExecutor（X03）

- **实际代码职责**（`apps/runtime/src/control/ActionExecutor.h/.cpp`）：`executeAction` / `executeActionEx` / `toggleTag` / `setSetpoint` / `cancelAction` / `clearHistory`（Q_INVOKABLE，UI inbound）、`processActionResult`（MQTT result 订阅处理）、pending action state（`pendingActions_`，含 `retryCount`）、action history（`actionHistory_`）、retry/execution state、`doPublishAction` / `doPublishActionJson`（**MQTT write-back**，`huayan/v1/action/{area}/{device}/{tag}`，经 `MqttDataBridge` 发布）、Q_PROPERTY `pendingActions/actionHistory` QML 投影。
- **WBS-02 对照**：
  - `F-09 Runtime Instance / rule / action execution` → Owner = `M-RUNTIME-EXEC`；
  - `F-10 current runtime state` → Owner = `M-RUNTIME-EXEC`；
  - `F-16 Runtime transient UI state` → Owner = `M-UI-RUNTIME`；
  - protocol / session mapping → Owner = `M-ADAPTER`。
- **判定**：
  - Canonical = `SPLIT_RESPONSIBILITY`（UI inbound / projection + runtime action execution + protocol write-back 三职责混合，无法由单一六类覆盖）；
  - Type Responsibility Verdict = `MISNAMED_OR_OVERLOADED`（名称仅体现"动作执行"一类，实际混合三类职责）；
  - Architecture Conformance = `TRANSITIONAL_VIOLATION`（MQTT write-back 越界至 M-ADAPTER 语义、action 执行状态落 M-RUNTIME-EXEC，当前整体承载于 M-UI-RUNTIME TCU-UIBRIDGE）；
  - Target / Landing：UI inbound / projection 部分留 `M-UI-RUNTIME`；runtime action execution（pending/retry/history、executeAction 编排）拆至 `M-RUNTIME-EXEC`；protocol write-back（MQTT publish/subscribe result）拆至 `M-ADAPTER`（经稳定端口）。

## 九、Manager Gate（两轴输出）

每个 Manager 继续登记 `owned_resource / lifecycle / invariant` 三要素，同时输出两轴 Verdict。三要素齐全**不自动**推出 `WBS02_CONFORMING`。

| Symbol | owned_resource | lifecycle | invariant | Type Verdict | Arch Conformance | 备注 |
| --- | --- | --- | --- | --- | --- | --- |
| I18nManager (M01) | translations / baseDir | 进程级单例 | **缺失** | REVIEW_REQUIRED | WBS02_CONFORMING | invariant 缺失 → Manager Gate 不完整 + singleton violation（G7） |
| MqttConnectionManager (M02) | 连接集合 | 进程内 | 连接存活 | CONFORMING | WBS02_CONFORMING | — |
| OnlineConfigManager (M03) | 配置状态 | 进程内 | 配置一致 | CONFORMING | WBS02_CONFORMING | — |
| DataSourceManager (M04) | 数据源集合 | 进程内 | 数据源唯一 | CONFORMING | REVIEW_REQUIRED | G8/G9 |
| SeqManager (M05) | 序号状态 | 进程内 | 序号单调 | CONFORMING | WBS02_CONFORMING | — |
| FBTypeRegistry (M06) | FB 类型注册表 | 进程级单例 | 注册表无重复 | CONFORMING | WBS02_CONFORMING | 单例需在 G7 复核 |
| SIFBRegistry (M07) | SIFB 注册表 | 进程级单例 | 注册表无重复 | CONFORMING | WBS02_CONFORMING | 单例需在 G7 复核 |
| HyGatewayRegistry (M08) | 适配器集合 | 进程内 | 适配器唯一 | CONFORMING | WBS02_CONFORMING | — |
| AlarmManager (X01) | 告警规则/事件/历史 | 进程内 | 部分（rule 唯一） | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | SPLIT，Manager Gate 不完整（G1） |
| IEC61499RuntimeManager (X02) | FB 实例集合 | 进程内 | 部分 | MISNAMED_OR_OVERLOADED | TRANSITIONAL_VIOLATION | SPLIT，Manager Gate 不完整（G2） |

**Manager 统计**：

```text
Manager candidates          = 10   (7 个 Manager 后缀 + FBTypeRegistry + SIFBRegistry + HyGatewayRegistry)
Manager evidence complete   = 7    (M02–M08)
Manager evidence incomplete = 3    (I18nManager invariant 缺失 → REVIEW_REQUIRED；AlarmManager / IEC61499RuntimeManager → SPLIT_RESPONSIBILITY)
Existing singleton violations = 1  (I18nManager 显式单例且无 invariant；FBTypeRegistry/SIFBRegistry 单例列入 G7 复核)
```

## 十、Decision Tree（闭合 8 终态）

> Decision Tree 的 canonical terminal 只允许：`Engine / Service / Manager / Repository / Adapter / Controller / SPLIT_RESPONSIBILITY / REVIEW_REQUIRED`。
> 全树统一 `SPLIT_RESPONSIBILITY`；`SPLIT_REQUIRED` 为废弃引用（stale refs = 0）。
> 树中不得出现"禁止 / 禁用 Manager / Repository(port)"等动作性 terminal；一律转换为 `Canonical Category + Specialization + Current Name Verdict`。

### 10.1 总入口

```text
N0: 该类型是否承担六类职责之一？
   ├─ 否 → 不属于本规范范围（helper/value/非职责类型），不登记
   └─ 是 → N1

N1: 实际职责是否单一（仅一类核心职责）？
   ├─ 否（≥2 类核心职责混合）→ SPLIT_RESPONSIBILITY
   │      Current Name Verdict: 名称只体现一类 → MISNAMED_OR_OVERLOADED
   │      Target: 拆分后的职责落地模块（分别登记）
   └─ 是 → N2

N2: 职责类型分支：
   ├─ 状态机/求值/执行循环         → Engine
   ├─ 用例编排/领域服务契约实现     → Service
   ├─ 资源集合管理/注册中心/生命周期 → Manager
   ├─ 持久化/状态存储访问           → Repository（见 10.2 子树）
   ├─ 外部系统/协议/网关接入适配     → Adapter（见 10.3 子树）
   └─ UI 交互/命令分发/会话控制      → Controller
```

### 10.2 Repository 子树（补完整，覆盖 impl）

```text
R0: 是否为持久化 abstraction？
   ├─ 是 → Canonical = Repository, Specialization = port
   │        Current Name Verdict = CONFORMING（名称 Repository / I*Repository 一致）
   └─ 否 → R1

R1: 是否为 repository port 的实现？
   ├─ 是 → Canonical = Repository, Specialization = impl
   │        Current Name Verdict = CONFORMING（实现类名应与 port 一致）
   └─ 否 → R2

R2: 是否实际为协议访问 / external system client？
   ├─ 是 → Canonical = Adapter, Specialization = protocol-internal
   │        Current Name Verdict = MISNAMED_OR_OVERLOADED
   │        （命名 Repository 但实为协议客户端，如 ModbusRepository / MqttRepository / OpcuaRepository）
   └─ 否 → REVIEW_REQUIRED（证据不足，禁止猜 PASS）
```

> 该树可覆盖合法 impl（如 `ProjectRepository` / `AssetRepository`），并将协议客户端正确分流到 Adapter。

### 10.3 Adapter 子树

```text
A0: 是否协议/网关/外部系统接入？
   ├─ 否 → REVIEW_REQUIRED
   └─ 是 → Canonical = Adapter
            Specialization: port（抽象端口）/ impl / mock / protocol-internal
            Current Name Verdict:
              名称含 Adapter/Client/Gateway 或名实相符 → CONFORMING
              名称含 Service/Repository 但实为协议职责 → MISNAMED_OR_OVERLOADED
```

### 10.4 Decision Tree 机械检查

```text
Decision Tree canonical terminal set  = {Engine, Service, Manager, Repository,
                                         Adapter, Controller,
                                         SPLIT_RESPONSIBILITY, REVIEW_REQUIRED}
invalid terminal refs                 = 0
SPLIT_REQUIRED stale refs             = 0
```

## 十一、WBS-02 Conflict 统计拆分

禁止只写"WBS-02 conflicts = 0"。拆分为：

### 11.1 Normative WBS-03 → WBS-02 contradictions

```text
Normative WBS-03 → WBS-02 contradictions = 0
```

- 本规范**不引入**任何新的模块、进程、部署单元、依赖方向或事实所有权变更；
- 本规范与 WBS-01 / WBS-02 / HY-OD-002 / ADR 无规范性冲突。

### 11.2 Existing WBS-02 architecture conformance（当前代码债务事实）

```text
WBS02_CONFORMING      = 58
TRANSITIONAL_VIOLATION = 26
REVIEW_REQUIRED       = 6
sum                   = 90  (= EvidenceUniverse)
```

- 第二组允许非 0，这是**当前代码债务事实**，由第 7 章 Evidence Ledger 逐项派生；
- Existing violation **不是停止条件**，仅登记并进入 Gap Ledger（第 13 章）。

## 十二、Mechanical Gate 分层

### 12.1 Normative / Structural Mechanical Gate（要求全部 0 FAIL）

| 检查项 | 要求 | 本轮结果 |
| --- | --- | --- |
| Canonical categories | = 6（另含 SPLIT/REVIEW 2 终态） | 6 ✓ |
| Responsibility Cards | = 6 | 6 ✓ |
| Decision Tree canonical terminal invalid | = 0 | 0 ✓ |
| `SPLIT_REQUIRED` stale refs（有效引用） | = 0 | 0 ✓（仅"废弃声明"性提及） |
| NamedSuffixCandidates coverage | = 100% | 70/70 ✓ |
| RoleEquivalentImplementations coverage | = 100% | 20/20 ✓ |
| EvidenceUniverse duplicate | = 0 | 0 ✓ |
| EvidenceUniverse unclassified | = 0 | 0 ✓ |
| Type Verdict missing | = 0 | 0 ✓ |
| Architecture Conformance missing | = 0 | 0 ✓ |
| Normative WBS-02 contradictions | = 0 | 0 ✓ |
| New module | = 0 | 0 ✓ |
| New process | = 0 | 0 ✓ |
| New deployment unit | = 0 | 0 ✓ |
| Manager implicit singleton allowed by normative rule | = 0 | 0 ✓ |

**Normative Mechanical Gate = PASS（0 FAIL）**

### 12.2 Existing Gap Metrics（当前代码债务，允许非 0）

```text
singleton violations        = 1   (I18nManager)
misnamed / overloaded types = 10  (Type Verdict = MISNAMED_OR_OVERLOADED)
architecture violations     = 26  (Arch Conformance = TRANSITIONAL_VIOLATION)
review required (Type)      = 3
review required (Arch)      = 6
```

> 这些属于 **Existing Gap**，归 Gap Ledger 消解，**不使 Normative Mechanical Gate = FAIL**。

## 十三、Gap Ledger（重算）

> 原 G1–G6 不视为冻结数字。本修订版基于完整 Evidence Universe（90 项）重新派生，Gap count = 10（≠6 为允许值）。

| ID | Gap 描述 | 涉及 Evidence | 类别 |
| --- | --- | --- | --- |
| G1 | AlarmManager 多职责混合 + JSON 文件持久化跨模块（F-10/F-13/T-01/F-16） | X01 | SPLIT + Arch violation |
| G2 | IEC61499RuntimeManager Manager + Engine 混合 | X02 | SPLIT |
| G3 | 协议类型命名错位：3 个协议 Repository + 3 个协议 ServiceImpl 应归 Adapter 并引入 port 抽象 | A10-A15 | misnamed + Arch violation |
| G4 | ServiceImpl 直接依赖 concrete Repository / header include concrete infra（依赖倒置违反） | S30, S36-S39, A10-A12（R07/R13 为调用侧被依赖方） | Arch violation |
| G5 | HistoryRepository memory-only，未兑现 F-13 长期历史持久化（storageRoot 仅建目录） | R17 | capability gap |
| G6 | BindingRepository 含求值逻辑 + RuntimeBindingRepository 与 BindingRepository 重复并存（含假持久化 loadFromDisk 空实现） | R15, R16 | misnamed + duplicate |
| G7 | I18nManager 显式单例无 invariant；FBTypeRegistry/SIFBRegistry 单例纳入复核 | M01, M06, M07 | singleton |
| G8 | TCU-SHARED（M-UI-DESIGNER）过渡承载 runtime/storage/protocol 职责（13 项），需按 WBS-02 归属迁移 | S19-S21, S25-S29, M04, A01-A03, A08 | Arch violation（transitional hosting） |
| G9 | REVIEW_REQUIRED 归属待核对（ECCEngine 执行语义 vs M-MODEL、契约层归属等） | E01, E04, S22, S28, S29, M04 | review required |
| G10 | ActionExecutor 三职责混合（UI inbound / runtime action execution / protocol write-back），需拆分落地至 M-UI-RUNTIME / M-RUNTIME-EXEC / M-ADAPTER | X03 | SPLIT + Arch violation |

```text
Gap count = 10
```

> 禁止为了维持旧统计而压缩证据；Gap 数量与证据 Universe 派生一致。

## 十四、禁止修改与 Authority 边界

### 14.1 禁止修改

本修订版**不得修改**：

```text
六类 Responsibility Card 的已确认基本方向
TD02-WBS01-模块与编译单元划分
TD02-WBS02-模块职责与依赖方向
HY-OD-002
ADR（架构决策记录）
source 代码
CMake / 构建配置
schema
tests
```

### 14.2 Authority 冲突处理

- 如必须修改上游 Authority 才能继续：`STOP → Owner Gate`；
- 普通 Existing violation：**不是停止条件**，继续登记并完成文档（本修订版即为此模式）；
- 两份已生效事实互斥时：列出冲突并停止相关设计，不得自行选择。

## 十五、范围与非范围

### 15.1 范围（本次修订）

- 唯一允许修改文件：`docs/zh-CN/13-过程产物/TD02-WBS03-实现层类型职责规范.md`；
- 保持 `document_revision = 0.1`、`lifecycle = in-review`（评审中）、PR = OPEN / Draft；
- 重建 Evidence Universe（90 项）、Evidence Ledger（15 字段）、两轴 Verdict、闭合 Decision Tree、分层 Mechanical Gate、Gap Ledger 重算；
- 验证命令真实路径与 Validation 结果记录。

### 15.2 非范围

- 不新建 PR、不启动 #1339、不 merge、不 close #1338；
- 不修改源码 / CMake / schema / tests / WBS-01 / WBS-02 / HY-OD-002 / ADR；
- 不引入新模块、新进程、新部署单元。

## 十六、Definition of Done

任务完成需满足：

- 实际变更严格属于第 15.1 范围（1 个文件）；
- 第 12.1 Normative Mechanical Gate 全部 0 FAIL；
- 第 7 章 Evidence Ledger 90 项登记完整、两轴 Verdict 无缺失；
- 第 11 章 WBS-02 Conflict 统计拆分（Normative = 0 + Existing X/Y/Z sum = 90）；
- 第 17 章验证命令按真实路径执行，Validation 结果如实记录（含 FAIL / EXISTING BASELINE DRIFT 分类，不伪造 PASS）；
- PR body 同步真实最终数字，保持 OPEN / Draft。

## 十七、验证命令与 Validation 结果

### 17.1 命令（正式仓库路径）

```bash
python3 tools/docs/render_control_header.py --check

python3 tools/docs/validate_docs.py \
  --changed-base origin/main \
  --strict-legacy

python3 tools/docs/inventory.py --check-ledger

python3 tools/ai-governance/check_text_encoding.py

python3 tools/docs/validate_adr_registry.py

git diff --check
```

> 注意：不使用旧路径 `tools/inventory.py`、`tools/check_text_encoding.py`、`tools/validate_adr_registry.py`。

### 17.2 本轮 Validation 结果（实际执行，2026-08-12）

| # | 命令 | 结果 | 说明 |
| --- | --- | --- | --- |
| V1 | `tools/docs/render_control_header.py --check` | **FAIL / EXISTING BASELINE DRIFT** | `docs/zh-CN/00-文档治理/` 下 4 个文件（README.md、文档状态与评审规范.md、文档编号与元数据规范.md、架构决策记录管理规范.md）控制表需重新生成。该 4 文件与 `origin/main` 一致、不在本 PR changed files 中（`git diff --name-status origin/main...HEAD` 仅含本文件），工作区无改动 → **main 基线既存漂移，非本次变更引入**。 |
| V2 | `tools/docs/validate_docs.py --changed-base origin/main --strict-legacy` | **PASS** | 文档门禁通过：目录、状态本地化、统一文档外壳、治理不变量与 ProjectDocument 无实例红线均符合。 |
| V3 | `tools/docs/inventory.py --check-ledger` | **FAIL / EXISTING BASELINE DRIFT** | 迁移台账漂移：`.agents/`、`.omo/`、`build-assets-check/` 等未登记资产；`tests/*/CMakeLists.txt`、`tests/smoke/README.md`、`tools/*/README.md` 等 size_bytes/sha256 与台账登记不一致（例：`tests/iec61499/CMakeLists.txt` sha256 漂移）；`depends/libmodbus/`、`.workbuddy/memory/` 存在未闭环失效资产；`docs/zh-CN/04-系统架构/TD0*.md`（含本文件）未登记到台账。上述文件均不在本 PR changed files 中 → **main 基线既有漂移，非本次变更引入**。 |
| V4 | `tools/ai-governance/check_text_encoding.py` | **PASS** | errors=0 warnings=0 diagnostics=0。 |
| V5 | `tools/docs/validate_adr_registry.py` | **PASS** | ADR 注册表校验通过：结构、唯一性、状态、front matter 与索引一致。 |
| V6 | `git diff --check` | **PASS** | 无空白错误。 |

> 说明：V1 / V3 的 FAIL 分类为 `FAIL / EXISTING BASELINE DRIFT`（项目既定等价分类），本 PR changed files 不包含相关漂移文件；不伪造 PASS。

## 相关文档与追踪

| 文档 / 资产 | 关系 |
| --- | --- |
| `TD02-WBS01-模块与编译单元划分` | Canonical Category 的模块归属判定源（17 个 `M-*` 模块） |
| `TD02-WBS02-模块职责与依赖方向` | 两轴判定的事实所有权 / 依赖方向依据（F-01..F-16, T-01..T-06） |
| `HY-OD-002` | 体验设计边界（UI 模块归属） |
| `ADR-HY-006 / ADR-HY-013 / ADR-HY-014` | 架构决策依据 |
| GitHub Issue `#1338` | 本任务源（TD-02 WBS-03） |
| GitHub PR `#1479` | 本修订版交付载体（OPEN / Draft） |

## 修订记录

| 版本 | 日期 | 修订人 | 摘要 |
| --- | --- | --- | --- |
| 0.1 | 2026-08-12 | WBS-03 Owner | Final Gate 修复版（两轮）：第一轮建立 Evidence Universe（90 项）、Evidence Ledger（15 字段）、两轴 Verdict、Canonical 8 终态闭合、Specialization 枚举、Decision Tree 补 impl 分支、Mechanical Gate 分层（Normative 0 FAIL + Existing Gap Metrics）、WBS-02 Conflict 统计拆分、Gap Ledger 重算（10 项）、验证命令真实路径与 Validation 结果记录；第二轮 I18nManager 缺 invariant 由 CONFORMING 重判 REVIEW_REQUIRED（Manager evidence complete 8→7，incomplete 2→3），ActionExecutor 实码确认 UI inbound + runtime action execution + MQTT write-back 三职责混合，由 Controller 重判 SPLIT_RESPONSIBILITY（X03），Arch = TRANSITIONAL_VIOLATION（F-09/F-16/M-ADAPTER 拆分方向登记），派生数字全量重算（CONFORMING 75 / REVIEW_REQUIRED(Type) 3 / MISNAMED 10 / WBS02_CONFORMING 58 / TRANSITIONAL 26），Gap Ledger 新增 G10，Gap count = 10。保持 revision 0.1 / lifecycle in-review / PR OPEN+Draft。 |
| 1.0 | 2026-08-12 | WBS-03 Owner | 项目负责人 Final Gate 验收通过；冻结六类 Responsibility Cards、90 项 Evidence Universe、两轴 Verdict、Manager Gate、Decision Tree、Existing Gap Ledger；文控转为 effective。 |
