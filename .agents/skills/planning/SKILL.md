---
name: planning
description: Agent capability for decomposing complex tasks into executable action plans with scope boundary, dependency ordering, and owner-gate checkpoints for Huayan atomic tasks.
---

## Purpose

将复杂任务或 Epic/Parent Issue 分解为可独立执行的 Action Plan，明确步骤顺序、依赖关系、Owner Gate 阻断点和验收标准，确保每个子任务满足 Atomic Task 粒度。

## When to use

- Issue 标签为 `epic`、`parent`、`needs-splitting`，不可直接开发。
- 任务跨多个模块或领域，需要分解为独立 Issue。
- PO 要求输出执行计划后再分配开发。
- 新接手任务需要理清开发路径。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 待分解的源 Issue |
| 项目架构文档 | `docs/03-architecture/` | 理解模块边界 |
| AI 治理规范 | `docs/05-ai-project-os/` | Atomic Task 粒度标准 |
| 现有标签体系 | GitHub Labels | 确定子 Issue 分类 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| Action Plan | GitHub Issue comment | 步骤编号清晰，所有步骤均有依赖标注和阻断点 |
| 子 Issue 清单 | GitHub Issues | 每个子 Issue 满足 Atomic Task 粒度（单模块、单开发者、单 PR） |
| Owner Gate 标记 | Issue comment | 每个阻断点均标注触发条件和裁决人，无遗漏 |
| 依赖图 | Issue comment | 子任务执行顺序和阻塞关系明确，无循环依赖 |

## Steps

1. 读取源 Issue，确认标签、范围、验收标准。
2. 按模块/功能边界将任务分解为独立子任务。
3. 标记子任务之间的依赖关系和执行顺序。
4. 识别 Owner Gate 阻断点（安全、合规、外部依赖、架构决策）。
5. 为每个子任务分配标签、预估工作量和验收标准。
6. 将 Action Plan 回写到源 Issue comment。
7. **QA 验证**：检查每个子任务是否为 Atomic Task 粒度（单模块、单开发者、单 PR）。

## Evidence

各子任务完成后，必须按照 `.agents/rules/evidence-format.md` 的模板生成标准化验证证据，存放于 `.omo/evidence/` 目录。

## Validation

- `gh issue view <issue> --json labels,title,body`
- 源 Issue 下的 Action Plan comment 存在且完整
- 每个子任务满足 Atomic Task 标准（非 epic/parent/needs-splitting）

## GitHub write-back

- Action Plan 写入源 Issue comment。
- 子 Issue 创建时引用源 Issue。
- Chat reply 仅输出计划摘要（≤ 3 行）。

## Forbidden

- 不可对 `epic`/`parent`/`needs-splitting` Issue 直接开发。
- 不可在未分解完成时创建 PR。
- 不可跳过 Owner Gate 标记。
- 不可将判定性决策委托给 Worker 自行决定。

## Blocked conditions

- 任务范围不明确，无法确定边界。
- 验收标准缺失。
- 需要架构决策但无 Owner 裁决。
- 源 Issue 信息不足，无法进行有效分解。
