# WBS 治理执行规则

适用于所有在 Huayan GitHub 中把 `Product Version / Technical Baseline` 分解为工作包的 Agent。本 Rule 定义 WBS 语义、边界判定、Issue 模板和 Review 模板的机器可验证基础；`wbs-planner` 与 `wbs-reviewer` 是该 Rule 的条件消费方，分别在 WBS planning / WBS review 语义下显式加载本 Rule。

> 权威执行依据：`AGENTS.md`、`.agents/registry.json`、当前 GitHub Issue/PR。本 Rule 只管理执行方式，不取代产品版本规划定版。

## 1. 层级与语义冻结

第一层工作项结构已冻结（V0.0 基线，128 项第一层工作项）：

```text
Product Stage
  └─ Product Version / Technical Baseline
      └─ Feature / Capability / Design Baseline / TD
          ├─ WBS Work Package
          │   └─ Atomic Task
          └─ Gate
              └─ Evidence / Pass / Block
```

必须明确：

- `Product Version ≠ WBS ≠ Atomic Task`；
- `WBS ≠ Gate`；
- **Sub-issue 表达层级**，**Work Type 表达工作语义**；
- Gate 可以是 TD 的直接 Sub-issue，但 `Work Type = Gate`，不是 WBS。

### Product Version

回答：

> 用户获得了什么新的、独立可验收的产品能力？

不得因为工作量大、技术复杂、要做 PoC、要写 ADR、要测试、要改很多文件而创建产品版本。Feature、WBS、开发任务、测试任务、PoC、文档任务、PR 批次均不得占用产品版本号。

### WBS Work Package

回答：

> 为实现 Parent，需要形成什么独立、可独立验收的工作成果？

合格 WBS 必须具有以下字段（详见 `WBS_ISSUE_TEMPLATE.md`）：

- `Parent`；
- `Authority`；
- `Existing Artifact Coverage`；
- `本工作包必须回答的关键问题`；
- `Scope`；
- `Out of Scope`；
- `Deliverable`；
- `Independent Acceptance`；
- `Downstream Consumer`；
- `Dependency`；
- `Boundary Classification`。

### Atomic Task

回答：

> 为完成一个 WBS，Agent 可以领取并通过一个清晰执行闭环完成什么工作？

文件修改、类实现、脚本修改、单项测试、具体 CMake 修改等通常属于 Task，而不是 WBS。Task 是 WBS 的下一层，本 Rule 只到 WBS，不拆 Task。

### Gate

回答：

> 前置工作产生的证据是否已经足以 Pass / Block？

Gate 的职责：

- 不负责重新实施前置工作；
- 不负责补设计；
- 不负责重新跑完整开发流程；
- 只负责收集、检查、验证、判定证据；
- 可以是 TD 的直接 Sub-issue；
- `Work Type = Gate`；
- 不是 WBS，不得放入 WBS 正例。

## 2. 四类边界判定

每个候选 WBS 都必须给出唯一结构分类，只能是以下之一：

```text
KEEP
MERGE_CANDIDATE
SPLIT_CANDIDATE
DEMOTE_TO_TASK_CANDIDATE
```

- `KEEP`：独立、可独立验收、无合并/拆分必要。
- `MERGE_CANDIDATE`：与相邻 WBS 合并后不失去独立目的。
- `SPLIT_CANDIDATE`：内部包含两个或更多独立验收目标。
- `DEMOTE_TO_TASK_CANDIDATE`：描述的是执行动作而非工作成果。

## 3. 四问 Gate

对每个候选 WBS 强制回答：

1. **能独立验收吗？** 不能，则优先判断是否应降为 Atomic Task。
2. **与相邻 WBS 合并后会失去独立目的吗？** 不会，则为 `MERGE_CANDIDATE`。
3. **内部是否包含两个或更多独立验收目标？** 是，则为 `SPLIT_CANDIDATE`。
4. **描述的是成果还是动作？** 如果只是执行动作，则为 `DEMOTE_TO_TASK_CANDIDATE`。

## 4. 已冻结案例

以下案例吸收自 V0.0 实际收敛裁决（#1460 / #1462），不得把 Issue 内容复制成新的事实源。

### KEEP：独立目的不能因局部交叉而误合并

`#1416 诊断包定义与收集封装` 与 `容量、滚动、保留与脱敏策略` 虽都涉及脱敏，但独立交付结果不同，保持两个 WBS。

治理原则：**局部字段或规则交叉 ≠ 工作包重复。**

### KEEP：跨 Product Stage 不自动拆 WBS

`#1434 时序与历史存储演进路径 ADR` 本身就是为了形成跨 V0.5 → V0.8 的连续技术演进路径。

治理原则：**一个 WBS 可以服务多个后续 Product Stage，只要它自身仍具有单一目的和单一独立验收。**

### SPLIT：一个工作包存在多个独立决策闭环

原安全技术 WBS 被拆为：加密与密钥技术 ADR、证书与签名技术 ADR、身份认证技术 ADR。

治理原则：**同属一个大技术领域，不代表必须是一个 WBS；存在独立决策对象、不同输入和独立验收时应拆分。**

### Gate 正例

`#1450～#1457` 是 `Gate Work Item`，不得放入 WBS 正例。

