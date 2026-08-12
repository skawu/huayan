---
doc_id: TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES
title: TD-02 WBS-03 实现层类型职责规范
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
approver: 项目负责人
approved_on: ""
effective_on: ""
last_reviewed: ""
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
| TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — |  |
<!-- DOC-CONTROL:END -->

## 目的

在 TD-02 WBS-01（模块与编译单元基线）与 WBS-02（模块职责与依赖方向基线）之上，进一步冻结**实现层类型职责规范**：对代码中实际存在的 `*Engine / *Service / *Manager / *Repository / *Adapter / *Controller` 六类类型给出职责定义、生命周期与状态所有权约束、依赖/协作规则、命名规则与反模式，并对现有代码逐一登记证据、给出分类结论（Verdict）。本 WBS 不重新划分模块，不新增类型类别，不修改任何源码 / CMake / ADR / HY-OD-002。

## 适用范围

本 WBS 仅冻结：

- 六类实现层类型（Engine / Service / Manager / Repository / Adapter / Controller）的 Responsibility Card（负责 / 不负责）；
- 类型生命周期与状态所有权（State Ownership）矩阵；
- 类型间依赖 / 协作规则与命名规则；
- 反模式清单（Anti-patterns）；
- 现有 70 个候选类型的 Evidence Ledger 与分类 Verdict；
- Manager 专项证据 Gate、Mechanical Gate、Semantic Evidence Gate、Owner Gate；
- WBS-05 / TD-19 交接路由。

## 目标读者

- 实现级开发 Agent / 工程师（新增类型命名与职责归属判断）；
- 架构负责人 / 项目负责人（类型治理与评审）；
- WBS-05（类型职责治理）与 TD-19（依赖治理）承接方。

## 约束与限制

- 类型类别集合严格限定为六类，**不得新增第七类**；
- 模块集合严格继承 WBS-01 1.1（17 个）与 WBS-02 1.0 的全部事实（Fact F=16、Technical T=6）；
- 不修改源码 / CMake / ADR / HY-OD-002；不重命名、不重构、不新增模块 / 进程 / 微服务 / 部署单元；
- 本 WBS 只做**证据登记与分类判定**；MISNAMED_OR_OVERLOADED 与证据缺口是 Gap 记录项，路由 WBS-05 / TD-19，不是本任务的停止条件；
- Qt / pure C++ 边界属 #1339 WBS-04 范围，本 WBS 不处理。

## 一、Scope / Definitions

本 WBS 回答三个问题：

1. 六类类型分别**负责什么 / 不负责什么**（Responsibility Card）？
2. 每个类型的**生命周期与状态所有权**应如何归属？
3. 现有代码中每个候选类型**实际是什么**（Evidence）、**应当是什么**（目标类别）、**是否符合规范**（Verdict）？

### 1.1 六类类型与相邻概念的严格区分

```text
Engine         ≠ process         ≠ microservice        ≠ deployment unit
Service        ≠ deployment unit ≠ Fact Owner
Manager        ≠ god object      ≠ 万能 Manager
Repository     ≠ DTO CRUD        ≠ HTTP client         ≠ 协议访问封装
Adapter        ≠ Fact Owner      ≠ 业务领域对象
Controller     ≠ Adapter         ≠ persistence
```

- **Engine**：明确的领域 / 能力执行核心（类内执行语义），不自动获得业务事实（Fact）所有权；`*Engine` 命名不表示独立进程或微服务。
- **Service**：Application / Use Case 编排边界，是编排者（orchestrator），不是部署单元，也不因编排而成为 Fact Owner。
- **Manager**：必须具备 `owned_resource + lifecycle + collection/resource invariant` 三要素；缺一不得使用 Manager 命名。
- **Repository**：aggregate / fact owner 的持久化端口（port），体现依赖倒置（高层持有 port，Infra 实现）；不是 DTO CRUD、HTTP client 或协议访问封装。
- **Adapter**：外部系统 / 协议 / 第三方 anti-corruption boundary（翻译边界），不得成为 Fact Owner。
- **Controller**：inbound delivery boundary（UI / API / command 入口），不是 Adapter、不是持久化。

## 二、Authority / Input

### Authority

- HY-OD-002 V2.1（产品与工程正式事实，docx 提取文本已核对）
- ADR-HY-007（服务能力与成熟度目录；架构内核 / 能力引擎 ≠ microservice / process / deployment unit）
- ADR-HY-013（架构内核定义与边界）
- ADR-HY-014（能力引擎体系与准入标准）
- WBS-01 1.1 `TD02-WBS01-MODULE-COMPILATION-UNITS`（模块与编译单元唯一基线）
- WBS-02 1.0 `TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES`（模块职责与依赖方向唯一基线）
- GitHub Issue #1338（本 Atomic Task 任务源）

### Input（唯一基线）

```text
generated_from = TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES 1.0
modules = 17（继承 WBS-01 1.1；Fact F=16，Technical T=6）
candidates = 70（本次实码扫描所得六类后缀 class/struct 实际定义数）
```

### Existing Implementation（仅作 Evidence）

本次对 `src/ apps/ services/` 三目录（排除 `dependence/ build/ third-party/`）做全量实码扫描，统计口径：`class/struct` 声明中**类名以** `Engine|Service|Manager|Repository|Adapter|Controller` 结尾、且为**实际定义**（排除前置声明、namespace 内 `class X;` 前置声明）的数量。扫描结果：**70 个候选定义**（详见第十四章 Evidence Ledger）。扫描命令与中间制品见第二十章。

## 三、Engine Responsibility Card

| 属性 | 内容 |
|---|---|
| 职责 | 明确的领域 / 能力执行核心：承载可执行的领域行为、状态机推进、计算 / 转换 / 调度语义；类是领域逻辑的执行载体 |
| 负责 | 领域内执行语义、核心算法、状态机、规则求值、模型运算 |
| 不负责 | 自身不自动获得业务事实（Fact）所有权；不定义应用用例编排边界；不承担进程 / 微服务 / 部署单元身份 |
| 生命周期 | 由宿主显式构造与销毁；执行生命周期（init/run/stop）由宿主编排 |
| 状态所有权 | 可拥有执行态（当前执行上下文、中间计算态），不拥有业务 Fact |
| 依赖方向 | 可依赖领域模型与公开契约（port）；不依赖具体 Infra / UI / Adapter 实现 |
| 典型证据 | `HyProjectModelEngine`、`ECCEngine`、`IBindingEngine`(port)、`BindingEngine` |
| 反例 | 用 Engine 表示独立进程 / 微服务；用 Engine 持有持久化 Fact |

## 四、Service Responsibility Card

