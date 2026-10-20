---
doc_id: ADR-HY-016
title: 产品侧 Agent 语义接口面与只读边界
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: target
document_revision: "0.2"
product_baseline: all
owner: architecture-owner
reviewers:
  - product-owner
  - security-compliance-owner
  - operations-owner
  - qa-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-09-18
review_due: 2027-03-18
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#2798"
  - "#2800"
  - "#1586"
  - "#1587"
  - "#1820"
  - "#1821"
  - "#2115"
  - "#2116"
  - "#2117"
  - "#2118"
  - "ADR-HY-007"
  - "ADR-HY-008"
  - "ADR-HY-013"
  - "ADR-HY-014"
  - "ADR-HY-015"
generated_from: null
---

# ADR-HY-016：产品侧 Agent 语义接口面与只读边界

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-016 | 0.2 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | 2026-09-18 |
<!-- DOC-CONTROL:END -->

## 目的

为 Huayan 定义面向外部大模型/Agent 的产品侧语义接口边界，使 Agent 通过 Huayan 的工程、模型、运行与审计事实取得受控上下文，而不是绕过平台直接把 OPC UA、Modbus、MQTT、CAN 等设备协议当作产品语义接口。

本 ADR 冻结 **P0 只读语义面**。其目标是“让 Agent 看懂 Huayan”，不是“让 Agent 接管现场控制”。Human 对 #2798 的现阶段裁决为 D2=A：只做 P0 只读面设计；P1/P2 仅保留未来候选方向，未获当前产品实施批准。

## 适用范围

适用于未来 Huayan 智能辅助能力向外部 Agent 暴露的 MCP（Model Context Protocol）语义工具、鉴权、审计、部署和版本边界，以及其与 ProjectDocument、Tag、History、Alarm、Runtime Monitor 等既有事实 Owner 的映射。

产品实现不属于当前 V0.0.0.0 源码范围。实施时序必须服从产品版本与 DDG/IRG：

- **V0.8.10.0 / #1586**：承接工程/设计上下文侧能力，首先覆盖 `list_projects`、`get_project_model`，并建立共享 P0 MCP contract/adapter seam；
- **V0.8.11.0 / #1587**：在同一 contract/adapter seam 上承接运行诊断上下文读取，覆盖 `read_tag_values`、`query_history`、`list_alarms`、`get_runtime_status`；
- 上述映射只把 MCP 定位为既有冻结能力的实现/集成机制，**不新增 Functional Revision、不改写 #1586/#1587 七字段、不把 V0.8.11 运行诊断提前到 V0.8.10**。

## 目标读者

产品负责人、架构与软件设计负责人、安全/质量/发布负责人、部署运维负责人、Designer/Runtime/服务开发人员，以及未来负责 AI/Agent 集成的实施人员。

## 状态

本 ADR 当前为 **in-review**。ADR-HY-016 编号已在 ADR 注册表保留；只有完成文档/架构/安全审查并经项目负责人批准后，才可转为 effective。当前文档不得被解释为已实施的产品能力。

## 背景与问题

Huayan 是模型驱动的工业应用平台。产品内部已经存在比设备协议更高层的结构化事实与语义：canonical ProjectDocument、模型/资产、Tag、History、Alarm、Runtime 状态与审计边界。

外部 Agent 若只能自行连接现场 OPC UA/Modbus/MQTT/CAN，将导致三个问题：

1. Agent 绕过 Huayan 的模型、权限、版本与事实 Owner，产品被降级为显示/转发层；
2. 同一工业对象在 Agent 与 Huayan 中出现两套语义和权限解释；
3. 现场写入、诊断和审计边界容易被大模型工具调用绕开。

因此产品需要一个受控的 Agent 语义接口面，并以 P0 无副作用只读为第一阶段。

当前机器事实表明 Huayan 尚无 MCP 产品实现；`src/protocols` 已作为协议抽象/入口层存在，工程、运行、历史、监测等事实由既有模块/服务拥有。ADR-HY-007 当前批准部署单元集合保持不变。

## 决策

### 1. P0 是只读 Agent 语义面，不是控制面

