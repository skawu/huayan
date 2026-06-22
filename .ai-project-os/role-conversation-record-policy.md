# Huayan 角色对话记录与追溯规则

## 1. 目标

建立项目过程追溯、角色责任边界、AI 执行质量评估、偏差来源分析和多 AI 协同审计的结构化记录。

## 2. 基本原则

1. GitHub 仍是事实源，角色对话记录是过程审计材料。
2. 记录重点是决策、指令、结果和偏差，不记录无关闲聊。
3. 记录必须中文为主，不得包含私人信息、宿主机环境或凭证。

## 3. 适用角色

Project Owner、Product Manager、UI/UX Designer、Architect、Developer、Reviewer、Release Manager。

## 4. 记录目录

```text
docs/records/<role>/YYYY-MM-DD-<topic>.md
```

示例：`docs/records/project-owner/2026-05-11-dataflow-closeout.md`

## 5. 单条记录模板

```markdown
# <日期> <角色> <主题>
## 基本信息
- 日期：YYYY-MM-DD | 角色： | 关联 Issue： | 关联 PR： | 关联 commit：

## 输入摘要 & 输出摘要
记录关键指令、方案或执行结果。

## 执行结果
是否 merged-main、CI 状态、GUI 验收、是否仍有阻塞。

## 偏差判断
是否偏离项目定位/技术路线/PR 限制/完成口径/分支规范。

## 复盘结论
值得保留的经验、需修正的问题和后续建议。
```

## 6. 必须记录的情况

重大项目裁决、Epic/Batch 启动或完成、PR 被合并/打回、AI 明显跑偏、CI/分支重大问题、用户纠偏。

## 7. 禁止记录的内容

私人信息、宿主机路径或桌面、账号信息、密钥/Token、与 Huayan 无关的日志或截图。

## 8. 与 GitHub 事实源的关系

角色对话记录不是事实源。GitHub 状态始终优先。记录用于解释"为什么这么做"，不用于覆盖 GitHub 事实。

## 9. 使用方式

每次重大 Batch 完成后补充一条记录。记录文件通过 PR 合并进入 main，未 merged-main 的记录不得视为正式项目记忆。
