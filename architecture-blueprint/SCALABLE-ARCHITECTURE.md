# Huayan 可扩展系统架构蓝图（v0.2 — 已结合前任架构师交接修订）

> 文档性质：基线提案 / 待 Owner Gate 裁决
> 作者：新任软件架构师（AI）
> 输入基线：`docs/architecture/technical-architecture.md`、`docs/05-ai-project-os/standard-cpp-backend-architecture.md`、`docs/05-ai-project-os/huayan-implementation-profile.md`、`AGENTS.md`、前任架构师交接回复（2026-07-21）
> 配套文件：`ADR-INDEX.md`（决策索引，本版核心产物）、`ADRS.md`（12 条 ADR 正文）、`HANDOFF-PROMPT.md`（交接提示词原文）
> v0.2 变更：采纳前任建议——**先显性化已共识决策（A 组 ADR），再谈新架构**；Runtime 明确为边缘侧独立硬 seam；CQRS 改为范围克制；整体反对"提前分布式拆分"。

---

## 1. 问题与目标

**背景。** Huayan 是**模型驱动工业应用平台**，SCADA/HMI 只是运行展示形态之一。当前已有分层骨架（`apps/*`、`src/{foundation,domain,application,runtime,gateways,storage,protocols,infrastructure}`、`services/hy-*`、`schemas/*`、`deploy/*`）。技术架构文档明确："所有现有代码尚未进入最终分层"。

**目标。** 在红线约束下，给出：
1. 明确的**限界上下文（Bounded Context）**划分；
2. 可随业务与团队**扩展而不重写**的架构形态；
3. 模型驱动平台应有的**扩展杠杆**（协议/数据源/可视化插件化）；
4. 带**退出标准**的长期演进路线。

**本版最重要的方法论修正（来自前任交接）。** 不要继续拆架构；先把开发中已形成的隐性共识**显性化为正式 ADR**（见 `ADR-INDEX.md` 的 A 组）。新架构讨论一律先对照索引，避免重复发明。

**红线（不可漂移）。** Runtime First（最高优先级）｜ProjectDocument 事实源｜禁止 QML 直连协议｜标准 C++ 一等主线、不得降格为胶水层｜禁止 Web/React/Vue/Electron 替代 Designer/Runtime｜受控第三方依赖、禁 GPL-only/Commercial-only｜不得删日志/测试/断言掩盖失败｜配置契约 `config/default.json` + `print-config` 全字段｜Repository `validateId()` 防路径逃逸｜数据目录统一 `/userdata/huayan`。

---

## 2. 现状评估：强项与缺口

### 强项（务必保留，已共识）
- **DDD + Clean 分层**（ADR-001）：Domain 不依赖基础设施，Application 仅依赖 Domain，Repository 接口化。
- **服务独立 Skeleton 规范**（ADR-005）：每个 `hy-*` 含 CMakeLists/config/main/Repository/Service/tests，支持 `--health-check` / `--print-config`。
- **配置契约**（ADR-004）：`config/default.json` 唯一，print-config 全字段。
- **Repository 规范**（ADR-003）：`validateId()` 防 `..`/绝对路径，禁跨服务私存。
- **数据目录统一**（ADR-011）：`/userdata/huayan`。
- 已预留进程 seam 与版本化 `schemas/*` 契约。

### 缺口（面向"大型可扩展系统"）
| 维度 | 现状 | 扩展风险 |
|---|---|---|
| 限界上下文 | 有分层无显式 BC 映射 | 跨模块隐式大泥球 |
| 隐性决策显性化 | **大量共识停于聊天/PR，未成 ADR**（前任指为第一优先项） | 多人协作与演进缺地基 |
| 跨模块解耦 | 多为直接依赖 | 变更涟漪，难独立演进 |
| 插件/扩展子系统 | 协议/数据源各自接入，无统一契约 | 模型驱动核心杠杆缺失 |
| 读写模型 | 工程写与遥测读共用路径 | 高频读拖慢写（但按 ADR-010 **不全局 CQRS**） |
| 可观测性 | 局部日志 | 跨 seam/插件故障定位难 |
| 部署拓扑 | Runtime 边缘独立，其余未定 | 边缘与中心边界模糊 |

---

## 3. 限界上下文映射（Domain Discovery）

每个 BC 以 `schemas/*` 契约为对外边界，内部实现落对应 `src/*` 层。

