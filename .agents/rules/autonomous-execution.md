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

经 `architecture.design` 的 `project-planning-operation` execution mode 与 GitHub Project 交互时：

- **只读投影优先**：默认仅读取 / 聚合已批准的 WBS / Parent Goal / FR-FE / DDG-IRG 事实，生成审计视图；
- **写操作须显式授权**：任何对 Project 字段、native hierarchy、WBS body 的 mutation 必须由其内容归属的 `architecture.design` 正式任务显式授权，且 Scope / 非范围已在 Issue / PR 写明；
- **禁止越权**：不得借 Project 视图替代 review（`wbs-reviewer`）、不得自行发起 task planning、不得改写 WBS decomposition / Product Version / FR / FE / DDG / IRG；
- **回写落点**：仅向已授权的 Issue / PR 评论或 body 回写，不创建未授权 Atomic Task、不创建 branch / PR。

## Parent Goal Re-anchor Gate（父目标再锚定门）

进入 `architecture.design` 计划阶段（plan）或任何跨 Parent 的 WBS / Atomic Task 设计前，必须先完成父目标再锚定：

1. **Re-anchor 触发**：task 的 Parent Goal / Parent Feature / Epic 引用缺失、被替换、或与其权威事实源（`docs/` 产品定义、冻结 FR-FE、ADR）不一致时；
2. **Gate 通过条件**：显式引用当前有效 Parent Goal 及其权威事实源，且不与冻结基线冲突；
3. **Gate 失败处置**：停止设计，回写事实缺口，不得基于推断的父目标继续分解或发起 task planning；
4. **范围约束**：Re-anchor 只消费既有事实，不新增、不重写父目标语义；Native hierarchy 改动不在本 Gate 授权范围内。

## 与测试红线配合

- 允许连续推进到自测通过，但只能通过正当修复，而非掩盖（见 `security-rules.md` §「测试与验证红线」）。