| 属性 | 内容 |
|---|---|
| 职责 | Application / Use Case 编排边界：接收请求、协调领域能力与 Repository port、执行用例流程、返回结果 |
| 负责 | 用例编排、事务 / 流程边界、跨领域协作的编排逻辑 |
| 不负责 | 不是部署单元（≠ 微服务 / 进程）；不因编排自动成为 Fact Owner；不直接操作持久化字节 / 协议字节 |
| 生命周期 | 应用组装期构造；生命周期随容器 / 组合根管理 |
| 状态所有权 | 一般不拥有业务 Fact；可拥有编排态（当前用例上下文） |
| 依赖方向 | 依赖领域契约与 Repository port（接口），依赖被编排的能力；不依赖具体 Infra 实现（依赖倒置） |
| 典型证据 | `IProjectService`/`ProjectService`、`ITagService`、`HyTagService`、`HyBindingService`、`IAlarmService`/`AlarmService`、`IRuntimeServices` 族 |
| 反例 | 把 `*Service` 当作微服务进程名；Service 直连具体 DB / 协议客户端 |

## 五、Manager Responsibility Card

| 属性 | 内容 |
|---|---|
| 前置条件（三要素，缺一不得使用） | ① owned_resource：拥有明确被管理的资源 / 对象集合；② lifecycle：有显式生命周期操作（init/start/stop/connect/disconnect/load/save 等）；③ collection/resource invariant：对集合 / 资源维护不变量（唯一性、状态机合法转换、去重、计数一致性） |
| 职责 | 对 owned_resource 集合的注册、索引、生命周期编排与不变量维护 |
| 不负责 | 不承担用例编排（那是 Service）；不承担领域执行核心（那是 Engine）；不得成为 god object / 万能 Manager |
| 状态所有权 | 拥有所管理的资源集合及其一致性状态 |
| 生命周期 | 显式生命周期操作必须存在且由宿主调用；不得隐式单例化 |
| 依赖方向 | 依赖被管理资源的契约；不依赖具体 UI / 具体 Infra 实现 |
| 典型证据 | `DataSourceManager`、`MqttConnectionManager`、`OnlineConfigManager`、`AlarmManager`、`IEC61499RuntimeManager` |
| 反例 | 三要素缺一的 `*Manager`（本 WBS 判 MISNAMED_OR_OVERLOADED，如 `I18nManager`）；Manager 隐式单例 |

## 六、Repository Responsibility Card

| 属性 | 内容 |
|---|---|
| 职责 | aggregate / fact owner 的持久化端口（port）：对持久化实体的增删改查、查询与事务边界的抽象 |
| 负责 | 为高层提供持久化抽象接口；Infra 实现负责真实存储字节 |
| 不负责 | 不是 DTO CRUD 泛化容器；不是 HTTP client / 协议访问封装；不承载协议编解码（那是 Adapter） |
| 生命周期 | 端口生命周期随容器管理；存储生命周期由 Infra 实现负责 |
| 状态所有权 | 端口不拥有业务 Fact（Fact 归模块 / aggregate 所有）；实现侧可拥有存储连接 / 会话态 |
| 依赖方向 | **依赖倒置**：高层模块持有 Repository port（接口），Infra 模块提供实现并反向实现端口；高层不得依赖 Infra concrete |
| 典型证据 | `IProjectRepository`(application port) → `ProjectRepository`(infrastructure 实现)；`IAssetRepository`→`AssetRepository` 等 6 对 |
| 反例 | 协议客户端命名为 `*Repository`（如服务端 `ModbusRepository`/`MqttRepository`/`OpcuaRepository`，见第十四章 MISNAMED）；Repository 无 port 直接 concrete 被高层依赖（无依赖倒置） |

## 七、Adapter Responsibility Card

| 属性 | 内容 |
|---|---|
| 职责 | 外部系统 / 协议 / 第三方 anti-corruption boundary（防腐翻译边界）：协议连接、编解码、消息翻译、模型映射 |
| 负责 | 协议接入、外部模型 ↔ 领域模型翻译、第三方差异隔离 |
| 不负责 | 不得成为 Fact Owner；不承载业务用例编排；不自行定义领域规则 |
| 生命周期 | 由宿主（如协议网关 / 适配器管理器）编排连接生命周期 |
| 状态所有权 | 可拥有连接 / 会话 / 协议状态；不拥有业务 Fact |
| 依赖方向 | 依赖领域模型与契约；对协议 SDK 的依赖被隔离在 Adapter 内部 |
| 典型证据 | `HyGatewayAdapter`、`HyMqttAdapter`、`HyMockSparkplugAdapter`、`IProtocolAdapter`(port)、`ModbusAdapter`、`MockProtocolAdapter`、`ProjectDocumentModelAdapter` |
| 反例 | Adapter 变成 Fact Owner；Adapter 直连业务编排 |

## 八、Controller Responsibility Card

| 属性 | 内容 |
|---|---|
| 职责 | inbound delivery boundary（入站交付边界）：承接 UI / API / command 入口，转换为领域 / 应用调用 |
| 负责 | 入站请求解析、参数校验、调用编排边界（UI 侧）、UI 状态投影 |
| 不负责 | 不是 Adapter（不承担协议防腐翻译）；不是持久化；不承担用例编排核心（调用 Service 即可） |
| 生命周期 | 随宿主 UI 会话 / 页面生命周期 |
| 状态所有权 | 可拥有 UI 会话 / 编辑态（临时态）；不拥有业务 Fact |
| 依赖方向 | 依赖 Application Service / 领域契约；不依赖具体 Infra |
| 典型证据 | `CanvasController`、`DeviceModelEditorController`、`ProjectDocumentController` |
| 反例 | Controller 直接操作 DB / 协议字节；Controller 承担 Adapter 职责 |

## 九、Lifecycle & State Ownership Matrix

| 类型 | 生命周期归属 | 可拥有状态 | 不可拥有状态 | 状态持久化 |
|---|---|---|---|---|
| Engine | 宿主显式构造 / 销毁；init-run-stop 由宿主编排 | 执行态（当前执行上下文、中间计算态） | 业务 Fact | 否 |
| Service | 容器 / 组合根管理 | 编排态（当前用例上下文） | 业务 Fact（不因编排获得） | 否 |
| Manager | 显式生命周期操作（三要素之一） | 所管理资源集合 + 一致性状态 | 用例编排 / 领域执行核心 | 视资源（如 AlarmManager 可落盘 rules/history） |
| Repository(port) | 容器管理 | 无（纯抽象） | 业务 Fact | — |
| Repository(impl) | 存储生命周期（连接 / 会话） | 存储连接 / 会话态 | 业务 Fact 所有权 | 是（存储字节） |
| Adapter | 宿主编排连接生命周期 | 连接 / 会话 / 协议状态 | 业务 Fact | 否 |
| Controller | 宿主 UI 会话 / 页面生命周期 | UI 会话 / 编辑态（临时态） | 业务 Fact、持久化 | 否 |