Huayan 将提供 MCP 兼容的产品语义工具接口。P0 工具必须同时满足：

- read-only；
- no-side-effect；
- idempotent；
- default-deny authorization；
- bounded response / pagination / rate limit / timeout；
- mandatory audit；
- 不进入硬实时或安全控制回路。

P0 **禁止任何写文件、导出、生成报告、修改工程、确认告警、执行动作、写 Tag、写 Runtime 状态或设备控制**。若 Agent 需要形成报告，可在调用方基于只读返回自行生成；Huayan P0 MCP 不提供带持久化副作用的“只读动作”。

### 2. P0 工具集合

| 工具 | 语义 | 事实来源 | 首个产品归属 |
|---|---|---|---|
| `list_projects` | 列出调用者有权看到的工程及最小版本/状态摘要 | 工程仓库/Project service seam | V0.8.10 |
| `get_project_model` | 读取 canonical ProjectDocument 的结构摘要或有界子树 | ProjectDocument canonical seam | V0.8.10 |
| `read_tag_values` | 读取当前 Tag 值、质量与时间戳 | Tag/Runtime binding seam | V0.8.11 |
| `query_history` | 按有界时间窗与 Tag 查询历史，分页返回 | History fact owner | V0.8.11 |
| `list_alarms` | 读取告警/事件及状态投影，不执行确认/处置 | Alarm/Event fact owner | V0.8.11 |
| `get_runtime_status` | 读取 Runtime 加载、连接、健康等运行摘要 | Runtime monitor fact owner | V0.8.11 |

工具只投影既有事实，不取得这些事实的所有权。

### 3. 架构落点：薄协议适配，不新增第 14 个部署单元

P0 logical contract/adapter 落在既有协议边界，目标代码位置为 `src/protocols/mcp` 或由实施 DDG 在 `src/protocols` 内确定的等价子结构。

**P0 不新增 `hy-service-agent-gateway`，不新增新的架构内核、事实域或部署单元。** 原因：

- ADR-HY-007 已冻结当前部署单元集合；
- ADR-HY-013 明确内核与服务/部署单元不是同义关系；
- ADR-HY-014 明确智能辅助引擎不是新的事实 Owner，也不能因“能力引擎”自动变成微服务。

实际宿主由对应版本 DDG 在既有 Designer/engineering/runtime/service 边界中选择：工程工具由能够合法访问工程事实的现有宿主暴露，运行工具由能够合法访问 Runtime/History/Alarm 事实的现有宿主暴露。**不得为了得到“一个统一 MCP 进程”制造跨事实域聚合内核。**

若未来量化证据证明必须引入独立 `hy-service-agent-gateway`，必须单独通过 ADR-HY-007 部署单元变更、所有权、安全和发布 Gate；本 ADR 不预批准该变更。

### 4. 传输

P0 必须支持不依赖公网/云的本地调用：

- stdio；
- 本机 IPC（Windows named pipe / Unix domain socket / 等价本机受控机制）；
- loopback-only transport 只有在实施设计证明身份、端口暴露与本机边界等价时才允许。

默认不得监听外部网卡，不把云连接作为 MCP 工作前提。跨主机/跨站 MCP 传输不属于 P0。

### 5. 身份、授权与审计

P0 复用 Huayan 已有身份/授权事实，不创建 MCP 私有账号体系：

- 调用者必须解析为有身份的本地主体；
- 默认拒绝，按调用者既有工程/运行资源权限裁剪可见范围；
- 工具参数中的 project/tag/runtime 标识只是资源定位，不得扩大权限；
- 每次调用记录主体、工具、资源范围摘要、结果分类、耗时和必要的安全审计关联；
- Agent 不得关闭审计；
- 审计不得记录超出需要的敏感值/完整大载荷。

P0 不新增“站点策略下发”事实。未来 V1.3 多站点能力形成后，跨站资源作用域必须消费其正式站点/运行域/责任事实，而不是由 MCP 自建第二套站点模型。

### 6. 工具契约与版本

