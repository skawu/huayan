# Huayan 新 AI 接手手册

> Status: canonical
> 关联：#431

新 AI / 新聊天接手 Huayan 时，必须以 GitHub 当前状态为事实源，不得只依赖聊天记忆。

## 最小读取入口

1. `AGENTS.md`
2. `docs/05-ai-project-os/agent-handoff-index.md`（统一接手索引）
3. `docs/05-ai-project-os/po-worker-coordination-hard-gate.md`（PO / worker 协调交互硬门禁）
4. GitHub open PR / open Issue / CI / latest main

## AI 任务源

GitHub Issue / PR / Batch Task Package 是 AI Agent 的唯一正式任务源。聊天内容不是任务源。

AI Agent 只能从 GitHub Issue 领取任务。任意 AI Agent 不得从聊天长文直接执行任务。

聊天中对 AI Worker 的正确通知只能是 GitHub 指针，例如：

```text
#236 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #236 领取 Batch ID: <BATCH_ID>。
不要以本聊天内容作为任务源。
领取后在 GitHub 回写 claimed / plan / result。
```

禁止在聊天中向 AI Worker 发送完整任务正文、详细步骤、验收标准或停止条件；这些内容必须先写入 GitHub Issue / PR / Batch Task Package。

可领取 Issue 必须满足：

- Issue 为 open。
- 具有 priority 标签。
- 具有 target 标签。
- 具有 area 标签。
- 具有 type 标签。
- 具有 epic 标签。
- 具有明确验收标准。
- 无 Project Owner 暂停指令。
- 无未处理 Owner Gate。
- 无同一任务的 open PR 正在处理。

## PO / worker 协调聊天格式

本节是 `po-worker-coordination-hard-gate.md` 的最小摘录。完整规则以该文档为准。

### PO 给 worker

```text
#236 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #236 领取 Batch ID: <BATCH_ID>。
不要以本聊天内容作为任务源。
领取后在 GitHub 回写 claimed / plan / result。
```

### worker 给 PO

```text
状态：ready-for-review / blocked / closure-ready
对象：#236 / Batch ID: <BATCH_ID> / PR #<N>
下一步：请 PO 代理到 GitHub 复核
```

### PO 发给 PO 代理

```text
复核 #236 / Batch ID: <BATCH_ID>
```

### PO 代理回复 PO

```text
状态：accepted / completed / rework-required / partial / blocked
对象：#<issue-or-pr> / Batch ID: <BATCH_ID>
复核结果：<简要事实>
下一步：<PO 应该转发给 worker 或无需动作>
可转发给 worker：<一条 GitHub 指针；若无需转发则写 N/A>
```

`可转发给 worker` 只能是 GitHub 指针，不能包含完整任务正文、详细步骤、验收标准或停止条件。

## GitHub 状态检查边界

AI Agent 接手时必须扫描 GitHub 当前状态，但不要求逐字读取全部历史 PR。

必须执行：

- 列出当前 open Issue。
- 列出当前 open PR。
- 检查 latest main。
- 检查与当前任务相关的 CI / workflow 状态。
- 完整读取当前领取 Issue。
- 完整读取当前任务关联 PR。
- 完整读取当前任务的前置依赖 PR、阻塞 PR或同范围 open PR。

不要求执行：

- 逐字读取所有 closed PR。
- 逐字读取所有历史 Issue。
- 逐字读取与当前任务无关的 open PR diff。

如果 open PR 数量较多，AI Agent 应先输出 PR 状态摘要，再按任务依赖选择需要完整读取的 PR。

## AI 执行边界

### AI Development Worker 可以执行

- 读取 GitHub Issue / PR。
- 阅读项目文档和代码。
- 生成执行计划。
- 修改文档、QML、C++、脚本或 workflow。
- 运行或解释构建、测试、smoke 验证。
- 创建 PR。
- 回写执行结果、验证结果和阻断原因。

### AI Development Worker 不得执行

- 直接推送 `main`。
- 自动合并 PR。
- 自动关闭 Issue。
- 自动删除分支。
- 替代 Project Owner 做产品方向裁决。
- 替代 Project Owner 做关键技术路线裁决。
- 替代 Project Owner 做最终验收。
- 将聊天内容作为正式任务来源。

## 接手流程

1. 读取 canonical 文档。
2. 检查 GitHub open PR、open Issue、CI 和 latest main。
3. 加载 Huayan Skills。
4. 判断任务是否已经进入 GitHub Issue 任务池。
5. 判断当前任务状态。
6. 检查是否存在 P0 阻断。
7. 输出接手校验报告（含当前仓库、分支、工作区状态、角色确认）。
8. 再建立执行计划。

## 标准执行流程

```text
Issue Intake → Intake Check → Execution Plan → Branch → Change → Verify → PR → Review → merged-main → Branch Cleanup → completed
```

每一步必须回写 GitHub：

