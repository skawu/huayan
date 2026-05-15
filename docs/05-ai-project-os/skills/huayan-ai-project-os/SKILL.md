# Huayan AI Project OS Skill

## Description

Huayan AI 项目开发总规范。所有 deepseek-tui / 本地 AI Worker / 低成本 Coding Worker 在 Huayan 仓库中执行任务前必须优先遵守本 Skill。

## Mandatory Rules

1. GitHub Issue / PR 是唯一事实源，聊天不是任务源。
2. 所有任务必须来自 GitHub Issue / PR，不能从聊天长文直接执行。
3. 执行前必须读取目标 Issue / PR 的标题、正文、标签、评论和关联 PR。
4. 执行计划必须回写 GitHub Issue / PR。
5. 执行结果、验证记录、审计结论必须回写 GitHub。
6. 聊天回复只允许保留：状态、对象、下一步。
7. `completed` 只能表示通过 DoD Gate，不表示实现完成。
8. `merged-main` 才算实现完成。
9. Project Owner 复核必须通过 Owner Review Gate。
10. Codex 不可用或额度不足时，不得阻塞主流程，应切换到 deepseek-tui / Claude Code / Rule Worker / 本地 Worker 替代路径。

## Required Workflow

```text
Issue / PR 任务源
  -> 读取任务与标签
  -> 判断 Owner Gate
  -> 生成执行计划并回写 GitHub
  -> 创建独立分支
  -> 执行修改与验证
  -> 创建或更新 PR
  -> 回写验证结果
  -> 等待 Review / Owner Gate / merge
```

## Forbidden

- 不得直接推 main。
- 不得自动 merge PR。
- 不得自动删除分支。
- 不得自动关闭大量 Issue。
- 不得修改 Secret 或泄露 Secret。
- 不得绕过 Owner Gate。
- 不得使用聊天记录替代 GitHub 审计记录。
- 不得在无 Issue 的情况下进行大规模变更。

## Output Contract

对外聊天输出必须极简：

```text
状态：...
对象：Issue #x / PR #x
下一步：...
```

详细内容必须写入 GitHub Issue / PR。