关键规则：**Fact Ownership 唯一性继承 WBS-02**。任何实现层类型不得因命名 / 编排 / 组装而自动获得业务 Fact 所有权；Fact 归属由 WBS-02 模块职责卡与 `F-01..F-16` 分配唯一决定。

## 十、Dependency / Collaboration Rules

1. **六类间协作方向**：Controller → Service → (Engine / Manager / Repository-port)；Adapter 由宿主 / Manager 编排；Engine 被 Service 或宿主调用。
2. **依赖倒置（继承 WBS-02）**：高层模块（application / use case 侧）持有 Repository port（接口）；Infra 实现反向实现端口。高层**不得**直接依赖 `M-PLATFORM-INFRA` concrete（WBS-02 硬约束）。
3. **Repository 不得被 Adapter 替代**：协议访问 / 外部系统访问必须走 Adapter（anti-corruption），不得以 Repository 命名承载协议客户端职责。
4. **Manager 三要素硬性**：无 owned_resource + lifecycle + collection invariant 三者齐备，禁止使用 Manager 命名。
5. **状态所有权**：类型只拥有 Responsibility Card 与第九章程允许的状态；业务 Fact 所有权唯一属于 WBS-02 分配模块。
6. **命名即契约**：类名后缀必须与 Responsibility Card 语义一致；名实不符判 MISNAMED_OR_OVERLOADED。

## 十一、Decision Tree

新增实现层类型时，按以下决策树确定目标类别（终态只允许六类 + SPLIT_RESPONSIBILITY + REVIEW_REQUIRED）：

```text
开始
├─ 是持久化端口（为 fact/aggregate 提供存取抽象）？ ──→ Repository(port)
│     └─ 高层持接口、Infra 实现（依赖倒置）？否则 REVIEW_REQUIRED
├─ 是协议/外部系统/第三方防腐翻译边界？ ──→ Adapter
├─ 是 UI/API/command 入站交付边界？ ──→ Controller
├─ 是应用用例编排边界（跨领域协作）？ ──→ Service
│     └─ 以"Service"命名微服务/部署单元？ ──→ 禁止（命名违规，记 Gap）
├─ 是领域/能力执行核心（执行语义、状态机、算法）？ ──→ Engine
│     └─ 以"Engine"命名进程/微服务？ ──→ 禁止（命名违规，记 Gap）
└─ 需要管理资源集合且三要素齐备（owned_resource+lifecycle+invariant）？ ──→ Manager
      ├─ 三要素缺一 ──→ 禁用 Manager；按职责改判（多数为 Service）或 REVIEW_REQUIRED
      └─ 隐式单例 ──→ REVIEW_REQUIRED（Manager 不得隐式单例）
任何命名与职责不一致 → 改判或记 MISNAMED_OR_OVERLOADED
职责横跨两类的强内聚实现 → SPLIT_RESPONSIBILITY（拆分建议，路由 WBS-05）
```

本 WBS 对现有 70 个候选逐项应用该决策树（见第十四章）；终态：六类全覆盖，无 SPLIT_REQUIRED 终态、无未分类、无歧义（详见第十九章 Mechanical Gate）。

## 十二、Naming Rules

1. 后缀即职责：类名以 `Engine/Service/Manager/Repository/Adapter/Controller` 结尾时，必须满足对应 Responsibility Card。
2. `I*Service / I*Repository / I*Adapter`：接口（port）用 `I` 前缀 + 六类后缀；实现类名不得复用接口名。
3. `*ServiceImpl`：Service 接口实现可用 `Impl` 后缀；`Impl` 不是第七类，仅是实现惯例（见第十四章备注）。
4. 禁止：`*Manager` 用于无三要素的资源；`*Repository` 用于协议客户端；`*Engine` 用于进程；`*Service` 用于微服务 / 部署单元。
5. 模块化命名：类型名应体现其 WBS-01 模块归属语义；跨模块命名需在 WBS-02 依赖规则内。

## 十三、Anti-patterns

| Anti-pattern | 表现 | 处置 |
|---|---|---|
| God Manager | 无三要素的万能 `*Manager`，承担编排 + 存储 + 协议 | 判 MISNAMED_OR_OVERLOADED；按职责拆分（Service + Repository port） |
| Repository 伪装协议客户端 | `*Repository` 内含 MQTT/Modbus/OPC UA 连接与协议读写 | 判 MISNAMED_OR_OVERLOADED；改名为 `*Adapter` / `*Client` |
| Engine 伪装进程 | `*Engine` 被当作独立进程 / 微服务 / 部署单元 | 命名违规，记 Gap；部署语义归 ADR-HY-007 |
| Service 微服务化 | `*Service` 命名被当作微服务进程 | 命名违规，记 Gap；Application Service ≠ 部署单元 |
| Manager 隐式单例 | `*Manager` 以 static instance() 暴露且无集合不变量 | REVIEW_REQUIRED / MISNAMED_OR_OVERLOADED（如 I18nManager） |
| Controller 越界 | Controller 直连 DB / 协议 / 持久化 | 判 MISNAMED_OR_OVERLOADED；改走 Service + Repository port |
| 依赖倒置缺失 | 高层直接依赖 Infra concrete | REVIEW_REQUIRED；路由 TD-19 |

## 十四、Existing Evidence Ledger

以下为本次实码扫描的 **70 个候选定义**（`src/ apps/ services/`，排除前置声明；口径见第二章）。Verdict 取值：`CONFORMING` / `ACCEPTABLE_SPECIALIZATION` / `REVIEW_REQUIRED` / `MISNAMED_OR_OVERLOADED`。Landing Owner = WBS-02 模块。

### 14.1 Engine（4）