## 5. Existing Artifact Coverage 语义

不要简单把 A/B/C/D 写成四种“完成度”。应表达两个维度：

### 资产角色

- `Authority`：当前正式、生效的权威事实。
- `Input`：当前 WBS 消费的上游输入。
- `Historical Evidence`：历史证据，不等同于当前权威。
- `Existing Implementation`：已有实现，不等同于已完成。

### 覆盖判断

已有资产对当前 WBS 可判定为：

- `Fully Covers`：完全覆盖当前要求。
- `Partially Covers`：部分覆盖，需要补齐。
- `Conflicts / Obsolete`：存在冲突或已过时。
- `Missing`：当前没有对应成果。

必须明确：

> `Existing Implementation ≠ Completed WBS`

以及：

> `Historical Evidence ≠ Current Authority`

这是后续 Agent 避免把旧文档或已有代码误判成当前事实的关键规则。

## 6. 同主题不同责任矩阵

关键词相同不代表重复；职责重叠才是重复。按 `责任 + Deliverable + Acceptance` 判断是否重复。

| 类型                   | 核心问题        |
| -------------------- | ----------- |
| Detailed Design      | 怎么设计        |
| ADR                  | 为什么选择这个方案   |
| PoC                  | 这个假设/设计是否可行 |
| Engineering Baseline | 如何落入正式工程    |
| Gate                 | 证据是否足以通过    |

典型交叉（不视为重复，分属决策层与详细设计层）：

| 领域设计 | ADR 决策 |
| ------- | ------- |
| TD-14 C++/Qt/工具链 | TD-17 C++/Qt/ABI 决策 |
| TD-11 数据库/持久化 | TD-17 数据库决策 |
| TD-10 插件/SDK | TD-17 插件技术决策 |
| TD-15 日志诊断 | TD-17 日志技术决策 |
| TD-16 测试体系 | TD-17 测试技术决策 |
| TD-13 打包部署 | TD-17 打包部署决策 |
| TD-12 安全实现基线 | TD-17 加密/证书签名/身份认证决策 |

不得形成两份平行技术方案。

## 7. 禁止的空洞正文

以下内容不得作为 Goal / Deliverable / Acceptance 的唯一实质内容：

- “产出一个可验收的工作包结果”；
- “形成对应工作包结果”；
- “完成相关设计”；
- “按 Parent / 父 Issue 要求执行”；
- “在所属 Gate 中复核 / 在 Gate 中验收”；
- 任何不说明对象、成果和判据的泛化占位句。

## 8. 模板使用

- 新建 WBS Issue 必须使用 `.agents/templates/WBS_ISSUE_TEMPLATE.md`；
- 审查 WBS 必须使用 `.agents/templates/WBS_REVIEW_TEMPLATE.md`；
- 模板只定义需要回答的问题，不替 Agent 给答案。

## 9. 与本 Rule 的加载边界

### 目标边界

`wbs-governance` 只在 WBS planning / WBS review 语义下生效，不作为所有 `architecture.design` 任务的无条件 Rule。

### 当前实现

Registry schema v4 尚不提供 rule-level conditional loading。

因此本 Rule **不无条件加入** `architecture.design.rules`。

当前加载链：

```text
WBS planning
→ conditional wbs-planner
→ wbs-planner 显式读取 wbs-governance

WBS review
→ conditional wbs-reviewer
→ wbs-reviewer 显式读取 wbs-governance
```

### 约束

- 普通 `architecture.design` 任务不得自动加载 `wbs-governance`；
- `wbs-planner` / `wbs-reviewer` 在 Inputs / Steps / Validation 中必须显式消费本 Rule；
- 不因本机制新增 Route；
- 不修改 Registry schema；
- 不创建第二份 WBS 治理规则；
- 不破坏 `planning → atomic-task-gate` 现有 Core Skill ownership。

### Project Planning Projection（内容归属与执行模式）

WBS / First-layer WBS / 下游 Atomic Task 的**内容所有权（content ownership）**始终归属 Product / WBS planning 事实源；Project 仅承载这些已批准事实的**投影、聚合与审计视图**。本 Rule 不把 WBS decomposition、review、task planning 归属给 Project operations。

`architecture.design` Route 的 GitHub Project 交互统一归入 **`project-planning-operation` execution mode**：

- 输入：经 `wbs-planner` / `wbs-reviewer` 已批准的 WBS 事实（Issue body、Parent Goal、FR/FE、DDG/IRG）；
- 行为边界：仅 projection（读取/汇总/状态同步）、不得 mutate WBS 分解、不得替代 review、不得自行发起 task planning；
- 输出：审计轨迹与投影视图，回写受 `autonomous-execution.md` 的 Project-only mutation write-guard 约束；
- 归属：不新增 Route，不修改 Registry schema，不拥有 planning 语义。

## 10. 必须验证

变更 `.agents` 治理资产后，至少运行：

```bash
python tools/ai-governance/check_text_encoding.py
python tools/ai-governance/check_agent_assets.py --strict
python tools/ai-governance/check_agent_references.py
python tools/ai-governance/check_agent_routes.py
python tools/ai-governance/check_agent_skill_format.py
git diff --check
```
