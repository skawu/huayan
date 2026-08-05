---
name: planning
description: Canonical Huayan owner for decomposing a non-atomic GitHub task into an acyclic set of atomic, independently verifiable Issues.
---

# planning

## Purpose

将 Atomic Task Gate 已判定为 `needs-splitting`、`parent`、`epic` 或因范围耦合而 blocked 的任务，拆分为可独立领取、单 PR 交付、可验证且依赖明确的 Atomic Tasks。

本 Skill 是拆分与执行计划的唯一 Owner。它不重新判定 claimability，不执行实现，不修改元数据，也不自动获得创建子 Issue 的权限。

## When to use

- `atomic-task-gate` 的 next action 为 `plan-split`；
- Parent/Epic 需要建立可审计 DAG；
- 一个目标包含多个职责边界、事实 Owner、独立验证闭环或交付顺序；
- 已有拆分需要因依赖、范围或验收变化而修订。

若没有 Atomic Gate 的非 claimable 结果，先调用 Gate，不在 Planning 内建立第二套分类。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Parent Issue / PR | GitHub | 目标、范围、非范围、验收和动态裁决 |
| Gate record | GitHub | classification、阻断理由、route/profile 缺口和 next action |
| Product/engineering facts | 已生效事实源 | 仅用于识别职责与依赖边界 |
| Registry | `.agents/registry.json` | 每个候选任务的 route、profile、Skill 与 stop conditions |
| Machine facts | 代码、Schema、CMake、测试 | 当前实现状态和文件所有权 |
| Existing Issues/PRs | GitHub | 防止重复、冲突和循环依赖 |
| Creation authorization | 当前任务/Owner | 仅创建子 Issue 时必需，必须明确范围 |

## Outputs

- Parent 下的拆分 proposal；
- 每个候选子任务的目标、允许范围、禁止范围、验收标准、Route ID、validation profile、Owner Gate、依赖和停止条件；
- 无环依赖 DAG、可并行项和必须串行项；
- 风险、共享接口与事实源缺口；
- 获授权时创建的子 Issue 编号与依赖回写；
- 未获授权时仅输出可审查提案。

Planning 不输出 `claimable` verdict；每个创建后的子 Issue仍需独立运行 `atomic-task-gate`。

## Steps

1. **读取 Gate 与 Parent 事实**
   - 确认 Gate 为非 claimable，next action 为 `plan-split`；
   - 读取 Parent 全部范围、验收、Owner 决策、依赖和现有 PR；
   - Gate 记录缺失或事实不足时停止并回写缺口。

2. **识别自然职责边界**
   - 按目标、事实 Owner、接口、可审查 diff、验证闭环和交付依赖拆分；
   - 不机械要求“一模块一任务”或“一文件一任务”；
   - 同一职责下少量直接相关文件可属于一个 Atomic Task；
   - 不把一个原子变更过度拆成无独立价值的碎片。

3. **定义候选 Atomic Tasks**
   - 每项必须包含：
     - 一个明确目标；
     - 允许修改范围；
     - 禁止修改范围；
     - 可验证验收标准；
     - Route ID 与 validation profile；
     - Owner Gate 状态/触发；
     - 前置依赖；
     - Stop conditions；
   - 无法唯一确定上述字段的事项保留为 blocked 设计/裁决任务，不伪装成实现任务。

4. **建立依赖 DAG**
   - 为每项标明 `Depends on` 或 `none`；
   - 检查无环、无自依赖、无隐式共享分支；
   - 前置 PR 必须合入 main 后才允许后继实现；
   - 明确可并行项、冲突文件/接口和串行原因。

5. **检查完整性与重复**
   - 对照 Parent 目标确认没有遗漏或重复；
   - 检查既有 Issue/PR 是否已承接相同范围；
   - 检查所有产品、架构、安全、权限、许可证和发布事项是否正确触发 Owner Gate；
   - 不让实现任务自行决定上位语义。

6. **形成拆分提案**
   - 在 Parent Issue 评论中输出任务表和 DAG；
   - 默认等待授权或按当前明确授权创建子 Issue；
   - “制定计划”不等于“允许创建 Issue、改标签或关闭 Parent”。

7. **按授权创建并回写**
   - 仅在当前任务明确授权时创建子 Issue；
   - 创建后回写编号、Parent、依赖、顺序和 Gate 要求；
   - 不自动关闭 Parent，不自动标记子 Issue claimable，不创建实现分支。

## Validation

- 输入包含当前 GitHub Gate 记录；
- 每个候选子任务有完整目标、范围、非范围、验收、route、profile、Gate、依赖和 stop conditions；
- DAG 无环且前置 PR merged-main 规则明确；
- 没有机械“一模块一任务”或过度碎片化；
- 没有重复既有 Issue/PR；
- 创建动作有字段明确、范围明确的授权；
- 创建后的每个子 Issue要求重新运行 Atomic Gate；
- Parent 未被自动关闭或改写状态。

## GitHub write-back

推荐 proposal 字段：

| ID | 目标 | 允许范围 | 禁止范围 | 验收标准 | Route / Profile | Owner Gate | Depends on | Stop conditions |
|---|---|---|---|---|---|---|---|---|

并附：

- DAG 与可并行关系；
- 共享接口/文件冲突；
- 事实源和待裁决缺口；
- 是否已授权创建；
- 创建后的 Issue 编号与 merged-main 启动条件。

正式计划只在 GitHub Issue/PR；聊天和工具草稿不是任务事实源。

## Forbidden

- 在无 Gate 结果时自行重新分类任务；
- 对 Parent/Epic 直接实现或创建实现 PR；
- 输出 claimable/blocked 的最终资格 verdict；
- 机械要求一文件、一模块或单开发者；
- 创建循环依赖、隐藏依赖或允许后继在前置 PR 未合并时启动；
- 未获明确授权即创建/关闭 Issue、修改标签、milestone、assignee、title、body、state 或 project field；
- 把特定 Agent、Plugin、Adapter 或工具目录写成 Planning 固定依赖；
- 将聊天、临时草稿或工具输出作为唯一正式计划。

## Stop conditions

- 缺少 Atomic Gate 记录或 Parent 事实不足；
- 拆分需要改变产品、模型、架构、UX、安全、权限、标签体系或版本目标；
- 无法形成无环 DAG；
- 候选任务无法确定事实 Owner、验收、route 或 profile；
- 与现有 Issue/PR 范围冲突；
- 请求创建或批量修改 Issue 但没有明确授权；
- 需要外部工具、凭据或自动化权限。