| # | Class | File | CMake Target | WBS-01 Module | 实际职责证据 | State Ownership | Lifecycle | 目标类别 | Verdict | Landing Owner |
|---|---|---|---|---|---|---|---|---|---|---|
| E1 | HyProjectModelEngine | src/model/project-model/HyProjectModelEngine.h | hy_project_model | M-ENG-RELEASE | 工程模型操作执行核心（模型创建/修改/保存语义执行） | 执行态 | 宿主显式 | Engine | CONFORMING | M-ENG-RELEASE |
| E2 | ECCEngine | src/iec61499/ECCEngine.h | huayan_iec61499_model | M-MODEL | IEC 61499 ECC 状态机执行核心 | 执行态（ECC 状态） | init/step | Engine | CONFORMING | M-MODEL |
| E3 | IBindingEngine | src/contracts/services/ibindingengine.h | HuayanShared（src/common/CMakeLists 引入） | M-UI-DESIGNER（过渡混装） | BindingEngine 能力契约（port） | 无 | 容器管理 | Engine(port) | CONFORMING | M-RUNTIME-EXEC |
| E4 | BindingEngine | src/common/core/services/impl/bindingengine.h | HuayanShared | M-UI-DESIGNER（过渡混装） | IBindingEngine 实现，绑定执行核心 | 执行态 | 宿主显式 | Engine | CONFORMING | M-RUNTIME-EXEC |

### 14.2 Service（29）

| # | Class | File | CMake Target | WBS-01 Module | 实际职责证据 | State Ownership | Lifecycle | 目标类别 | Verdict | Landing Owner |
|---|---|---|---|---|---|---|---|---|---|---|
| S1 | IProjectService | src/application/include/.../engineering/IProjectService.h | hy_application | M-ENG-RELEASE | 工程用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S2 | IAssetService | .../engineering/IAssetService.h | hy_application | M-ENG-RELEASE | 资产用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S3 | IDeploymentService | .../engineering/IDeploymentService.h | hy_application | M-ENG-RELEASE | 部署用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S4 | IPackageService | .../engineering/IPackageService.h | hy_application | M-ENG-RELEASE | 打包用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S5 | IReleaseService | .../engineering/IReleaseService.h | hy_application | M-ENG-RELEASE | 发布用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S6 | IVersionService | .../governance/IVersionService.h | hy_application | M-ASSET-META | 版本治理用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ASSET-META |
| S7 | IProjectQueryService | .../project/ProjectService.h | hy_application | M-ENG-RELEASE | 工程查询用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S8 | IProjectCommandService | .../project/ProjectService.h | hy_application | M-ENG-RELEASE | 工程命令用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S9 | IEngineService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC(契约承载于 hy_application) | 运行时引擎能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S10 | IStateService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC | 运行时状态能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S11 | IRuleService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC | 规则能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S12 | IActionService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC | 动作执行能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S13 | IAlarmService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC | 告警能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S14 | ITrendService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC | 趋势能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S15 | IBindingService | .../runtime/IRuntimeServices.h | hy_application | M-RUNTIME-EXEC | 绑定能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S16 | ITagQueryService | .../tag/TagService.h | hy_application | M-RUNTIME-EXEC | Tag 查询用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S17 | ITagCommandService | .../tag/TagService.h | hy_application | M-RUNTIME-EXEC | Tag 命令用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S18 | ITagSubscriptionService | .../tag/TagService.h | hy_application | M-RUNTIME-EXEC | Tag 订阅用例契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S19 | HyBindingService | src/binding/HyBindingService.h | hy_binding | M-RUNTIME-EXEC | 运行时绑定执行服务（监听 TagValue 转发至绑定目标） | 编排态 | 容器 | Service | CONFORMING | M-RUNTIME-EXEC |
| S20 | HyTagService | src/tags/HyTagService.h | hy_tags | M-RUNTIME-EXEC | 运行时 Tag 服务（注册/读写/订阅，HyBus 订阅者） | 编排态 | 容器 | Service | CONFORMING | M-RUNTIME-EXEC |
| S21 | IAuthService | src/contracts/services/iauthservice.h | HuayanShared（引入） | M-UI-DESIGNER（过渡混装） | 认证能力契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-ENG-RELEASE |
| S22 | ITagService | src/common/core/services/itagservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | Tag 领域服务契约（注册/读写/查询，port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S23 | MockTagService | src/common/core/services/mocktagservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | ITagService Mock 实现（simulateDataUpdate） | 编排态 | 容器 | Service | ACCEPTABLE_SPECIALIZATION | M-RUNTIME-EXEC |
| S24 | StaticTagService | src/common/core/services/statictagservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | ITagService 静态配置实现（loadFromFile） | 编排态 | load | Service | ACCEPTABLE_SPECIALIZATION | M-RUNTIME-EXEC |
| S25 | IAlarmService | src/common/core/services/ialarmservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | 告警评估/事件契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-RUNTIME-EXEC |
| S26 | IHistoryService | src/common/core/services/ihistoryservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | 历史趋势查询契约（port） | 无 | 容器 | Service(port) | CONFORMING | M-HISTORY |
| S27 | AlarmService | src/common/core/services/impl/alarmservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | IAlarmService 实现（依赖 ITagService 求值） | 编排态 | 容器 | Service | CONFORMING | M-RUNTIME-EXEC |
| S28 | HistoryService | src/common/core/services/impl/historyservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | IHistoryService 实现（内部 IHistoryBackend/JsonlFileBackend） | 编排态 | 容器 | Service | CONFORMING | M-HISTORY |
| S29 | MemoryTrendService | src/common/core/services/impl/memorytrendservice.h | HuayanShared | M-UI-DESIGNER（过渡混装） | 内存版趋势服务实现 | 编排态 | 容器 | Service | ACCEPTABLE_SPECIALIZATION | M-HISTORY |

### 14.3 Manager（7）

