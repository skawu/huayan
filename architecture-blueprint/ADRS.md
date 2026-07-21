# Huayan 架构决策记录（ADR）

> 状态：Accepted（开发实践已共识）｜Proposed（提议，待 Owner Gate）｜Superseded（被替代）
> 本文件为 `ADR-INDEX.md` 中各条 ADR 的完整正文。编号与索引一致。
> 凡 Accepted 条目：含义是**开发实践中已执行**；"写入 canonical 文档 + Owner Gate 裁决"仍是对应的 Formalization 开放动作。
> 格式遵循 Software Architect 角色模板：Status / Context / Decision / Consequences。

---

# ADR-001：DDD + Clean 分层

## Status
Accepted（开发实践共识；Formalization 待 Owner Gate）

## Context
整个后端长期演进需要一致的依赖纪律。前任交接确认全新增服务共同遵守：domain / application / services / infrastructure 四层骨架，且依赖方向严格单向。

这与 `technical-architecture.md` 的细粒度 `src/{foundation,domain,application,runtime,gateways,storage,protocols,infrastructure}` 落位**不冲突**——四层是依赖规则，细粒度目录是落位。

## Decision
采纳 DDD + Clean Architecture 作为依赖纪律：
- Domain 不依赖任何基础设施；
- Application 仅依赖 Domain；
- Repository 全部接口化（落在 infrastructure 实现，domain 定义端口）；
- Service 不直接访问文件系统，须经 infrastructure 端口。

## Consequences
- 更易：依赖方向可用 CI 门禁强约束；业务可无 Qt/无 FS 环境测试。
- 更难：历史模块（src/common、src/model 等）需逐层归位，短期有迁移成本。
- 关联：ADR-003（Repository 落 infrastructure）、ADR-005（Skeleton）。

---

# ADR-002：Runtime First（Runtime 边缘侧独立，不做超级微服务）

## Status
Accepted（最高优先级红线；Formalization 待 Owner Gate）

## Context
前任交接反复强调：Runtime 必须保持独立，Designer / 治理 / 版本 / 部署都不能污染 Runtime；并**明确否决**把 Runtime 做成"超级微服务"。终态中 Runtime 是边缘侧独立进程。

## Decision
- Runtime First 为最高优先级方向；
- Runtime 作为**首个硬 seam**，默认即独立进程（边缘侧），不与其他 BC 同进程捆绑；
- 禁止 Designer、工程治理、版本、部署逻辑反向污染 Runtime 核心状态；
- 否决 Runtime 超级微服务化；Runtime 保持边缘侧独立、可独立验证。

## Consequences
- 更易：Runtime 价值与稳定性独立保障；契合工业现场边缘部署；升级治理/Designer 不影响 Runtime。
- 更难：跨进程协作（与 Gateway / Historian / Alarm）需明确契约与可观测性（见 ADR-009、ADR-012）；
- 风险：若把"服务独立"误解为"Runtime 必须拆分内部"，会背离本决策——Runtime 内部仍可是模块化单体。

---

# ADR-003：Repository 规范

## Status
Accepted（已在 Package/Deployment/Release/Version 服务补齐；Formalization 待 Owner Gate）

## Context
历史实现中，Repository 首次落地常忘记路径校验，导致路径逃逸风险。后续在多个服务中集中补齐。