| 限界上下文 | 核心职责 | 主要聚合 | 上游/下游 |
|---|---|---|---|
| **Project Engineering** | 工程模型：Tag/Device/Variable/Binding/Screen；ProjectDocument 事实源 | Project, Tag, Device, Binding | 上游：Designer；下游：Runtime、Gateway、Alarm |
| **Runtime Execution** ⚡ | 运行时生命周期、调度、数据链路、动作/脚本/规则执行、状态 | RuntimeSession, TaskGraph, BindingRuntime | **边缘侧独立硬 seam（ADR-002/009）**；下游依赖 Gateway、Alarm、Storage |
| **Gateway & Protocol** | 协议适配、数据源接入、Tag I/O、消息桥接 | ProtocolAdapter, DataSourceNode, Point | 上游：Runtime；下游：外部设备/系统 |
| **Alarm & Event** | 告警规则、状态机、确认、通知 | AlarmRule, AlarmState, Ack | 上游：Runtime/Gateway；下游：Notification |
| **Historian & Storage** | 时序存储、保留策略、历史查询 | TimeSeries, RetentionPolicy, Query | 上游：Runtime/Gateway/Alarm；下游：HMI 读模型 |
| **Identity & Authorization** | 用户、角色、权限、审计 | User, Role, Permission, AuditLog | 被所有 BC 依赖（conformist） |
| **Visualization & Designer** | QML 界面、屏幕、组件、交互状态 | Screen, Widget, ViewModel | 上游：Project/Runtime（只读稳定模型，ACL） |
| **Platform Core** | foundation、插件宿主、事件总线、配置、日志、调度 | PluginHost, EventBus, Config, Logger | 被所有 BC 依赖 |

⚡ **Runtime 特殊定位**：它不是与其他 BC 同进程的"模块"，而是**边缘侧独立进程硬 seam**——这是 ADR-002 的最高优先级方向，也是 ADR-009 的"首个硬 seam"。Runtime 内部仍可是模块化单体，但**不得被 Designer/治理/部署逻辑污染**。

**上下文映射（DDD）**：`Identity`/`Platform Core` 为 conformist 通用子域；`Visualization` 对 `Runtime`/`Project` 用 Open Host Service + 反腐败层（QML 只消费 ViewModel/Facade）；`Runtime` 对 `Gateway`/`Historian` 用 Published Language（`schemas/*`）。

---

## 4. 目标架构：共享核心 + 服务就绪骨架 + Runtime 硬 seam

### 4.1 核心决策（一句话）
**业务逻辑沉淀于 `src/*` 共享核心，不以进程切碎；每个 BC 以独立可部署 `hy-*` skeleton 存在，但是部署选择而非重写；Runtime 作为首个硬 seam 默认即边缘独立进程。**

### 4.2 与"服务独立"的 reconcilation（重要，避免误读）
前任交接说"每个微服务必须独立""多进程倾向服务独立、Runtime 单独"，**但这不等于"现在就把系统拆成分布式微服务"**。精确含义：
- **结构独立**：每个 `hy-*` 是独立可构建/可运行/可 health/可 print-config 的 skeleton（ADR-005）——这是 seam 的工程落点；
- **部署可选**：是否真把某 BC 跑成独立进程，是按需决策（出现独立扩缩/隔离需求才做），**业务代码不感知运行形态**；
- **Runtime 例外**：始终独立（边缘侧），因为它被显式否决做成超级微服务、又必须边缘独立（ADR-002）；
- **反对提前分布式**：边界未稳时把内部接口固化成网络契约，代价高且难回退（ADR-009 可逆性护栏）。

我们付出的代价：单体/共享核心内无法独立扩缩；有状态 Runtime 按工程分片而非简单水平扩展。这正是"按需"才付的代价。

### 4.3 C4 容器级视图（目标态）

```text
┌──────────────────────────────────────────────────────────────────────┐
│                         Huayan Platform                              │
│                                                                        │
│  ┌─────────────┐   ┌─────────── 共享核心 (src/*, 可单进程运行) ─┐ │
│  │ apps/*      │   │  Project BC │ Gateway&Proto BC │ Alarm BC   │ │
│  │ Qt/QML      │──▶│  Historian │ Identity │ Platform Core        │ │
│  │ Designer/   │   │  (EventBus 内部解耦 · PluginHost · Config)   │ │
│  │ Runtime UI  │   └─────┬──────────────┬────────────────────────┘ │
│  └─────────────┘         │ 服务就绪 seam │ 独立可部署 hy-*（按需）   │
│                            │              │                            │
│   ⚡ Runtime（边缘侧独立硬 seam，始终独立进程）                       │
│      hy-runtime-service ── 工程分片 · 边缘低延迟                     │
│                                                                            │
│   hy-gateway-service ┐  hy-storage-service ┐  hy-project-service ┐  │
│   (按需进程化)        │  (按需进程化)         │  (按需进程化)        │
└──────────────────────────┬──────────────────┬───────────────────────┘
                           ▼                  ▼
                     外部设备/PLC/协议    时序库/对象存储/中心服务
```