| # | Class | File | CMake Target | WBS-01 Module | 实际职责证据 | State Ownership | Lifecycle | 目标类别 | Verdict | Landing Owner |
|---|---|---|---|---|---|---|---|---|---|---|
| M1 | DataSourceManager | src/common/core/services/datasourcemanager.h | HuayanShared | M-UI-DESIGNER（过渡混装） | 管理 IProtocolAdapter 集合的 load/start/stop；adapterById 索引 + 当前值缓存 | 资源集合 + 一致性 | startAll/stopAll/startAdapter/stopAdapter | Manager | CONFORMING（三要素齐） | M-ADAPTER |
| M2 | MqttConnectionManager | apps/designer/src/online/MqttConnectionManager.h | HuayanDesigner | M-DESIGNER-SHELL（承载 M-UI-DESIGNER） | MQTT 连接状态机 + 订阅管理（connect/subscribe/publish/disconnect） | 连接/订阅集合 | connectToBroker/disconnectFromBroker | Manager | CONFORMING（三要素齐） | M-UI-DESIGNER |
| M3 | OnlineConfigManager | apps/designer/src/online/OnlineConfigManager.h | HuayanDesigner | M-DESIGNER-SHELL（承载 M-UI-DESIGNER） | 在线数据源配置集合 + 部署状态机（scanRuntimes/addDataSource/updateDataSource） | 配置集合 + 部署态 | scan/load/deploy 状态机 | Manager | CONFORMING（三要素齐） | M-UI-DESIGNER |
| M4 | AlarmManager | apps/runtime/src/alarm/AlarmManager.h | HuayanRuntime | M-RUNTIME-SHELL（承载 M-UI-RUNTIME） | 告警规则 + 活动告警 + 历史集合管理（addRule/acknowledge/loadFromDisk/saveToDisk） | 告警集合 + 状态机 | loadFromDisk/saveToDisk | Manager | CONFORMING（三要素齐） | M-UI-RUNTIME |
| M5 | IEC61499RuntimeManager | apps/runtime/src/core/iec61499/IEC61499RuntimeManager.h | HuayanRuntime | M-RUNTIME-SHELL（承载 M-UI-RUNTIME） | FB 实例集合（blocks_）注册 + 事件路由/周期执行（loadFromProject/start/stop） | 执行实例集合 | load→start→stop | Manager | CONFORMING（三要素齐） | M-UI-RUNTIME |
| M6 | SeqManager | src/gateways/mqtt-bus/sparkplug_contract.h | hy_gateway / huayan_modbus_gateway | M-ADAPTER | Sparkplug 连接级 seq 序号计数器管理（单调推进） | 序号计数集合 | 连接生命周期推进 | Manager | ACCEPTABLE_SPECIALIZATION（集合不变量较窄，属协议内部序号状态） | M-ADAPTER |
| M7 | I18nManager | apps/common/i18n/I18nManager.h | HuayanI18n | M-UI-DESIGNER | 翻译字典 + locale 状态；**显式单例**（static instance()）；**无集合不变量**（单一字典非集合） | 字典态 | loadLanguage/setBaseDir | 非 Manager（应改判 Service） | MISNAMED_OR_OVERLOADED（三要素缺 invariant；且为单例） | M-UI-DESIGNER |

### 14.4 Repository（20）

| # | Class | File | CMake Target | WBS-01 Module | 实际职责证据 | State Ownership | Lifecycle | 目标类别 | Verdict | Landing Owner |
|---|---|---|---|---|---|---|---|---|---|---|
| R1 | IProjectRepository | src/application/include/.../engineering/IProjectRepository.h | hy_application | M-ENG-RELEASE | 工程持久化端口（port） | 无 | 容器 | Repository(port) | CONFORMING | M-ENG-RELEASE |
| R2 | IAssetRepository | .../engineering/IAssetRepository.h | hy_application | M-ENG-RELEASE | 资产持久化端口（port） | 无 | 容器 | Repository(port) | CONFORMING | M-ENG-RELEASE |
| R3 | IDeploymentRepository | .../engineering/IDeploymentRepository.h | hy_application | M-ENG-RELEASE | 部署持久化端口（port） | 无 | 容器 | Repository(port) | CONFORMING | M-ENG-RELEASE |
| R4 | IPackageRepository | .../engineering/IPackageRepository.h | hy_application | M-ENG-RELEASE | 打包持久化端口（port） | 无 | 容器 | Repository(port) | CONFORMING | M-ENG-RELEASE |
| R5 | IReleaseRepository | .../engineering/IReleaseRepository.h | hy_application | M-ENG-RELEASE | 发布持久化端口（port） | 无 | 容器 | Repository(port) | CONFORMING | M-ENG-RELEASE |
| R6 | IVersionRepository | .../governance/IVersionRepository.h | hy_application | M-ASSET-META | 版本持久化端口（port） | 无 | 容器 | Repository(port) | CONFORMING | M-ASSET-META |
| R7 | ProjectRepository | src/infrastructure/.../engineering/ProjectRepository.h | hy_infrastructure | M-PLATFORM-INFRA | IProjectRepository 实现（依赖倒置实现侧） | 存储连接/会话态 | 容器 | Repository(impl) | CONFORMING | M-PLATFORM-INFRA |
| R8 | AssetRepository | src/infrastructure/.../engineering/AssetRepository.h | hy_infrastructure | M-PLATFORM-INFRA | IAssetRepository 实现 | 存储态 | 容器 | Repository(impl) | CONFORMING | M-PLATFORM-INFRA |
| R9 | DeploymentRepository | src/infrastructure/.../engineering/DeploymentRepository.h | hy_infrastructure | M-PLATFORM-INFRA | IDeploymentRepository 实现 | 存储态 | 容器 | Repository(impl) | CONFORMING | M-PLATFORM-INFRA |
| R10 | PackageRepository | src/infrastructure/.../engineering/PackageRepository.h | hy_infrastructure | M-PLATFORM-INFRA | IPackageRepository 实现 | 存储态 | 容器 | Repository(impl) | CONFORMING | M-PLATFORM-INFRA |
| R11 | ReleaseRepository | src/infrastructure/.../engineering/ReleaseRepository.h | hy_infrastructure | M-PLATFORM-INFRA | IReleaseRepository 实现 | 存储态 | 容器 | Repository(impl) | CONFORMING | M-PLATFORM-INFRA |
| R12 | VersionRepository | src/infrastructure/.../governance/VersionRepository.h | hy_infrastructure | M-PLATFORM-INFRA | IVersionRepository 实现 | 存储态 | 容器 | Repository(impl) | CONFORMING | M-PLATFORM-INFRA |
| R13 | HistoryRepository | services/hy-service-storage-history/src/HistoryRepository.h | hy-service-storage-history | M-HISTORY | M-HISTORY 事实记录 write/query 持久化核心（文件存储 + mutex + 记录集合） | 历史记录集合 | 构造即打开存储 | Repository | CONFORMING | M-HISTORY |
| R14 | BindingRepository | services/hy-service-runtime-binding/src/BindingRepository.h | hy-service-runtime-binding | M-RUNTIME-EXEC | RuntimeBinding 文件持久化 + 集合索引（m_bindings + mutex）；无独立 port 接口 | 绑定记录集合 | 构造即初始化存储 | Repository | ACCEPTABLE_SPECIALIZATION（有持久化职责与集合不变量，但为 concrete 无 port/impl 倒置） | M-RUNTIME-EXEC |
| R15 | RuntimeBindingRepository | services/hy-service-runtime-binding/src/RuntimeRepository.h | hy-service-runtime-binding | M-RUNTIME-EXEC | Runtime 实例/上下文文件持久化（storageRoot + map） | 实例/上下文集合 | 构造即初始化存储 | Repository | ACCEPTABLE_SPECIALIZATION（同上） | M-RUNTIME-EXEC |
| R16 | RuntimeRepository | services/hy-service-runtime-engine/src/RuntimeRepository.h | hy-service-runtime-engine | M-RUNTIME-EXEC | 运行实例 + 上下文持久化（instancesRoot/contextsRoot + 内存索引） | 实例/上下文集合 | 构造即创建目录 | Repository | ACCEPTABLE_SPECIALIZATION（同上） | M-RUNTIME-EXEC |
| R17 | MonitorRepository | services/hy-service-runtime-monitor/src/MonitorRepository.h | hy-service-runtime-monitor | M-RUNTIME-EXEC | 告警状态/趋势点文件持久化（getAlarmState/listActiveAlarms/getSamples） | 监控事实集合 | 构造即初始化存储 | Repository | ACCEPTABLE_SPECIALIZATION（同上） | M-RUNTIME-EXEC |
| R18 | ModbusRepository | services/hy-service-adapter-modbus/src/ModbusRepository.h | hy-service-adapter-modbus | M-ADAPTER | 内存 device/register 集合 CRUD + **libmodbus TCP 读写封装**（writeValue/readValue） | 连接/协议态 | 构造/析构 | 非 Repository（协议客户端 + 内存仓储混合） | MISNAMED_OR_OVERLOADED（协议访问封装命名 Repository；无 port 倒置） | M-ADAPTER |
| R19 | MqttRepository | services/hy-service-adapter-mqtt/src/MqttRepository.h | hy-service-adapter-mqtt | M-ADAPTER | MQTTClient 连接管理 + broker/topic/message 内存存储 + publish | 连接/协议态 | 构造/析构 | 非 Repository（协议客户端） | MISNAMED_OR_OVERLOADED（同上） | M-ADAPTER |
| R20 | OpcuaRepository | services/hy-service-adapter-opcua/src/OpcuaRepository.h | hy-service-adapter-opcua | M-ADAPTER | open62541 client 连接 + endpoint/node 集合 + read/write（connect/getStatus） | 连接/协议态 | connect/disconnect | 非 Repository（协议客户端） | MISNAMED_OR_OVERLOADED（同上） | M-ADAPTER |

