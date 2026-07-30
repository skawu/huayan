---
name: planning
description: Agent capability for decomposing complex Huayan Issues into scoped action plans. Formal evidence and final decisions must be written back to GitHub Issue / PR; `.omo/` may only be used as temporary process output and is not a canonical fact source.
---

# planning

## Purpose

将复杂任务、Epic、Parent Issue 或 `needs-splitting` Issue 分解为可审查、可执行、可验证的 Action Plan。

本 Skill 只负责规划和拆分建议，不直接执行开发、不替代 Atomic Task Gate、不替代 Owner Gate、不把工具过程输出当作项目事实源。

正式计划、证据、裁决和后续执行记录必须回写到 GitHub Issue / PR。

## When to use

- Issue 标签为 `epic`、`parent`、`needs-splitting`，不可直接开发。
- 任务跨多个模块或领域，需要分解为独立子任务。
- PO 要求先输出执行计划，再分配开发或创建子 Issue。
- 新接手任务需要理清范围、依赖、Owner Gate、验收标准和验证路径。
- 需要为 OpenSpec、OpenCode 或 OMO 执行前提供计划输入。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | GitHub Issue | 待分解的源 Issue，必须作为正式事实源。 |
| GitHub PR | GitHub PR | 如任务来自 PR 复核，应以 PR 描述和评论为正式事实源。 |
| 项目架构文档 | `docs/zh-CN/04-系统架构/` 等已生效长期文档 | 仅用于理解长期架构和模块边界。 |
| AI 治理规范 | 根 `AGENTS.md` 与 `.agents/` | 用于 Atomic Task、Owner Gate、证据和执行边界判断。 |
| 过程材料 | `.omo/`、聊天记录、临时草稿 | 只能作为参考材料，不能替代 GitHub Issue / PR 事实源。 |

## Outputs

| 产出 | 正式位置 | 验证标准 |
|---|---|---|
| Action Plan | GitHub Issue comment 或 PR comment | 步骤编号清晰，范围、依赖、阻断点、验收标准明确。 |
| 子 Issue 建议 | GitHub Issue comment | 每个建议子任务满足 Atomic Task 粒度。 |
| Owner Gate 清单 | GitHub Issue comment 或 PR comment | 每个阻断点均标注触发条件和裁决需求。 |
| 依赖关系 | GitHub Issue comment 或 PR comment | 子任务执行顺序和阻塞关系明确，无循环依赖。 |
| 计划摘要 | Chat reply | 只输出简短摘要，并指向 GitHub 正式记录。 |

## Evidence policy

GitHub Issue / PR 是正式证据回写位置。

`.omo/` 可以作为临时工作区、草稿、过程记录或工具缓存，但不能作为以下内容的正式事实源：

- Owner Gate 裁决
- 验收结论
- 子 Issue 范围
- PR 完成证明
- 发布判断
- 架构决策
- 长期治理基线

如果 `.omo/` 中存在有价值的过程材料，必须摘要后回写到 GitHub Issue / PR，才能作为后续执行依据。

## Steps

1. **读取正式事实源**
   - 读取源 Issue / PR 的标题、正文、评论、标签、关联 PR 和 Owner Gate 记录。
   - 若只存在聊天或 `.omo/` 草稿，先要求回写 GitHub。

2. **确认任务类型**
   - 判断任务是 atomic、needs-splitting、parent、epic、blocked 还是 requires-owner-gate。
   - 不直接开发非 atomic 任务。

3. **拆分计划**
   - 按模块、目录、功能边界、验证边界和责任边界拆分。
   - 每个子任务应尽量满足单模块、单开发者、单 PR、可验证。

4. **标记依赖和顺序**
   - 标明先后顺序、阻塞关系、共享前置条件和不能并行的原因。

5. **识别 Owner Gate**
   - 标记安全、许可证、发布、架构、外部依赖、工具链、范围扩大等阻断点。

6. **形成 GitHub 回写内容**
   - 输出可直接粘贴到 Issue / PR 的 Action Plan。
   - 若需要创建子 Issue，只输出建议清单；是否创建必须由授权范围决定。

7. **验证计划质量**
   - 检查每个子任务是否可独立执行、可验证、可回滚。
   - 检查是否存在未记录的 Owner Gate 或事实源缺口。

## GitHub write-back

必须回写到 GitHub 的内容：

- Action Plan
- 子 Issue 建议或创建结果
- Owner Gate 触发点
- 验收标准
- 验证路径
- 阻塞条件
- 事实源缺口

Chat reply 只输出摘要。不得把聊天内容或 `.omo/` 文件作为唯一正式记录。

## Validation

- 源 Issue / PR 下存在 Action Plan comment。
- Action Plan 引用的事实均可追溯到 GitHub Issue / PR 或长期文档。
- 每个子任务均满足或明确说明为何暂不满足 Atomic Task 粒度。
- Owner Gate 触发点已列出。
- `.omo/` 未被表述为正式证据源。

## Forbidden

- 不可对 `epic` / `parent` / `needs-splitting` Issue 直接开发。
- 不可在未分解完成时创建实现 PR。
- 不可跳过 Owner Gate 标记。
- 不可将判定性决策委托给 Worker 自行决定。
- 不可把 `.omo/`、聊天记录或临时草稿作为正式事实源。
- 不可把过程记录写入长期 docs 文档体系。
- 不可替 Owner 创建子 Issue、修改标签、关闭 Issue，除非当前任务明确授权。

## Stop conditions

- 任务范围不明确，无法确定边界。
- 验收标准缺失。
- 需要架构决策但无 Owner 裁决。
- 源 Issue / PR 信息不足，无法进行有效分解。
- 只有 `.omo/` 或聊天材料，没有 GitHub Issue / PR 事实源。
- 拆分会改变产品目标、版本目标、Owner Gate 或发布范围。

## 3O alignment

- `atomic-task-gate` 判定任务是否可直接执行。
- OpenSpec 可用于把复杂需求规格化，但不能替代 GitHub Issue / PR。
- OpenCode 只能执行已通过门禁的 atomic 任务，不能只依据 planning 草稿开工。
- Oh-My-OpenAgent 可辅助规划和复核，但 `.omo/` 输出必须回写 GitHub 才能成为正式依据。
- Owner Gate 对架构、发布、安全、许可证和范围扩大保持上位约束。