### 4.4 四大扩展杠杆（ADR 编号见索引）
1. **插件子系统（ADR-007）**：`schemas/plugin` 稳定 ABI/Plugin/Factory 契约，协议/数据源/可视化组件受控插件化（非脚本热加载）。核心扩展杠杆。
2. **领域事件总线（ADR-008）**：轻量 Domain/Application Event，BC 间解耦；**不一开始上 Kafka/RabbitMQ/NATS**。
3. **服务就绪骨架 + Runtime 硬 seam（ADR-005/009）**：结构独立、部署按需；Runtime 始终边缘独立。
4. **CQRS-lite 范围克制（ADR-010）**：**仅**高查询压力服务（Historian 读、HMI 高频查）做读写分离，不全局。

---

## 5. 质量属性分析

| 属性 | 策略 | 关键机制 |
|---|---|---|
| **可扩展性** | 无状态 BC 水平扩；Runtime 按工程分片（有状态、边缘） | 服务 seam + 分片键；插件热加载不重启核心 |
| **可靠性** | Runtime First 降级而非崩溃；外部依赖失败隔离 | 熔断、重试、协议边界对象、Runtime 错误传播到 C++ 边界 |
| **可维护性** | 强制单向依赖；BC 内聚；插件契约稳定 | 分层门禁（CI）、契约测试、Skeleton 规范 |
| **可观测性** | 跨 seam 统一追踪/指标/日志 | 事件总线埋点、trace-id 透传、结构化日志、指标端点（ADR-012） |
| **可演进性** | 可逆决策优先；契约版本化；隐性决策显性化 | ADR Index + Owner Gate + schema 兼容策略 |

---

## 6. ADR 摘要（详见 `ADR-INDEX.md` 与 `ADRS.md`）

> v0.1 的 5 条 ADR 已并入/重编号为 ADR-007~012，本版以 `ADR-INDEX.md` 为权威索引。

**A 组 · 已共识待正式化（Accepted，Formalization 经 Owner Gate）：**
- ADR-001 DDD + Clean 分层｜ADR-002 Runtime First（边缘独立，不做超级微服务）
- ADR-003 Repository 规范（validateId / 防逃逸 / 不跨服务私存）
- ADR-004 配置契约（config/default.json + print-config 全字段）
- ADR-005 Service Skeleton 规范｜ADR-006 Protocol Adapter 规范｜ADR-011 数据目录统一

**B 组 · 提案（Proposed，待裁决）：**
- ADR-007 Runtime 插件机制（ABI/Plugin/Factory）｜ADR-008 领域事件总线（轻量）
- ADR-009 模块化单体 + 服务就绪 seam（Runtime 首个硬 seam）
- ADR-010 CQRS-lite 范围克制（仅高查询压力）｜ADR-012 跨 seam 可观测性基线

---

## 7. 长期演进路线（分阶段 + 退出标准）

> 每阶段以"可验证退出标准"为闸门，非时间表驱动。阶段内可并行 Atomic Task。

### Phase 0 — 决策显性化 + 边界固化（当前起点）
**0.0 先把 A 组已共识决策经 Owner Gate 正式化**（`ADR-INDEX.md` → canonical 文档回写）。这是前任指出的第一优先项，也是后续协作地基。
- 将 `src/common`、`src/model`、`src/tags`、`src/binding`、`src/platform`、`src/adapters`、`src/messaging`、`src/iec61499`、`src/storage/rustfs` 等历史兼容模块逐一定位到目标层（保持行为）：common 拆到 domain/application/infrastructure 且不再扩大；IEC61499 → `runtime/iec61499`；协议 → `protocols/{mqtt,opcua,modbus,s7,iec104}`；RustFS → `storage/rustfs` 作为 Infrastructure Adapter。
- CI 增加**依赖方向门禁**（禁止反向依赖）。
- **退出标准**：A 组 ADR 经 Owner Gate 落库；无 Qt 依赖残留于 foundation/domain/application；CI 门禁全绿；兼容模块均有目标层 Issue。

