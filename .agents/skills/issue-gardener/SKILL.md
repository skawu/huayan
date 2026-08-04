---
name: issue-gardener
description: Manual-only, advisory-first Huayan Issue metadata hygiene; mutations require explicit field-level authorization.
---

# issue-gardener

## Purpose

检查 GitHub Issue 的模板完整性和元数据质量，并提供可审计建议。

本 Skill 只负责 Issue hygiene：标签候选、milestone/assignee 建议、模板字段缺口和授权范围内的元数据维护。它不判断 claimability，不替代 Atomic Task Gate，不拆分任务，也不执行开发。

## When to use

- 用户或治理 Issue 明确要求进行 backlog/Issue hygiene；
- Issue 的标签、milestone、assignee、title/body 模板字段需要检查；
- 需要确认是否已有 Atomic Gate 记录；
- 当前任务明确授权修改某个或某组 Issue 的指定元数据字段。

本 Skill 为 `manual-only`，不得因普通 Issue 接手而自动加载。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue 或受限 Issue 集合 | GitHub | 编号和治理范围明确 |
| 当前 metadata | GitHub | labels、milestone、assignees、title、body、state、project fields |
| Repository taxonomy/policy | GitHub/治理事实 | 不得自行发明 label 或 milestone 体系 |
| Atomic Gate record | GitHub | 只检查是否存在，不重新做 verdict |
| Mutation authorization | 当前任务/Owner | 精确到 Issue 集合、字段和允许动作 |
| Owner Gate | GitHub | 批量、关闭、重分配或里程碑治理时必需 |

## Outputs

### 默认 advisory output

- 模板字段完整性清单；
- 已存在/缺失的 Gate 记录提示；
- 标签、milestone、assignee 和字段修订建议；
- 缺失事实的澄清评论草稿；
- 明确声明“未修改元数据”。

### 授权 mutation output

- 实际修改的 Issue、字段、旧值和新值；
- 字段级授权来源；
- GitHub history 指针；
- 未执行的越界字段和原因。

不输出 `claimable`、`blocked`、`needs-splitting` 等执行资格结论；需要资格判定时建议运行 `atomic-task-gate`。

## Steps

1. **确认任务与权限模式**
   - 明确是 advisory-only 还是 authorized mutation；
   - 记录 Issue 集合、允许字段和授权来源；
   - “审查/整理/梳理”默认不等于修改权限。

2. **读取 Issue 和治理事实**
   - 读取 title、body、comments、labels、milestone、assignees、state、project fields 和关联 PR；
   - 读取现有 label/milestone/assignment policy；
   - 不从聊天或偏好推断不存在的 taxonomy。

3. **检查模板与元数据完整性**
   - 检查目标、范围、非范围、验收、依赖、Owner Gate、validation 和事实源字段是否存在；
   - 检查标签、milestone、assignee 是否有当前治理事实支持；
   - 检查是否已有 Atomic Gate 评论；若无，只建议运行 Gate。

4. **形成建议**
   - 每项建议关联 Issue 证据和既有 taxonomy；
   - 缺失事实以澄清请求表达，不自行补造；
   - 不给 claimability 或拆分 verdict。

5. **检查 mutation 授权**
   - 若无字段级授权，到建议为止；
   - 若授权不清、范围过大或涉及关闭/批量重分配/里程碑治理，停止并触发 Owner Gate；
   - 仅执行授权字段，不把一个字段的授权扩展到其他字段。

6. **执行并核验授权修改**
   - 修改前记录旧值；
   - 修改后重新读取 GitHub 状态；
   - 检查仅授权字段变化，失败时停止后续批次。

7. **回写结果**
   - Advisory：写明建议和“未修改元数据”；
   - Authorized：写明授权、变更、核验和未执行项；
   - 不自动调用 Gate、Planning、分支或实现流程。

## Validation

### Advisory-only

- 没有 metadata/state/project field 被修改；
- 每条建议有 Issue 或 repository policy 支持；
- 没有输出 claimability 或拆分 verdict；
- Gate 缺失仅被报告为“建议运行 Atomic Gate”。

### Authorized mutation

- 授权精确到 Issue 集合、字段和动作；
- 批量/关闭/重分配/里程碑治理有 Owner Gate；
- 只修改授权字段；
- 修改前后值和 GitHub history 可追溯；
- 失败未被隐藏，也未继续扩大修改。

## GitHub write-back

建议格式：

```markdown
## Issue Hygiene

- Mode: advisory-only / authorized-mutation
- Scope: <issues>
- Authorization: none / <GitHub link + fields>
- Existing Atomic Gate record: yes / no
- Metadata findings: <table>
- Suggested clarification: <text or none>
- Applied changes: none / <old -> new>
- Out-of-scope fields: <list>
```

## Forbidden

- 在无字段级授权时修改 label、milestone、assignee、title、body、state 或 project field；
- 把 backlog review、triage、grooming 或“整理一下”当作修改许可；
- 输出 Atomic classification、claimability 或 next-action verdict；
- 创建拆分计划或子 Issue；
- 发明 label/milestone taxonomy；
- 从聊天补造验收标准或产品事实；
- 未经 Owner Gate 批量关闭、重分配、改 milestone 或大规模改标签；
- 为隐藏歧义而删除标签、评论或历史。

## Stop conditions

- Repository taxonomy/policy 缺失或互斥；
- Mutation 授权模糊、无边界或无法追溯；
- 请求涉及批量、关闭、重分配、milestone/project 治理但无 Owner Gate；
- Issue 事实不足，无法提出安全建议；
- 现有评论、Owner 决策和拟议 metadata 冲突；
- 请求实际目标是 Gate、拆分、实现或 PR Review，应转交对应 Owner。
