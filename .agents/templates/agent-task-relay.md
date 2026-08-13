# Agent 任务转发信封

> 用途：人类或其它 Agent 向目标 Agent 派发任务时使用的极薄路由信封。
> 原则：能引用，不复制；有增量，只写增量。完整任务事实源是 GitHub Issue / PR。

## 新任务

```text
任务：Issue #<issue>
仓库：skawu/huayan

请从仓库根 AGENTS.md 开始处理 Issue #<issue>。
完整任务目标、范围、验收、Git/PR 要求和 Stop conditions 以 Issue #<issue> 当前有效内容为准。

完成或阻断后按标准结果格式回复。
```

## 已有 PR 的整改 / 续作

```text
任务：Issue #<issue> / PR #<pr>
分支：<branch>

请从仓库根 AGENTS.md 开始，读取 Issue、PR 及最新 Review / 评论。
本次处理 PR 最新评审中的 <R1～Rn / F1～Fn / 指定增量>。
不得扩大当前授权范围；触发 Stop condition 时停止并回写。

完成或阻断后按标准结果格式回复。
```

## 允许的必要增量

转发文本只有以下情况允许增加内容：

1. Issue/PR 创建后产生了新的 Owner/PO 裁决：只指出要读取的最新评论 / Review；
2. 本轮只处理 PR 某一轮整改：只写 `R1～Rn` / `F1～Fn` 等本次动作；
3. 临时约束尚未进入 GitHub：原则上应先回写 GitHub，再在转发中引用；不得长期形成聊天专属事实源。

## 路由有歧义时的可选字段

仅当多个 Agent 并行且存在路由歧义时，才允许增加：

```text
目标 Agent：<role>
```

当前单 Agent 工作流不得将其作为固定噪声。

## 禁止

- 默认不得出现旧的厚重转发字段（如强制转发目标标记、手工转发需求标记、握手 ID、强制协议版本字段）。
- 不得内嵌 Issue 的范围清单与验收矩阵全文等厚重第二任务正文（这些属于 Issue/PR 事实源，应被引用而非复制）。
- 不实现旧的厚重握手式 handoff 协议。
