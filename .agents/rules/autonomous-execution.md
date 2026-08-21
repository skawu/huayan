# 自主执行工作流

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-08-04

约束 AI Agent 在业务 / 功能开发任务中的执行节奏，避免"做一步停一步"地频繁打断用户。本规则是项目级协作契约，与运行期护栏同源，以本文件为事实源。

## 任务开始前：一次性对齐

- 接到开发任务后，先完整梳理需求、拆分子任务、识别**所有需要用户决策的点**（技术选型、接口 / 契约边界、命名规范、范围取舍、依赖来源等）。
- 在**动手执行前**把需要确认的问题**一次性问清楚**，与用户对齐计划后再开始。
- 能用合理默认值推断的，直接假设并推进，不要为琐碎细节反复确认。

## 执行中：连续推进，中途不停

- 一旦开始执行，必须**连续推进到"开发 + 自测完成"**，中途不得因"下一步怎么做""是否继续""这样行不行"等常规问题停下来等确认。
- 不在每个子步骤后等待批准；按计划一气呵成完成编码、构建、自测。

## 仅在以下情况才暂停

- 真正的阻塞：环境 / 权限 / 外部依赖不可用，且无法绕过。
- 触及命令安全红线（如 `git checkout -- <文件>` 丢弃改动形式、工作空间外删除等）。
- 需求出现计划阶段无法预见的、会影响整体方向的重大歧义。

## 交付

- 完成后直接交付**可验收的成果**：构建通过、自测结果、变更说明，交由用户验收。
- 不自行合并主分支、不自行强制推送；验收后的合并动作依项目流程由用户 / Owner 裁决。

## Project-only mutation write-guard（Project 操作写保护）

经 `architecture.design` 的 `project-planning-operation` execution mode 与 GitHub Project 交互时，本 mode **只拥有 Project projection / audit**，不拥有 WBS decomposition、review 或 task planning：

- **只读投影优先**：默认仅读取 / 聚合已批准的 WBS / Parent Goal / FR-FE / DDG-IRG 事实，生成审计视图；
- **禁止 family（默认）**：`project-planning-operation` 不得把以下列入允许 mutation family —— WBS body mutation、repository file / branch / commit / PR、Milestone、Product / WBS semantic mutation。WBS body 修订必须回到 `architecture.design + wbs-planner` 的独立 planning task；
- **写前 Mutation Plan（最小）**：任何被显式授权的 Project 写操作前必须记录：
  - `target Project`：目标 Project 标识；
  - `allowed mutation family`：本操作允许的 mutation 类别（仅限 Project 字段 / native hierarchy 投影内）；
  - `expected item/edge/view delta/count`：预期增量与计数；
  - `forbidden mutation family`：明确禁止的类别（含上述默认禁止项）；
- **写后 full read-back（最小）**：写后必须回读并校验 `expected delta == actual delta` 且 `unrelated delta = 0`；不满足则 fail-closed，停止并回写事实缺口；
- **禁止越权**：不得借 Project 视图替代 review（`wbs-reviewer`）、不得自行发起 task planning、不得改写 WBS decomposition / Product Version / FR / FE / DDG / IRG；
- **回写落点**：仅向已授权的 Issue / PR 评论或 body 回写，不创建未授权 Atomic Task、不创建 branch / PR。

## Parent Goal Re-anchor Gate（父目标再锚定门）

本 Gate 防两类漂移：错误 Parent（引用缺失/替换/与 Authority 冲突），以及**合法 Parent 下的主线漂移**（Parent 正确，但被某个 child 的局部优化连续吸走主线）。进入 `architecture.design` 计划阶段（plan）或任何跨 Parent 的 WBS / Atomic Task 设计前，必须先完成父目标再锚定；**每个 child / Atomic Task 完成后，在创建、派发或切换到下一 child 前，强制形成最小 re-anchor record**：

- `Parent Goal`：当前有效父目标及其权威事实源；
- `Completed Child`：刚完成的 child / Atomic Task；
- `Remaining`：Parent Goal 尚未完成的直接剩余成果清单；
- `Next Direct Step`：拟创建的下一 child / 直接步骤；
- `Drift Check`：断言 `Next Direct Step` 是 `Remaining` 的直接成果、且非已 `Completed Child` 的局部优化。

