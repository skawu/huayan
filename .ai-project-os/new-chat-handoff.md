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

GitHub Issue / PR / Batch Task Package 是 AI Agent 的唯一正式任务源。聊天内容不是任务源。AI Agent 只能从 GitHub Issue 领取任务，不得从聊天长文直接执行。

可领取 Issue 必须满足：open、具有 priority/target/area/type/epic 标签、具有明确验收标准、无 PO 暂停指令、无未处理 Owner Gate、无同一任务的 open PR。

## GitHub 状态检查边界

AI Agent 接手时必须扫描 GitHub 当前状态：

**必须执行：**
- 列出当前 open Issue / open PR，检查 latest main 和当前任务相关 CI 状态
- 完整读取当前领取 Issue、关联 PR 及前置依赖 PR

**不要求执行：**
- 逐字读取所有 closed PR、历史 Issue 或与当前任务无关的 open PR diff

## 接手流程

1. 读取 canonical 文档。
2. 检查 GitHub open PR、open Issue、CI 和 latest main。
3. 加载 Huayan Skills。
4. 判断任务是否已进入 GitHub Issue 任务池。
5. 判断当前任务状态，检查 P0 阻断。
6. 输出接手校验报告，再建立执行计划。

## 标准执行流程

```text
Issue Intake → Intake Check → Execution Plan → Branch → Change → Verify → PR → Review → merged-main → Branch Cleanup → completed
```

每一步必须回写 GitHub：

| 步骤 | 回写内容 | 回写位置 |
|------|----------|----------|
| Intake Check | Issue 是否可领取、标签、open PR、Owner Gate | Issue comment |
| Execution Plan | 计划修改文件、不做范围、验证命令、Owner Gate | Issue comment |
| PR | 关联 Issue、变更范围、验证结果、分支收口计划 | PR description |
| completed | 执行状态、PR、验证结果、源分支处理 | Issue comment |

## 完成定义（DoD Gate）

Huayan 只承认：`merged-main = 完成`。

Issue completed 条件：

- PR 已 merged-main，验证结果已回写，源分支已删除或保留理由已写明。
- 无未处理 Owner Gate，无 Project Owner 要求返工。

## Owner Gate

以下情况必须触发 Owner Gate：产品定位或目标版本变化、关键技术路线变化、大范围重构、workflow 权限变化、凭据通知链路变更、发布阻塞、最终验收、删除分支或关闭大量 Issue、AI 执行范围超出原 Issue。

## 写操作规则

AI 涉及 GitHub 写操作时，必须先形成操作清单，用户确认后才能集中执行。

## 回写规则

执行结果必须写回 GitHub。聊天中只允许极简通知（`状态/对象/下一步`）。详细计划、验证结果、阻断原因必须进入 GitHub Issue / PR。

## Codex 替代路径

当 Codex 不可用或额度不足时，可使用 DeepSeek TUI、Trae 或 Rule Worker 替代。执行者切换时，新 Runtime 必须重新读取接手流程文档，不得跳过 Intake Check。

## 事实源优先级

GitHub 当前状态是最高事实源。`docs/00-project/current-state.md` 仅为历史参考。如果不一致，以 GitHub 为准。

## P0 阻断处理

如果存在 P0 阻断（文档乱码、CI 阻断、构建失败、主线状态不一致），应优先处理，不得继续扩大功能范围。

当 GitHub Actions 额度不足时，可用本地通知命令：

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

前置条件：设置环境变量 `WECOM_OWNER_GATE_WEBHOOK`（或 `WECHAT_WORK_BOT_WEBHOOK` 后备）。测试 dry-run：`python scripts/ai/notify_wecom_owner_gate.py --dry-run`。