### 14.5 Adapter（7）

| # | Class | File | CMake Target | WBS-01 Module | 实际职责证据 | State Ownership | Lifecycle | 目标类别 | Verdict | Landing Owner |
|---|---|---|---|---|---|---|---|---|---|---|
| A1 | HyGatewayAdapter | src/gateways/core/HyGatewayAdapter.h | hy_gateway_core / hy_gateway | M-ADAPTER | 协议网关基类：消息路由 / 翻译边界 | 连接/路由态 | 宿主编排 | Adapter | CONFORMING | M-ADAPTER |
| A2 | HyMqttAdapter | src/gateways/adapters/mqtt/HyMqttAdapter.h | hy_gateway | M-ADAPTER | MQTT 协议适配（继承 HyGatewayAdapter） | 连接态 | 宿主编排 | Adapter | CONFORMING | M-ADAPTER |
| A3 | HyMockSparkplugAdapter | src/adapters/mock-sparkplug/HyMockSparkplugAdapter.h | hy_adapters | M-ADAPTER | Sparkplug Mock 适配器（anti-corruption + 仿真） | 仿真态 | 宿主编排 | Adapter | CONFORMING | M-ADAPTER |
| A4 | IProtocolAdapter | src/common/core/services/iprotocoladapter.h | HuayanShared | M-UI-DESIGNER（过渡混装） | 协议连接/读写契约（port） | 无 | 容器 | Adapter(port) | CONFORMING | M-ADAPTER |
| A5 | ModbusAdapter | src/common/core/services/impl/modbusadapter.h | HuayanShared | M-UI-DESIGNER（过渡混装） | IProtocolAdapter 的 Modbus 实现 | 连接态 | 宿主编排 | Adapter | CONFORMING | M-ADAPTER |
| A6 | MockProtocolAdapter | src/common/core/services/impl/mockprotocoladapter.h | HuayanShared | M-UI-DESIGNER（过渡混装） | IProtocolAdapter 的 Mock 实现 | 仿真态 | 宿主编排 | Adapter | CONFORMING | M-ADAPTER |
| A7 | ProjectDocumentModelAdapter | src/iec61499/adapter/ProjectDocumentModelAdapter.h | huayan_iec61499_model | M-MODEL | ProjectDocument ↔ DeviceModel 模型翻译（deviceModelFromJson/fbTypesFromJson） | 无（静态翻译） | 无 | Adapter | CONFORMING | M-MODEL |

### 14.6 Controller（3）

| # | Class | File | CMake Target | WBS-01 Module | 实际职责证据 | State Ownership | Lifecycle | 目标类别 | Verdict | Landing Owner |
|---|---|---|---|---|---|---|---|---|---|---|
| C1 | CanvasController | apps/designer/src/canvas/CanvasController.h | HuayanDesigner | M-DESIGNER-SHELL（承载 M-UI-DESIGNER） | 画布编辑入站控制（QObject，QML 交互投影） | UI 编辑态 | 页面生命周期 | Controller | CONFORMING | M-UI-DESIGNER |
| C2 | DeviceModelEditorController | apps/designer/src/editor/DeviceModelEditorController.h | HuayanDesigner | M-DESIGNER-SHELL（承载 M-UI-DESIGNER） | 设备模型编辑入站控制 | UI 编辑态 | 页面生命周期 | Controller | CONFORMING | M-UI-DESIGNER |
| C3 | ProjectDocumentController | apps/designer/src/projectdocumentcontroller.h | HuayanDesigner | M-DESIGNER-SHELL（承载 M-UI-DESIGNER） | 工程文档入站控制（文档打开/保存/导航） | UI 会话态 | 页面生命周期 | Controller | CONFORMING | M-UI-DESIGNER |

> 备注：`*ServiceImpl`（如 `MqttServiceImpl`、`ProjectServiceImpl` 等 13 个）为 Service 接口的实现类，类名以 `Impl` 结尾，**不属于**六类后缀统计口径（命名惯例，非第七类）；其语义职责归对应 `I*Service` 的 Verdict，本 Ledger 不重复计数。前置声明（如 `class ITagService;`、`class BindingEngine;` 等）不计入候选。

## 十五、Manager 专项 Gate

规则：每个 `*Manager` 必须登记 `owned_resource / lifecycle / collection|resource invariant` 三项实证，缺一不得 CONFORMING。

