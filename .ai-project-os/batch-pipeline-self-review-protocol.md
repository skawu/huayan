# Batch Pipeline 与 Worker Self-review 协作规范

> Status: canonical
> Source: #236 PO-to-worker Batch Task Package 试运行总结
> Maintainer: Project Owner
> Last updated: 2026-05-21
> 关联：#317、#236、#431

## 概述

本文档定义 Project Owner 代理 → DeepSeek TUI / worker 之间的批量任务协作方式，
包括 Batch Task Package 格式、状态定义、领取规则、自复核要求和收口流程。

本规范从 #236 多批次试运行经验中固化而来。

PO / worker / PO 代理的聊天协调硬门禁见：`docs/05-ai-project-os/po-worker-coordination-hard-gate.md`。

---

## 1. Batch 状态定义

每个 Batch Task Package 必须包含一个 Batch ID，并在 #236 中标注当前状态。

| 状态 | 含义 | 谁可更改 |
|------|------|----------|
| `draft-planned` | 代理正在起草，尚未 ready | 仅 Project Owner 代理 |
| `ready-for-worker` | 可领取执行 | 代理 → worker |
| `claimed` | 已被 worker 领取 | worker 在 #236 回写 |
| `in-progress` | worker 正在执行 | worker |
| `ready-for-review` | worker 已提交所有 PR，等待代理复核 | worker → 代理 |
| `partial-rework-required` | 代理复核发现需返工 | 代理 |
| `partial / rework-required` | 与 `partial-rework-required` 等价，两种写法均可 | 代理 |
| `closure-ready` | 全批通过，准备收口 | worker 回写 |
| `completed` | 全批通过并收口 | 仅 Project Owner 代理 |
| `blocked` | 遇到停止条件无法继续 | worker |

> 注意：draft-planned 状态的 Batch 不可领取。worker 只可领取 `ready-for-worker` 状态的 Batch。
> 注意：`completed` 只能由 Project Owner 代理回写。worker 最多回写 `closure-ready`。

---

## 2. Worker 领取规则

1. 每次只能领取一个 Batch。当前 Batch 未完成前不领取下一个。
2. 领取时必须在 #236 回写 `claimed` 状态。
3. 领取后不得参考聊天转述执行，以 GitHub Batch Task Package 为唯一任务源。
4. 必须严格执行 Batch 定义的 Execution Order，不得跳过前置 Phase。
5. 如果 PO 聊天转发中包含了任务正文、详细步骤、验收标准或停止条件，worker 必须忽略聊天正文，回 GitHub 读取事实源。

### Batch Task 命名约束

Batch Task 必须是包含 **多个明确 Atomic Items** 的有界集合。每批次必须列出 item 清单、顺序、并行约束与完成口径。如果只包含一个可执行 item，必须命名为 **Atomic Task**，不得称为 Batch Task。Batch Task 名称不得作为扩大 scope 的理由。

---

## 3. Worker 自复核要求

每个子任务完成后、通知 PO 代理复核前，worker 必须先执行自复核。

自复核至少覆盖：

- **Scope check**：变更是否严格符合 Batch / Issue 范围
- **Non-scope check**：是否违反不做范围
- **PR body check**：PR body 是否真实补齐模板字段（关联 Issue、变更范围、不做范围、验证等）
- **Validation check**：本地验证是否真实执行。未执行需注明 blocked / skip 原因
- **Diff hygiene check**：PR diff 是否存在临时输出、误提交、旧文件漂移、whitespace 问题
- **Link/path check**（文档类 PR）：文档链接和路径是否真实存在
- **Known risks**：已知风险和限制

自复核结果必须在 Issue 或 PR 评论中回写：

```markdown
## Worker self-review

- Status: passed / failed-then-fixed / blocked
- Scope check:
- Non-scope check:
- PR body check:
- Validation check:
- Diff hygiene check:
- Link/path check:
- Known risks:
```

自复核发现的问题必须自行修复后再通知 PO 代理。不得把明显问题留给 PO 代理发现。

worker 通知 PO 时，聊天只允许使用极简格式：

```text
状态：ready-for-review / blocked / closure-ready
对象：#236 / Batch ID: <BATCH_ID> / PR #<N>
下一步：请 PO 代理到 GitHub 复核
```

---

## 4. PR 真实性与合并规则

### PR body 要求