MCP tool contract 是独立的公开接口版本轴，必须遵守 ADR-HY-015：

- 不等同 Huayan Product Version；
- 不等同 ProjectDocument schemaVersion；
- 不等同 RuntimePackage version；
- 每次发布绑定 exact contract version，不允许隐式 `latest/current` 成为可复现性 Authority；
- 兼容/弃用政策在 V1.0.4.0 的公开契约治理中统一收口；
- 当前 `0.2` ADR 中的 JSON 仅为 **NON-CANONICAL DESIGN DRAFT**，不能作为 `schemas/**` 的已发布机器事实。

正式实现时再把经 DDG/IRG 批准的工具契约落到 canonical machine source，并建立兼容测试。当前设计 PR 不在 `schemas/**` 提前制造实现事实。

### 7. P0 工具契约草案（机器可读设计输入）

以下 JSON 是实施任务输入。它具有机器可解析结构，但生命周期为 `design-draft`，不是发布 API：

```json
{
  "schema": "huayan.mcp-tool-contract/design-draft-v1",
  "lifecycle": "design-draft",
  "canonical": false,
  "sideEffectsAllowed": false,
  "transport": ["stdio", "local-ipc"],
  "tools": {
    "list_projects": {
      "readOnly": true,
      "idempotent": true,
      "input": {"type": "object", "additionalProperties": false},
      "output": {"type": "object", "required": ["projects"], "properties": {"projects": {"type": "array"}}}
    },
    "get_project_model": {
      "readOnly": true,
      "idempotent": true,
      "input": {"type": "object", "required": ["projectId"], "properties": {"projectId": {"type": "string"}, "selector": {"type": "string"}}, "additionalProperties": false},
      "output": {"type": "object", "required": ["projectId", "model"], "properties": {"projectId": {"type": "string"}, "model": {"type": "object"}}}
    },
    "read_tag_values": {
      "readOnly": true,
      "idempotent": true,
      "input": {"type": "object", "required": ["tagIds"], "properties": {"tagIds": {"type": "array", "items": {"type": "string"}, "maxItems": 256}}, "additionalProperties": false},
      "output": {"type": "object", "required": ["values"], "properties": {"values": {"type": "array"}}}
    },
    "query_history": {
      "readOnly": true,
      "idempotent": true,
      "input": {"type": "object", "required": ["tagIds", "from", "to"], "properties": {"tagIds": {"type": "array", "items": {"type": "string"}, "maxItems": 64}, "from": {"type": "string"}, "to": {"type": "string"}, "cursor": {"type": "string"}, "limit": {"type": "integer", "minimum": 1, "maximum": 1000}}, "additionalProperties": false},
      "output": {"type": "object", "required": ["samples"], "properties": {"samples": {"type": "array"}, "nextCursor": {"type": ["string", "null"]}}}
    },
    "list_alarms": {
      "readOnly": true,
      "idempotent": true,
      "input": {"type": "object", "properties": {"runtimeId": {"type": "string"}, "state": {"type": "string"}, "cursor": {"type": "string"}, "limit": {"type": "integer", "minimum": 1, "maximum": 500}}, "additionalProperties": false},
      "output": {"type": "object", "required": ["alarms"], "properties": {"alarms": {"type": "array"}, "nextCursor": {"type": ["string", "null"]}}}
    },
    "get_runtime_status": {
      "readOnly": true,
      "idempotent": true,
      "input": {"type": "object", "required": ["runtimeId"], "properties": {"runtimeId": {"type": "string"}}, "additionalProperties": false},
      "output": {"type": "object", "required": ["runtimeId", "status"], "properties": {"runtimeId": {"type": "string"}, "status": {"type": "object"}}}
    }
  },
  "commonErrors": [
    "UNAUTHORIZED",
    "FORBIDDEN",
    "NOT_FOUND",
    "NOT_CONNECTED",
    "INVALID_ARGUMENT",
    "BOUNDED_QUERY_REJECTED",
    "RATE_LIMITED",
    "TIMEOUT",
    "UNAVAILABLE"
  ]
}
```