## Decision
所有 Repository 统一：
- 必须 `validateId()`，拒绝 `..` / `/` / `\` / 绝对路径；
- 不得访问其他服务的私有存储（如 Deployment 不得直连 Package Repository，须经 Package Service Client）；
- 文件系统访问一律经 infrastructure 端口，不直接 open 路径。

## Consequences
- 更易：消除路径遍历/越权访问；跨服务存储边界清晰。
- 更难：每个新 Repository 首件事即 `validateId()`（前任隐性知识②），有少量样板。
- 关联：ADR-001（Repository 接口化）、ADR-011（统一数据目录）。

---

# ADR-004：配置契约（config/default.json + print-config 全字段）

## Status
Accepted（多个 PR 已修复；Formalization 待 Owner Gate）

## Context
曾出现服务 `print-config` 漏输出字段，导致配置不可审计、排障困难。后续几乎所有服务都补了一轮。

## Decision
- `config/default.json` 为**唯一配置契约**；
- 所有服务的 `--print-config` 必须逐字段输出 `config/default.json` 的**全部**配置，不能少字段；
- 新服务开发流程中，Config 与 PrintConfig 为固定前置步骤（见 ADR-005）。

## Consequences
- 更易：配置可审计、可比对、排障快；满足工业现场合规诉求。
- 更难：配置增删字段时须同步 print-config 实现（前任隐性知识①）。
- 关联：ADR-005（Skeleton）、ADR-011（数据目录亦入配置）。

---

# ADR-005：Service Skeleton 规范

## Status
Accepted（开发流程事实标准；Formalization 待 Owner Gate）

## Context
前任交接指出，每个服务必须结构独立、可健康监测、配置可打印。当前许多服务"只有骨架、尚未填业务"是过渡态。

## Decision
每个 `services/hy-*` 服务必须包含：
```
CMakeLists.txt
config/default.json
src/main.cpp
Repository
Service
unit tests
```
并支持：
```
--health-check
--print-config
```
新服务开发固定顺序：**Skeleton → Repository → Config → Health → PrintConfig → Tests → 业务**。

## Consequences
- 更易：服务结构一致、可自动化校验与部署；新人按流程即可起步。
- 更难：骨架样板前期成本；过渡期出现"空骨架服务"需管理预期（ADR-005 过渡性，见 INDEX）。
- 关联：ADR-001/003/004 均被 Skeleton 引用。

---

# ADR-006：Protocol Adapter 规范

## Status
Accepted（倾向，待 Owner Gate 从"倾向"提升为决策）

## Context
协议层尚未统一，MQTT / OPCUA / IEC104 / S7 / Modbus 各自接入，易混进 application 层，造成耦合。

## Decision
- 协议实现统一落 `src/protocols/{mqtt,opcua,modbus,s7,iec104}`，**不得混在 application**；
- IEC61499 单独 `runtime/iec61499`，不塞进 domain；
- 接入必须走 `ProtocolAdapter` / `DataSourceNode` / Runtime 数据链路（红线），禁止 QML 直连；
- 目标：统一 Adapter 规范，使多协议可插拔、故障隔离。

## Consequences
- 更易：协议与业务解耦；新增协议不碰核心；便于统一适配与测试。
- 更难：需先定 Adapter 接口与能力描述（与 ADR-007 插件机制协同）。
- 关联：ADR-007（插件化协议）、ADR-009（seam）。

---

# ADR-007：Runtime 插件机制（ABI / Plugin / Factory，非脚本热加载）

## Status
Proposed

## Context
Huayan 是模型驱动平台，协议/数据源/可视化组件需以受控方式扩展。前任交接倾向 **ABI / Plugin / Factory** 形态，明确**不是脚本热加载**。

## Decision
- Runtime 扩展采用 ABI + Plugin + Factory 形态：稳定 ABI、能力 manifest、生命周期工厂；
- 经 `Platform Core` 插件宿主加载，沙箱隔离、故障隔离；
- 区别于"脚本热加载"——以编译期契约保障类型与版本安全；
- 协议插件与 ADR-006 的 `protocols/*` 收敛为同一套插件契约。

## Consequences
- 更易：核心稳定、扩展在外；类型/版本安全优于脚本；合规可审计。
- 更难：需设计稳定 ABI 与版本协商，避免早期锁死（v1 预留扩展字段）。
- 关联：ADR-006、ADR-009、ADR-012。

---

# ADR-008：领域事件总线（轻量 Domain/Application Event）

## Status
Proposed

## Context
跨 BC 协作当前多为直接依赖。前任交接考虑过事件总线，倾向**轻量 Domain Event / Application Event**，**不一开始上 Kafka / RabbitMQ / NATS** 等重量级。

## Decision
- 引入轻量领域事件总线作为 BC 间解耦主通道；
- 事件有**明确 schema 与拥有者 BC**，禁止匿名广播；
- 在 `schemas/*` 下版本化；默认异步，强一致必要场景走命令而非事件；
- 不引入外部消息中间件作为 v1 依赖（可在 seam 成熟后按需接入）。

## Consequences
- 更易：BC 耦合下降、可独立测试；为 CQRS 读模型与事件驱动 seam 打底。
- 更难：需事件 schema 治理；调试从调用栈变事件流，对可观测性提出要求（ADR-012）。
- 关联：ADR-010（读模型投影来源）、ADR-009。

---

# ADR-009：模块化单体 + 服务就绪 seam（Runtime 首个硬 seam）

## Status
Proposed

## Context
前任交接：当前倾向"服务独立、Runtime 单独"；我 v0.1 提过"模块化单体、不拆微服务"。二者需 reconciled——避免把"服务结构独立"误解为"现在就分布式拆散"。

## Decision
- 业务逻辑沉淀于 `src/*` **共享核心**，不以进程边界切碎；
- 每个 BC 通过 `services/hy-*` **独立可部署 skeleton**（ADR-005）存在，但是**部署选择**而非重写；
- **Runtime 是首个硬 seam**，默认即独立进程（边缘侧，见 ADR-002）；其余 BC 默认同进程，仅在出现独立扩缩/隔离需求时按契约提升为独立进程；
- 进程边界是**可逆**动作，不固化未稳接口为网络契约。

## Consequences
- 更易：边界未稳时改动成本低；CI 可强约束依赖；团队小沟通成本最低；Runtime 独立性与 ADR-002 一致。
- 更难：单体进程内无法独立扩缩；有状态 Runtime 按工程分片而非简单水平扩展。
- 权衡：相对"直接微服务"的核心优势是**可逆**；相对"纯单体"的代价是须维护 seam 契约。
- 关联：ADR-002、ADR-005、ADR-008。

---

# ADR-010：CQRS-lite 范围克制（仅高查询压力服务）

## Status
Proposed（修正 v0.1 的全局化写法）

## Context
SCADA/HMI 读写不对称，但前任交接明确：**CQRS 只在查询压力特别大的服务使用，不要全局 CQRS**。

## Decision
- **不全局引入 CQRS**；
- 仅在查询压力大的服务（如 Historian 读、HMI 高频查询）采用轻量读写分离：写侧保持命令 + ProjectDocument 强一致，读侧由领域事件（ADR-008）异步投影生成只读读模型；
- 不强制事件溯源（Event Sourcing），避免过度工程。

## Consequences
- 更易：高频读与写解耦，且只在必要处付出复杂度；
- 更难：读模型与写源存在最终一致窗口，UI 须明确数据新鲜度语义；
- 关联：ADR-008（投影来源）、ADR-012。

---

# ADR-011：数据目录统一 /userdata/huayan

## Status
Accepted（Formalization 待 Owner Gate）

## Context
数据散落 `/tmp`、`/home`、`./data`、工程目录会造成备份、权限、迁移混乱。

## Decision
所有数据目录统一位于 `/userdata/huayan/`；禁止写入 `/tmp`、`/home`、`./data`、工程目录。

## Consequences
- 更易：备份/权限/迁移边界清晰；契合工业现场运维习惯。
- 更难：历史路径使用需迁移；须纳入配置契约（ADR-004）与 Repository 校验（ADR-003）。

---

# ADR-012：跨 seam 可观测性基线

## Status
Proposed

## Context
ADR-002/009 使 Runtime 与部分服务跨进程，ADR-007 引入插件黑盒，ADR-008 引入事件流。故障定位从"单进程调用栈"变为"跨进程事件流 + 插件黑盒"，可观测性须前置。

## Decision
从基线建立跨 seam 可观测性：
- 统一 trace-id 透传：QML 命令 → 应用服务 → 领域 → 事件 → 插件 / hy-* 服务；
- 结构化日志（含工程 ID、会话 ID、插件 ID 上下文）；
- 指标端点：Runtime 吞吐/延迟、Gateway 连接数、插件错误率、事件积压；
- 事件总线内置埋点（类型、生产者、消费者、延迟）。

## Consequences
- 更易：未来服务化/插件化后故障可定位；满足工业现场硬需求。
- 更难：分层边界需统一注入上下文，早期有少量样板；需约定日志/指标格式。
- 关联：ADR-002/007/008/009。