每个 PR 的 body 必须包含以下信息：

1. **关联 Issue**：`Refs #<number>`
2. **变更范围**：变更了哪些文件、什么内容
3. **不做范围**：明确写出本期不做哪些事
4. **验证**：本地构建 / 测试命令及结果
5. **源分支收口**：merge 后删除源分支

PR body 必须通过 `gh api repos/.../pulls/N --method PATCH --field body=...` 或 `gh pr edit` 实际更新。
不能在评论中说"PR body 已更新"，必须实际修改 PR body。

### 合并规则

PR 满足以下条件可进行人工复核门禁合并：

1. 范围清晰，未扩大到无关模块
2. 未违反不做范围
3. 多轮 review thread 已 resolve
4. 本地验证通过（或明确说明 blocked / skip 原因）

GitHub Actions 额度不足期间，允许进入人工复核门禁，不以 CI 状态为硬性阻挡。

---

## 5. PO 代理复核回复格式

PO 代理复核结果必须在对应 PR 或 Issue 中以 comment 形式回写，并包含：

```markdown
## Project Owner 代理复核结论

状态：ready-to-merge / rework-required / blocked

复核对象：#PR / #Issue

已接受：

- ...

必须返工：

1. ...
2. ...

不允许扩大范围：

- ...

说明：（可选额外说明）
```

PO 代理在聊天中回复 Project Owner 时，必须使用硬门禁格式：

```text
状态：accepted / completed / rework-required / partial / blocked
对象：#<issue-or-pr> / Batch ID: <BATCH_ID>
复核结果：<简要事实>
下一步：<PO 应该转发给 worker 或无需动作>
可转发给 worker：<一条 GitHub 指针；若无需转发则写 N/A>
```

`可转发给 worker` 只能是 GitHub 指针，不能包含完整任务正文、详细步骤、验收标准或停止条件。

---

## 6. Batch 收口流程

1. worker 按 Execution Order 完成所有 Phase
2. worker 执行全部自复核并修复发现的问题
3. worker 在 #236 回写 batch status = ready-for-review
4. PO 代理复核各 PR
5. 如需要返工，worker 修复并在 #236 回写状态
6. PO 代理确认所有 PR 合并 + 源分支删除
7. worker 在 #236 回写 batch status = closure-ready（若所有 PR 已合并收口）
8. PO 代理确认后回写 batch status = completed

---

## 7. Batch 规模规则

Batch 规模不按固定任务数量限制，而按以下原则决定：

- 同阶段：所有子任务属于同一个交付阶段
- 不冲突：子任务不修改同一文件（或可串行处理）
- 可复核：每个子任务有明确的验收标准
- 可拆 PR：代码 / 文档类任务原则上独立 PR

---

## 8. PO 代理批处理自我约束

PO 代理在批处理时应遵守以下约束：

1. **同一轮处理到批次终态** — 复核时不得只回复"XX 可以继续处理"，应在当前轮尽最大能力完成可执行的复核操作（接受、要求返工或阻止），并给出明确的批次终态。
2. **不得仅预告动作** — 不得以"下一步可继续处理 #xxx" 作为批处理中间态结束。应在本轮输出完整的复核结论。
3. **单项闭环** — 对单个 PR 的复核应在同一评论中给出所有需返工项，不得分批给出（避免 worker 多轮 ping-pong）。
4. **批次终态输出** — 复核完成后必须在同一评论中输出批次终态：ready-to-merge（全部接受）、rework-required（有返工项）、blocked（阻断）。
5. **不得依据聊天汇报裁决** — 复核必须回 GitHub 读取 Issue / PR / Batch Result / 评论，不能依据 worker 聊天长文直接裁决。

---

## 9. 复核后下一步指针规则

PO 代理完成批次复核后，必须在同一评论中给出 worker 下一步指针。

下一步指针只允许是 GitHub 指针，不得包含完整任务正文：

```text
#236 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #236 继续 Batch ID: <BATCH_ID>。
不要以本聊天内容作为任务源。
```

PO 代理不得以无下一步指示结束批次复核。

---

## 10. 与现有规范的关系

- 本规范补充 `docs/05-ai-project-os/ai-development-standard.md` 中关于协作流程的部分
- 本规范受 `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` 约束
- Batch 任务仍需遵守 Atomic Task 粒度门禁
- PO 代理权限以 Project Owner 授权为准
