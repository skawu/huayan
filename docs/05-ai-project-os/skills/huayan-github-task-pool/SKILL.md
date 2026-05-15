# Huayan GitHub Task Pool Skill

## Description

Huayan GitHub 任务池领取与回写规则。deepseek-tui / 本地 AI Worker 必须从 GitHub Issue / PR 获取任务，不能从聊天长文直接接任务。

## Task Source Rules

允许领取的任务必须满足：

- 任务存在于 GitHub Issue 或 PR。
- 任务具备明确标题、背景、范围、不做范围、验收标准。
- 任务带有必要标签：`priority:*`、`target:*`、`area:*`、`type:*`、`epic:*` 中适用项。
- 自动执行任务应显式带有 `ai:ready` 与对应 Agent 标签，例如 `agent:deepseek-tui`。
- 不存在阻塞性 Owner Gate 标签。
- 不存在同一任务的未关闭关联 PR。

## Required Intake Steps

执行前必须：

1. 读取 Issue / PR 标题、正文、标签、评论。
2. 检查是否有关联 PR。
3. 检查是否缺少验收标准。
4. 检查是否命中 Owner Gate。
5. 生成执行计划并回写 GitHub。
6. 创建独立分支，不得直接在 main 上工作。

## Required Branch Rules

分支命名应使用：

```text
feature/<short-name>
fix/<short-name>
docs/<short-name>
test/<short-name>
build/<short-name>
chore/<short-name>
```

治理类 Skill / 文档任务建议使用：

```text
chore/<governance-topic>
```

## Required Write-back

必须回写：

```text
执行计划：
变更范围：
不做范围：
验证方式：
是否触发 Owner Gate：
下一步：
```

## Forbidden

- 不得从聊天直接执行未入库任务。
- 不得无 Issue 创建大规模 PR。
- 不得同时领取多个互相冲突的 Issue。
- 不得跳过回写直接提交 PR。
- 不得自动 close Issue，除非 PR 合并并满足 DoD Gate。