实现 DDG 必须把上述草案进一步冻结为具体字段类型、时间格式、质量码、alarm/runtime 状态枚举、分页一致性、最大返回字节数和审计关联 ID；这些细节不能由编码 Agent 临场决定。

### 8. P1/P2 仅为未来候选，不构成当前批准

为避免未来把 P0 设计误读成写入授权，阶段语义明确如下：

- **P0（当前已批准方向）**：只读语义工具，无副作用。
- **P1 Future Candidate / NOT APPROVED**：Agent 可以形成工程修改建议/diff，但只有经来源核验、确定性校验、权限检查和人工/受控确认后，才由正式工程命令/事务写入；候选本身不是工程事实。
- **P2 Future Candidate / NOT APPROVED**：若未来要做逐站点受控写入，必须另行产品版本、架构、安全、现场试验和 Human Gate；本 ADR 不授权实现。
- **永久排除**：安全联锁、SIS/安全 PLC 逻辑、绕过控制链的设备写入，以及让 LLM 直接成为硬实时控制器。

## 威胁模型

| 威胁 | P0 处理 |
|---|---|
| 未授权本地进程调用 | 既有身份解析 + default-deny 授权 |
| 越权读取工程/运行数据 | resource-scope 权限裁剪；参数不能扩大权限 |
| Prompt injection 诱导执行动作 | P0 不存在写/动作工具 |
| 大查询导致资源耗尽 | 有界时间窗、分页、最大数量、限速、超时 |
| 数据外泄 | 默认本机传输；无强制云；审计；最小返回 |
| MCP 绕过现场安全边界 | 不进入控制环，不暴露设备写操作 |
| MCP 自建第二事实源 | 所有工具只投影现有 canonical/runtime facts |
| 跨站越权 | P0 不提供跨站聚合；未来消费正式运行域授权事实 |

## 与既有 ADR/产品版本的关系

- **ADR-HY-007**：P0 不新增部署单元；若未来独立 Agent Gateway，需单独变更 Gate。
- **ADR-HY-008**：`get_project_model` 只读 canonical ProjectDocument；任何未来工程提案都不能旁路 ProjectDocument/Revision 事实链。
- **ADR-HY-013**：MCP adapter 不是第五类架构内核。
- **ADR-HY-014**：MCP 是智能辅助能力的接口投影，智能辅助引擎不是事实 Owner；原始 Candidate/Recommendation 不是正式工程/运行事实。
- **ADR-HY-015**：MCP tool contract 使用独立、显式、可兼容演进的版本轴；禁止隐式版本。
- **V0.8.10.0 #1586 / DDG #2115 / IRG #2116**：工程上下文与设计辅助侧 MCP 工具的产品归属和设计 Gate。
- **V0.8.11.0 #1587 / DDG #2117 / IRG #2118**：Runtime/History/Alarm/诊断上下文 MCP 工具的产品归属和设计 Gate。
- **V1.0.4.0**：公开契约兼容、弃用和支持政策统一治理 MCP tool contract 的长期演进。

## 后果与成本

### 正面结果

- 大模型/Agent 通过 Huayan 取得工业语义，而不是绕过 Huayan 直接理解裸协议点位；
- 工程与运行事实继续由原有事实 Owner 掌握；
- 离线/隔离网可用；
- 后续可在不更换 LLM 厂商的情况下保持稳定产品契约；
- P0 无写入面显著降低 OT 安全和 prompt-injection 风险。

### 成本

- 公开工具 contract 需要版本、兼容、文档和长期测试；
- 工程态与运行态工具可能由不同现有宿主提供，客户端需要通过统一 contract 发现，而不能假定一个中央进程；
- History/Alarm/Runtime 状态的字段级 contract 需要在 V0.8.11 DDG 中完成；
- 未来任何写能力都会引入显著高于 P0 的安全、审计、回退和现场认证成本。

## 约束与限制