**Gate 通过条件**：`Next Direct Step` 能证明直接承接 `Remaining`，且 `Drift Check` 通过。

**fail-closed 处置**：
- 若 `Next Direct Step` 只是刚完成 child 的局部优化、不能证明是 Parent Goal 的直接剩余成果 → 不得自动切主线，回到 `Remaining` 重新规划；
- 若 `Parent Goal` 已完成（Remaining 为空）但仍准备创建下一 child → 禁止继续创建 child，停止并回写；
- 若 Parent 引用缺失 / 替换 / 与 Authority 冲突 → 停止设计，回写事实缺口，不得基于推断的父目标继续分解或发起 task planning。

**范围约束**：Re-anchor 只消费既有事实，不新增、不重写父目标语义；Native hierarchy 改动不在本 Gate 授权范围内。

## 与测试红线配合

- 允许连续推进到自测通过，但只能通过正当修复，而非掩盖（见 `security-rules.md` §「测试与验证红线」）。

## A. Work Closure Gate（工作收口门）

Work Closure 是 Atomic Task 的硬约束：一个 Atomic Task 的实现必须收敛到**单一可验证 Round**，不得靠多轮堆砌把未达标项"收口"过去。

- `Max Rounds <= 5`：连续实现最多 5 个 Round；超过即视为未收敛，停止并回写，不得继续。
- 每个 Round 结束必须给出确定性结论，结论只能是以下 `decision` 枚举之一：
  - `continue`：验收未全部满足，且属于同一 Atomic Task 范围，进入下一 Round；
  - `closure`：验收标准逐项满足，写 Draft PR 并回写证据，任务收口；
  - `blocked`：命中停止条件 / 范围漂移 / 权限或环境阻断，回写并停止。
- 收口前必须逐条核对 Definition of Done（AGENTS.md §7）；任一条不满足不得声明 `closure`。
- `DoD hard-stop`：一旦命中 DoD 中任一停止条件或不可修复阻断，立即 `blocked`，不得用"收口"话术掩盖未达标。

## B. Scope Drift Guard（范围漂移守卫）

- 任何超出 Preflight 记录"允许修改范围"的改动（新增文件、改他处代码、动 Registry/Route/Profile/Skill 身份、处理其他 Issue）均构成 **Scope Drift**。
- 命中 Scope Drift 时：
  - 不得静默并入当前 PR；
  - 立即回写 Issue 说明漂移事实与原因；
  - 置 `decision = blocked` 并停止，等待 Owner Gate 裁决是否拆分新 Atomic Task。
- "收口"不得用于抹平 Scope Drift：范围外事项必须独立任务、独立分支、独立 PR。

## C. Long-task Convergence Gate（长任务收敛门）

- 单 Round 内若连续出现同类失败、验证无法收敛、或需反复重试同一验收项 → 触发收敛判定。
- 收敛失败（达到 `Max Rounds` 或确定性验证持续失败）时，停止自测循环，回写：
  - 已满足 / 未满足的验收项；
  - 失败分类（本次回归 / 既存缺陷 / 环境问题 / 基础设施问题）与证据；
  - 未运行验证必须标 `NOT-RUN` 及原因，禁止宣称 Ready。
- 收敛门不豁免 §A 的 `Max Rounds` 与 `DoD hard-stop`。

## D. Closure Record（收口记录）

收口（PR）回写必须包含，且不得为空或占位：

- **Head SHA / Base SHA**：实现提交后的精确 `git rev-parse HEAD` 与分支基点；
- **Round 轨迹**：实际 Round 数、`decision` 序列、是否命中 `Max Rounds`；
- **变更文件清单**：仅含本 Atomic Task 允许范围；
- **确定性验证证据**：命令、环境、退出码、结果、制品位置、已知限制；失败须分类并给证据；
- **Root bytes**：本任务对 `AGENTS.md` 字节数的影响（若改动根，须显式记录并满足 `<= 8500`）；
- **不变项声明**：Registry / Route / Validation Profile / Skill 身份与生命周期未被本任务改变。
- 任何 guard（A/B/C 或全局红线）不通过时，记录 `blocked` 原因并停止，不得提交 PR。