### Phase 1 — 解耦与扩展杠杆（事件总线 + 插件 v1）
- 落地轻量领域事件总线（ADR-008），事件有 schema + 拥有者。
- 落地插件子系统 v1：`schemas/plugin` ABI/Plugin/Factory 契约 + Platform Core 插件宿主（ADR-007）；优先将 1–2 个协议适配为插件验证契约。
- **退出标准**：≥2 个协议以插件形态加载；BC 间新增调用默认走事件；插件生命周期有测试覆盖。

### Phase 2 — 读写分离与服务化试点（CQRS-lite + 首个按需进程化）
- 仅 Historian 读 / HMI 高频查切到投影读模型（ADR-010，范围克制）。
- 将 `hy-gateway-service` 或 `hy-storage-service` 之一按契约提升为独立进程试点（ADR-009 seam）。
- 跨进程可观测性基线落地（ADR-012）。
- **退出标准**：试点读路径与写入解耦；试点服务可独立部署/回退；跨进程 trace 贯通。

### Phase 3 — 部署拓扑与联邦（边缘 + 中心）
- 定义边缘（单机 Runtime，低延迟，ADR-002）与中心（Historian 聚合、Gateway 汇聚）形态。
- 多 Runtime 实例按工程分片；中心服务聚合与联邦查询。
- **退出标准**：同一工程管理边缘 Runtime + 中心 Historian 的部署模板；故障隔离验证。

### Phase 4 — 生态与平台化（第三方扩展市场 + 模型注册）
- 插件契约对外开放（受控审核、许可证合规、SBOM）。
- 工程模型/组件版本注册与复用。
- **退出标准**：第三方协议/数据源插件经审核上架；模型注册有版本与兼容性策略。

> **反向约束**：Phase 2/3/4 的"服务化/分布式"只有在 Phase 0/1 的契约与 seam 稳固后才启动——这是 ADR-009 的可逆性护栏，也是前任"反对提前分布式"的落地。

---

## 8. 交接问题闭环（前任回复已覆盖）

前任交接回复已实质回答 v0.1 §8 的开放问题，结论已并入上文与 ADR：
- 已落定决策（§1.1 A–F）、隐性决策（Runtime First、Skeleton 流程）→ 已显性化为 A 组 ADR。
- 技术债与目标层倾向（§2）→ 并入 Phase 0 归位清单。
- 悬而未决倾向（§3 事件总线/插件/CQRS/多进程）→ 收敛为 B 组 ADR-007/008/010/009。
- 长期规划与被否决项（§4）→ Runtime 边缘独立、否决 Runtime 超级微服务，已入 ADR-002/009。
- 红线不可协商 vs 过渡性（§5）→ 已列 §1 红线与 ADR 备注。
- 最大风险（§6）→ ① Runtime 真实业务待启动；② 历史目录未迁移（双体系风险）；③ 协议层未统一。这三条直接驱动 Phase 0/1 优先级。

**仍残留的不确定性（标注"不确定"，不臆测）：**
1. canonical 文档（`technical-architecture.md` 等）**最终 main 内容未经前任确认**，本蓝图不替代其核签。
2. ADR-006/007/008 在前任交接中标注为"倾向"，需 Owner Gate 从倾向提升为决策。
3. 事件总线、插件机制的选型细节（ABI 形态、沙箱策略）尚未定稿，见对应 ADR 的 Open 小节。

---

## 9. 风险与治理

- **提前服务化的诱惑**：任何"先拆微服务"诉求须回到 ADR-009 的可逆性论证与前任"反对提前分布式"的明示。
- **Runtime 被污染**：Phase 0 任何改动不得降低 Runtime 独立可验证性（ADR-002 最高优先级）。
- **插件契约过早固化**：`schemas/plugin` v1 须预留扩展字段与版本协商，避免早期 ABI 锁死。
- **事件总线变隐式耦合**：事件须有 schema 与拥有者，禁止匿名广播。
- **隐性知识流失**：新服务固定流程 Skeleton→Repository→Config→Health→PrintConfig→Tests→业务（ADR-005）；Repository 首件事 `validateId()`；Config 与 print-config 须一致——这些前任踩过的坑，须写入 onboarding 而非仅留存在聊天。
- 所有架构变更经 Owner Gate 裁决，回写 canonical 文档与 PR；不得删除日志/测试/断言掩盖失败。