| # | Manager | owned_resource | lifecycle | collection/resource invariant | 三要素 | 结论 |
|---|---|---|---|---|---|---|
| M1 | DataSourceManager | IProtocolAdapter 集合 + 当前值缓存 | startAll/stopAll/startAdapter/stopAdapter | adapterById 唯一索引；值更新分发一致性 | 齐 | CONFORMING |
| M2 | MqttConnectionManager | MQTT 连接 + 订阅集合 | connectToBroker/disconnectFromBroker | 连接状态机合法转换；订阅去重 | 齐 | CONFORMING |
| M3 | OnlineConfigManager | 数据源配置集合 + 部署状态 | scanRuntimes/load/updateDataSource | 数据源 id 唯一；部署状态机合法转换 | 齐 | CONFORMING |
| M4 | AlarmManager | 告警规则 + 活动告警 + 历史集合 | loadFromDisk/saveToDisk | rule 唯一；alarm 状态机（acknowledge 转换）；unacknowledgedCount 一致 | 齐 | CONFORMING |
| M5 | IEC61499RuntimeManager | FB 实例集合（blocks_）+ 路由/周期状态 | loadFromProject/start/stop | blocks_ 唯一索引；kMaxRoutingDepth=1000 防环 | 齐 | CONFORMING |
| M6 | SeqManager | Sparkplug 连接级 seq 计数器集合 | 连接生命周期推进 | seq 单调推进 / 回绕处理 | 齐（较窄） | ACCEPTABLE_SPECIALIZATION |
| M7 | I18nManager | 翻译字典（单例）+ locale 状态 | loadLanguage/setBaseDir | **无集合不变量**（单一字典非集合） | 缺 invariant | MISNAMED_OR_OVERLOADED |

统计：Manager 共 7 个；三要素齐全 6 个；证据不全 1 个（M7 I18nManager，缺 collection/resource invariant，且为显式单例）。

## 十六、Gap / Verdict Ledger

| # | 类型 | 类型类别 | 判定 | Gap 描述 | 建议处置 | 路由 |
|---|---|---|---|---|---|---|
| G1 | I18nManager | Manager | MISNAMED_OR_OVERLOADED | 无集合不变量且为显式单例；职责实为翻译服务 | 重命名为 `I18nService` / `TranslationService`（Service 卡），消除单例 | WBS-05 |
| G2 | ModbusRepository / MqttRepository / OpcuaRepository | Repository | MISNAMED_OR_OVERLOADED | 协议客户端 / 连接封装被命名 Repository；无 port 依赖倒置 | 改名 `*Adapter` / `*Client`；协议职责归 M-ADAPTER Adapter 卡 | WBS-05 + TD-19 |
| G3 | BindingRepository / RuntimeBindingRepository / RuntimeRepository / MonitorRepository | Repository | ACCEPTABLE_SPECIALIZATION | 服务进程内文件持久化存储，名实相符，但为 concrete 无 port/impl 倒置 | 后续引入端口接口（依赖倒置），高层依赖 port | WBS-05 / TD-19 |
| G4 | MockTagService / StaticTagService / MemoryTrendService / SeqManager | Service/Manager | ACCEPTABLE_SPECIALIZATION | 测试 / 静态配置 / 内存 / 协议内部变体，属可接受特化 | 维持；命名与语义一致 | — |
| G5 | HuayanShared 过渡混装 | — | 记录 | `src/common/core/services` 与 `src/contracts/services` 契约/实现当前承载于 HuayanShared（WBS-01 已记录过渡混装 M-ENG-RELEASE/M-MODEL/M-AUDIT） | 按 WBS-01/WBS-02 Landing Owner 迁移契约归属 | TD-19 |
| G6 | SeqManager 归属 | Manager | 记录 | sparkplug_contract.h 被 modbus/opcua gateway CMake 引用，Landing Owner 为 M-ADAPTER | 维持 M-ADAPTER | — |

> MISNAMED_OR_OVERLOADED / REVIEW_REQUIRED 均为 Gap 记录项，不阻断本 WBS 完成；按任务定义非停止条件。

## 十七、WBS-01 / WBS-02 Mapping

本 WBS 与 WBS-02 1.0 硬一致核对：

- 模块数 = **17**（M-CORE-FOUND、M-CORE-DOMAIN、M-MODEL、M-ENG-RELEASE、M-RUNTIME-EXEC、M-ASSET-META、M-PLATFORM-INFRA、M-PLATFORM-COMMON、M-ADAPTER、M-HISTORY、M-AUDIT、M-UI-DESIGNER、M-UI-RUNTIME、M-DESIGNER-SHELL、M-RUNTIME-SHELL、M-EXT-AI、M-SDK）：与 WBS-01 1.1 / WBS-02 1.0 一致，无新增 / 删除 / 重命名；
- Fact Family F = **16**、Technical T = **6**：与 WBS-02 一致；
- 高层（application / use case）持有 Repository port、Infra 实现端口：符合 WBS-02 依赖倒置（R1–R6 port / R7–R12 impl）；
- 高层无对 `M-PLATFORM-INFRA` concrete 的直接依赖（Evidence Ledger 中无高层直连 Infra concrete 记录）：符合 WBS-02 硬约束；
- WBS-02 模块 → 六类类型 Landing Owner 映射见第十四章各表 Landing Owner 列。

WBS-01 映射要点（Target CU → 类型承载）：

| WBS-01 Target CU | 承载类型（本 WBS） |
|---|---|
| hy_application | S1–S18、R1–R6（application port） |
| hy_infrastructure | R7–R12（Infra 实现） |
| hy_project_model | E1 |
| huayan_iec61499_model | E2、A7 |
| hy_tags | S20 |
| hy_binding | S19 |
| hy_gateway_core / hy_gateway | A1、A2、M6 |
| hy_adapters | A3 |
| HuayanShared | E3、E4、S21–S29、M1、A4–A6（过渡混装） |
| HuayanI18n | M7 |
| HuayanDesigner | M2、M3、C1–C3 |
| HuayanRuntime | M4、M5 |
| hy-service-adapter-modbus/mqtt/opcua | R18–R20 |
| hy-service-runtime-binding/engine/monitor | R14–R17 |
| hy-service-storage-history | R13 |

## 十八、WBS-05 / TD-19 Handoff

1. **WBS-05（类型职责治理 / 重命名重构）**：G1（I18nManager）、G2（Modbus/Mqtt/OpcuaRepository）需按本 WBS 判定在 WBS-05 中执行重命名 / 拆分；G3 需在 WBS-05 引入 Repository port 接口；G4 维持。
2. **TD-19（依赖治理）**：G3 的 concrete Repository 高层依赖、G5 的 HuayanShared 过渡混装契约迁移、任何依赖倒置缺口由 TD-19 按 WBS-02 规则治理。
3. **继承关系**：WBS-05 / TD-19 的实现必须继承本 WBS 的六类 Responsibility Card、三要素 Gate 与命名规则；本 WBS 的 Evidence Ledger 作为其改造基线。
4. **证据移交**：本 WBS 的 70 项 Evidence Ledger、扫描命令与中间制品（见第二十章）移交 WBS-05 作为起点事实。

