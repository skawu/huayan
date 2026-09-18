# ADR-HY-016 产品侧 Agent 语义接口面（MCP）与只读边界

- 状态：**Proposed（设计阶段）**
- 关联：`#2772`（Programme）、`#2798`（本设计任务）、`#2789`（canary 配对腿 B）
- 决策来源：Human 裁决 **D2=A**（只做 P0 只读语义面，排在 V4.0 Freeze 之后）
- 影响面：`src/protocols`（薄适配器落点）、`src/contracts`（复用鉴权/动作语义）、领域服务（Tag/History/Monitor/Project）
- 不在本 ADR 范围：任何产品源码改动（本 ADR 仅设计；实施须在 V4.0 Freeze 之后独立开任务）

## 1. 背景与问题

Huayan 目前的对外能力面**只有设备侧协议适配**（Modbus / MQTT / OPC UA）。产品内部已经沉淀了真正有辨识度的资产——**结构化工业语义与现场状态**：canonical `ProjectDocument` 工程模型、`TagService` 标签语义、History 存储、告警、Runtime 绑定与运行态、IEC 61499 控制扩展边界。

同时，外部 Agent（LLM 驱动的工程/运维助手）正在成为软件的主要"消费者"之一，其事实标准工具接口为 **MCP（Model Context Protocol）**。

**若产品不提供语义层接口，Agent 会绕过产品直接对接 OPC UA/Modbus**：产品被降级为"显示器"，而语义、约束与审计能力全部旁落。因此需要在本产品内定义一个**受控的、离线的、可审计的**Agent 语义接口面。

机械取证（现状）：
- 产品**无任何通用服务接口**：全树无 `QHttpServer` / `QWebSocket` / `QLocalServer` / gRPC 使用；无 MCP 相关实现。
- **但 seam 已就位**：`src/contracts/`（`iactionexecutor` / `iauthservice` / `ibindingengine`）、`src/protocols/`（仅 `CMakeLists.txt` / `README.md` / `Module.h`，**刻意预留的协议入口**）、`ProjectDocument`、`TagService`、`hy-service-storage-history`、`hy-service-runtime-monitor`、`IEC61499RuntimeManager`。

## 2. 决策

**我们将在产品侧提供一个 MCP 服务端，且 P0 阶段严格只读。** 它是对既有 canonical seam 的**薄适配器**，不是新内核、不是新数据面、不替代设备协议栈。

### 2.1 传输与部署
- 支持 **stdio** 与本机 socket（命名管道 / UDS / loopback），**禁止强制云依赖**：现场隔离网/离线部署必须可用。
- **不得进入控制回路**：本接口是带外的工程与可观测面，不承担实时/确定性职责。

### 2.2 P0 工具（只读，机器可读 schema）
| 工具 | 语义 | 数据来源 |
|---|---|---|
| `list_projects` | 列出可访问工程（含路径/版本/最近修改） | 工程仓库 seam |
| `get_project_model` | 取 canonical 工程模型（结构摘要或指定子树） | `ProjectDocument` |
| `read_tag_values` | 读取标签当前值/质量码/时标（按白名单与限速） | `TagService` / 运行时绑定 |
| `query_history` | 按时间窗/标签查询历史（有界返回、分页） | `hy-service-storage-history` |
| `list_alarms` | 列出告警/事件（含状态与确认位，只读） | 告警服务 |
| `get_runtime_status` | 运行态摘要（工程加载、连接、健康度） | `hy-service-runtime-monitor` |
每个工具都必须声明：**只读、无副作用、幂等**、失败语义（权限不足 / 未连接 / 超时 / 有界拒绝）、返回体上限与限速策略。

### 2.3 权限与审计
- 复用 `iauthservice`：调用者必须是有身份的本地主体；**默认最小权限**，按工程/标签白名单授权。
- 每次工具调用**留审计**（主体、工具、参数摘要、结果状态、耗时），审计不得可被 Agent 关闭。
- 返回数据同样受工程级访问控制约束（不得越权读取未授权工程的标签/历史）。

### 2.4 阶段划分（含明确门禁）
- **P0｜只读语义面**（本 ADR 设计对象）：如上工具集。**无任何写路径**。
- **P1｜工程提案面（离线）**：Agent **提出**工程修改（Tag/绑定/HMI 元素）并产出 **diff/patch 制品**；由工程师在 Designer 复核后应用。复用 `ProjectDocument` 原子提交与 `iactionexecutor`。**Agent 提议、人应用。**
- **P2｜逐站点受控写入（opt-in）**：同批工具加策略层：白名单、批准令牌、dry-run、审计、时间窗；**需逐站点安全评审**。**安全联锁类写入永久排除。**

## 3. 非目标（Non-goals）
- 控制回路写入、安全 PLC 逻辑、联锁旁路；
- 云依赖或强制联网能力；
- 替代/包裹 OPC UA、Modbus、MQTT 适配器；
- 在本 ADR 阶段改动任何产品源码；
- 让 Agent 获得任何**绕过工程与变更管理**的写权限。

## 4. 威胁模型（P0 摘要）
| 威胁 | 缓解 |
|---|---|
| 未授权本地进程调用 | 身份鉴权（`iauthservice`）+ 本机主体校验 |
| Agent 越权读取敏感工程 | 工程/标签白名单 + 返回体裁剪 |
| 提示注入导致越权动作 | **P0 无写路径**；P1 产物是 diff 制品，须人工应用；P2 需批准令牌 |
| 资源耗尽（大查询/高频） | 有界返回、分页、限速、超时 |
| 数据外泄 | 本机传输为默认；无云强制；审计留痕 |
| 与 OT 安全策略冲突 | 不进控制环；不触碰现场写路径 |

## 5. 与既有 ADR 的关系
- **ADR-HY-008（ProjectDocument 持久化契约）**：`get_project_model` / P1 提案面**必须**走 canonical 文档与原子提交语义，不得旁路。
- **ADR-HY-013（架构内核定义与边界）**：适配器只允许落在既定边界内（`src/protocols` 或新建 service），不得侵入内核。
- **ADR-HY-014（能力引擎体系与准入标准）**：本接口若作为能力对外呈现，须按该 ADR 的准入标准登记。
- **ADR-HY-015（统一身份版本与迁移兼容机制）**：工具 schema 与接口版本必须纳入统一身份/版本机制，具备兼容与迁移策略。

## 6. 后果与成本
- **收益**：产品成为 Agent 的**权威语义与状态来源**，而非被绕过的显示层；工程/运维可自动化但**不失审计与授权**。
- **成本**：对外契约一旦发布即需**版本化工具 schema、兼容策略、文档与支持成本**；需要新增安全评审流程（尤其 P2）。
- **约束**：接口能力必须可被审计、可被站点策略关闭；任何阶段都不得成为控制路径的一部分。

## 7. 待决问题（Open questions）
1. 落点选择：`src/protocols` 扩展 vs 新建 `hy-service-agent-gateway`（取决于 ADR-HY-013/014 的边界与准入判定）。
2. 工具 schema 的版本载体（与 ADR-HY-015 的版本机制如何绑定）。
3. P0 是否包含"写入型只读动作"（如导出/生成报告）——倾向**否**。
4. 多站点/多工程的授权模型细化（站点级策略下发）。

## 8. 时序
**本 ADR 为设计制品，不启动产品源码。** P0 实施须在 **V4.0 Freeze 之后**独立立项；在此之前仅允许文档/设计演进。