1. 本 ADR 当前只冻结 P0 只读语义与其长期安全边界，不批准 P1/P2 产品实施。
2. 本 ADR 不新增产品版本或 Functional Revision；MCP P0 分别落入已冻结 V0.8.10/V0.8.11 能力。
3. 当前 JSON 是设计草案，不得冒充 canonical `schemas/**` machine fact。
4. 不新增 `hy-service-agent-gateway`、新内核或第 14 个部署单元。
5. 不把 MCP 当设备协议替代物；Modbus/OPC UA/MQTT/CAN/IEC61499 仍走各自正式 Adapter/控制边界。
6. 不把 LLM/Agent 输出视为 ProjectDocument、Release、Runtime 或设备状态 Authority。
7. P0 只允许受控本地传输；跨主机/跨站网络服务另行设计。
8. 产品源码实施须等待对应 V0.8.10/V0.8.11 DDG + IRG 通过；“V4.0 Freeze 后”只是工程调度条件，不替代产品版本 Gate。

## 相关文档与追踪

- #2798：本 ADR 设计任务
- #2800：本 ADR carrier
- #1586 / #1820 / #1821 / #2115 / #2116：V0.8.10 智能辅助引擎与设计辅助
- #1587 / #2117 / #2118：V0.8.11 智能运行诊断与建议闭环
- ADR-HY-007：服务能力、部署单元与成熟度目录
- ADR-HY-008：ProjectDocument 持久化契约与旧工程格式
- ADR-HY-013：Huayan 架构内核定义与边界
- ADR-HY-014：Huayan 能力引擎体系与准入标准
- ADR-HY-015：统一身份、版本与迁移兼容机制

## 演进方向（对标修正 2026-10-20，待评审）

在 #1020 产品战略对标中暴露一个漂移风险：若 P0 只读面长期不演进，Huayan 将把“AI 融合”这一相对 LongWallMind6.0（其 AI 仅作模糊承诺）最具超越性的杀手锏锁死在只读态。为此提出**面向评审的 P1 演进建议**；本增补**不改变 P0 已冻结决策，也不预批准任何实现**，仅供 `project-owner` 在 ADR 批准时一并裁定。

- **P1 建议方向 = Agent 辅助组合（Agent-assisted composition）**，替代 P1 原文含糊的“工程修改建议/diff”。具体：Agent 基于 `ProjectDocument` canonical 模型与既有**资产/构件库**自动拼装合法工程模型，产出 `Candidate/Recommendation`，必须经由：
  1. canonical 模型确定性校验（schema / 版本 / 约束，由 ADR-HY-008 与 Huayan 模型体系保证）；
  2. 既有权限与来源核验；
  3. **人工 / 受控确认**后，才由正式工程命令 / 事务写入（与 P1 原文一致）。
- 该方向直接对应对标平台的“无代码组态 / 1000+ 组件 / 拖拽搭建”，且因 Huayan 工程模型是**单一事实源 + 形式化可校验**，组合产物天然合法、无需二次校验——这是对手硬编码模块无法获得的特色。
- **永久排除项不变**：安全联锁、SIS / 安全 PLC、绕过控制链的设备写入、LLM 直控硬实时，以及任何把 LLM 输出当作 ProjectDocument / Release / Runtime / 设备状态 Authority 的行为。
- 本建议批准前仅作为 P1 候选，不进入产品源码；其落地依赖 #1020 canonical 迁移（G3 / G5 已落地）所提供的可组合 canonical 内核与资产/构件化能力。

> 关联：产品战略对标文档 `tools/architecture/产品战略对标-20261020.md`。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.1 | 2026-09-18 | 建立 MCP P0 只读语义面初稿 | 产品/架构负责人 | — |
| 0.2 | 2026-09-18 | 补正式文控；冻结 P0 无副作用、部署/版本/授权边界；映射 V0.8.10/V0.8.11；P1/P2 降为未批准候选；补机器可读工具契约草案 | 产品/架构/交付/质量/体验负责人 | 待项目负责人批准 |
| 0.3 | 2026-10-20 | 对标修正：新增“演进方向（Agent 辅助组合）”作为 P1 建议方向，纠正“AI 故事停在只读”的漂移；不改变 P0 冻结决策，仅作为待评审建议 | 架构负责人 | 待项目负责人批准 |