| 步骤 | 回写内容 | 回写位置 |
|------|----------|----------|
| Intake Check | Issue 是否可领取、标签是否完整、是否有 open PR、是否需要 Owner Gate | Issue comment |
| Execution Plan | 计划修改文件、不做范围、验证命令、是否触发 Owner Gate | Issue comment |
| PR | 关联 Issue、变更范围、不做范围、验证结果、Owner Review Gate、分支收口计划 | PR description |
| completed | 执行状态、分支、PR、验证结果、源分支处理 | Issue comment |

## 完成定义（DoD Gate）

Huayan 只承认：`merged-main = 完成`。

PR open、CI success、ready-to-merge、分支已提交都不能称为完成。

Issue completed 条件：

- [ ] PR 已 merged-main。
- [ ] Issue 验收标准已逐条回应。
- [ ] 验证结果已回写。
- [ ] 源分支已删除，或保留理由已写明。
- [ ] 无未处理 Owner Gate。
- [ ] Project Owner 未要求返工。

否则只能使用以下状态：

```text
initialized
planning
in-progress
blocked
partial
ready-for-review
```

## Owner Gate

以下情况必须触发 Owner Gate，AI 必须停止自治执行并回写 GitHub：

- 产品定位变化。
- 目标版本变化。
- 关键技术路线变化。
- 大范围重构。
- workflow 权限变化。
- 凭据、Webhook、Token、通知链路相关变更。
- 发布阻塞。
- 最终验收。
- 删除分支或关闭大量 Issue。
- AI 执行范围超出原 Issue。

## Owner Review Gate

PR 合并前必须通过 Owner Review Gate：

- [ ] PR 关联 GitHub Issue。
- [ ] 变更范围与 Issue 一致。
- [ ] 不做范围未被违反。
- [ ] 验证命令已执行且通过。
- [ ] CI 全部 completed 且 success。
- [ ] 未触发 Owner Gate，或 Owner Gate 已获裁决。
- [ ] 源分支收口计划已写明。

> 临时例外：当 GitHub Actions 额度不足或流水线不可用时，Project Owner 或 Project Owner 代理可以使用人工复核门禁替代 CI 门禁。人工复核结论必须写入 PR，并说明复核证据、风险边界和后续验证要求。

## 写操作规则

AI 涉及 GitHub 写操作时，必须先形成操作清单。用户确认后，才能集中执行。

## 回写规则

执行结果必须写回 GitHub。聊天中只允许极简通知：

```text
状态：ready-for-review / blocked / closure-ready
对象：#<Issue> / PR #<N> / Batch ID: <BATCH_ID>
下一步：请 PO 代理到 GitHub 复核
```

详细计划、验证结果、阻断原因必须进入 GitHub Issue / PR。

## Codex 替代路径

当 Codex 不可用或额度不足时，不得阻塞主流程。替代路径包括：

| Runtime | 用途 | Profile |
|---------|------|---------|
| DeepSeek TUI | 低成本本地 AI 开发辅助 | `docs/04-development/agent-profiles/deepseek-tui.md` |
| Trae | IDE 型本地开发辅助 | `docs/04-development/agent-profiles/trae.md` |
| Claude Code | 本地 Agentic 开发 | 候选，正式接入后建立 Profile |
| Rule Worker / 本地 Worker | 脚本化自动化 | 按治理脚本执行 |

执行者切换时，新 Runtime 必须重新读取接手流程文档，不得跳过 Intake Check。

## 事实源优先级

GitHub 当前状态是最高事实源。`docs/00-project/current-state.md` 是历史参考文档，不一定反映当前实时状态。

如果 current-state.md 与 GitHub 当前最新 main / open PR / open Issue / CI 状态不一致，**必须以 GitHub 为准**，并优先报告差异。

AI Agent 接手时不得仅依赖 current-state.md 判断 P0 阻断、任务进度或分支状态。

## Owner Gate 企业微信通知

所有 AI / Agent / Worker（DeepSeek TUI、Claude Code、Trae、Codex、Rule Worker 等）需要负责人协调、裁决、验收或授权时，必须触发企业微信 Owner Gate 通知。

- 触发条件见本文「Owner Gate」节。
- 通知通过 GitHub Actions workflow `owner-gate-wecom-notify.yml` 执行。
- 不得只在聊天中等待人工转发。
- 通知内容不得包含 Secret、Token 或私密配置。

## P0 阻断处理

如果存在 P0 阻断，例如文档乱码、CI 阻断、构建失败、主线状态不一致，应优先处理 P0 阻断，不得继续扩大功能范围。

### 本地 Owner Gate 通知

GitHub Actions 额度不足时，DeepSeek TUI 或本机操作者可执行本地通知命令：

```bash
python scripts/ai/notify_wecom_owner_gate.py \
  --no-dry-run \
  --project "Huayan" \
  --object "PR #245" \
  --status "blocked" \
  --reason "Owner Gate required" \
  --url "https://github.com/skawu/huayan/pull/245" \
  --action "review"
```

前置条件：
- 设置环境变量 `WECOM_OWNER_GATE_WEBHOOK`（或 `WECHAT_WORK_BOT_WEBHOOK` 作为后备）
- Webhook 仅通过环境变量注入，不写入仓库

测试 dry-run（无需 webhook）：
```bash
python scripts/ai/notify_wecom_owner_gate.py --dry-run
```