## 十九、Mechanical Gate / Semantic Evidence Gate / Owner Gate

### 19.1 Mechanical Gate

| 检查项 | 要求 | 实测 | 结果 |
|---|---|---|---|
| 六类类型类别数 | = 6 | 6 | PASS |
| Responsibility Cards | = 6 | 6 | PASS |
| Candidates 全部分类（Classified） | = N | 70/70 | PASS |
| 未分类（Missing） | = 0 | 0 | PASS |
| 重复（Duplicate） | = 0 | 0 | PASS |
| Manager 证据不全数显式统计 | 显式列出 | 1（M7 I18nManager） | PASS（显式） |
| Service == microservice / deployment | = 0 | 0 | PASS |
| Engine == process | = 0 | 0 | PASS |
| Manager implicit singleton | = 0 | 1（I18nManager 显式单例，已判 MISNAMED 并记 Gap G1） | FAIL（记录 Gap） |
| WBS-02 conflicts | = 0 | 0 | PASS |
| 新增 module / process / deployment | = 0 | 0 | PASS |
| 文档修订号 / lifecycle 正确 | 0.1 / in-review | 0.1 / in-review | PASS |

> Manager implicit singleton = 1 为机械 FAIL（记录项）。按任务定义，该 Gap 以证据登记 + Gap Ledger（G1）方式处理，不阻断任务完成，路由 WBS-05。

### 19.2 Semantic Evidence Gate

- 每个 Verdict 均基于头文件 API / 成员 / 构造 / 继承 / 依赖 / 状态与生命周期证据（第十四章"实际职责证据"列），非凭类名推断；
- Manager 三要素按第十五章逐项实证；
- **Mechanical PASS 不推出 Semantic PASS**：本 WBS 的 Mechanical Gate 仅保证统计一致；语义结论以 Evidence Ledger 与 Manager 专项 Gate 为准；
- 语义风险项（MISNAMED_OR_OVERLOADED 4 项、单例 1 项）已全部登记 Gap（G1、G2）。

### 19.3 Owner Gate

- Atomic Task Gate：PASS（#1338 为可由单 PR 完成的 Atomic Task）；
- Owner Gate：`not-required`（任务定义；无未决 Owner 裁决）；
- 本 WBS 仅新增一份文档，不改源码 / CMake / ADR / 基线；
- 文档生命周期 `in-review`（0.1），生效需项目负责人批准（与 WBS-02 生效流程一致）。

## 二十、Validation & Verification

本任务为纯文档变更，验证以文档一致性 / 治理校验为主；构建类验证不适用。

| # | 命令 / 检查 | 用途 | 结果 |
|---|---|---|---|
| V1 | `python3 tools/docs/render_control_header.py --check docs/zh-CN/04-系统架构/TD02-WBS03-实现层类型职责规范.md` | 文档控制头一致性 | 见 PR 执行记录 |
| V2 | `python3 tools/docs/validate_docs.py --changed-base origin/main --strict-legacy` | 文档治理校验（frontmatter / trace / 文控表） | 见 PR 执行记录 |
| V3 | `python3 tools/inventory.py --check-ledger` | 文档清单 ledger 一致性 | 见 PR 执行记录 |
| V4 | `python3 tools/check_text_encoding.py`（或仓库编码检查脚本） | 文本编码一致性 | 见 PR 执行记录 |
| V5 | `python3 tools/validate_adr_registry.py` | ADR 注册表一致性 | 见 PR 执行记录 |
| V6 | `git diff --check` | 空白 / 冲突标记检查 | 见 PR 执行记录 |
| V7 | 六类定义扫描命令（第二章口径，见下） | Evidence 数字可复现 | 70 个候选 |

扫描命令（可复现）：

```bash
# 口径：class/struct 类名以 Engine|Service|Manager|Repository|Adapter|Controller 结尾、
#       排除前置声明（行尾 ; 或 namespace { class X; }）
python3 - <<'EOF'
import os, re
pat = re.compile(r'\b(?:class|struct)\s+((?:[A-Z][A-Z0-9_]*\s+){0,2}[A-Za-z_][A-Za-z0-9_]*(?:Engine|Service|Manager|Repository|Adapter|Controller))\b')
n = 0
for root in ('src','apps','services'):
    for dp, dn, fn in os.walk(root):
        if any(x in dp for x in ('build','third_party','dependence','autogen','node_modules')): continue
        for f in fn:
            if not f.endswith('.h'): continue
            for ln in open(os.path.join(dp,f), encoding='utf-8', errors='ignore').read().splitlines():
                m = pat.search(ln)
                if not m: continue
                d = ln[m.start():].strip()
                if d.endswith(';') or re.search(r';\s*\}\s*$', ln): continue
                n += 1
print(n)
EOF
```

- 不适用项（构建 / 编译 / 运行）：本任务不修改任何代码，编译类验证记为 `NOT-RUN`（不适用），不伪造 PASS。

## 相关文档与追踪

- Parent：TD-02 #1313（V0.0-TD-02 实现级软件架构与模块边界）
- 本 WBS：GitHub Issue #1338（TD-02 WBS-03 实现层类型职责规范）
- Input：TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES 1.0（source_commit 8513c8a3c799178166051727f5fd8c5cc666c5ce）；TD02-WBS01-MODULE-COMPILATION-UNITS 1.1
- Authority：HY-OD-002 V2.1、ADR-HY-007/013/014
- 下游：WBS-04 (#1339)、WBS-05 (#1340)；TD-19

## 修订记录

| 版本 | 日期 | 作者 | 变更摘要 | 状态 |
|---|---|---|---|---|
| 0.1 | 2026-08-12 | 架构负责人 | 初稿：六类 Responsibility Cards、70 项 Evidence Ledger、Manager 专项 Gate、Mechanical/Semantic/Owner Gate、WBS-01/02 Mapping、WBS-05/TD-19 Handoff | 评审中（in-review） |

## 附录 A：本 WBS 判定统计汇总

- 候选定义总数：**70**
- 六类分布：Engine 4 / Service 29 / Manager 7 / Repository 20 / Adapter 7 / Controller 3
- Verdict：CONFORMING 58 / ACCEPTABLE_SPECIALIZATION 8 / MISNAMED_OR_OVERLOADED 4 / REVIEW_REQUIRED 0
- Manager：7 个；三要素齐全 6 个；证据不全 1 个（I18nManager）
- Gap：6 项（G1–G6，见第十六章）
- WBS-02 冲突：0；新增 module / process / deployment：0
