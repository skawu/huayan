# Action Dispatcher

Action Dispatcher 用于管理 AI 拟执行的 GitHub 写操作。

## 目标

任何创建 Issue、创建 PR、更新文件、添加评论、修改标签、关闭 Issue、合并 PR 等动作，都必须先进入 Action Plan，由用户确认后再集中执行。

## 原则

1. 读取和审计可以直接执行。
2. 写操作必须先列出操作清单。
3. 用户一次性确认后，才能批量执行。
4. 执行后必须回写分支、PR、Issue、CI 和 merged-main 状态。
5. 不允许绕过 Action Plan 直接修改 main。
