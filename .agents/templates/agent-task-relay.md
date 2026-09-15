# Agent 任务转发信封

> 用途：仅用于 bounded capability gap、子 Agent、Plugin 或外部服务 Agent 的显式协作。
> 禁止用途：**不得用于 Huayan 本地 homogeneous Developer 的 ordinary execution / Ready Queue 派发**。本地 Developer 只接收 generic trigger，并自行 Self Discovery / CAS Claim。
> 原则：能引用，不复制；有增量，只写增量。完整任务事实源是 GitHub Issue / PR。

## 新任务

仅当目标协作者**不属于本地 Developer Global Ready Queue consumer**时使用：

```text
任务：Issue #<issue>
仓库：skawu/huayan

请从仓库根 AGENTS.md 开始处理 Issue #<issue>。
完整任务目标、范围、验收、Git/PR 要求和 Stop conditions 以 Issue #<issue> 当前有效内容为准。
本轮协作仅处理已确认的 capability gap / 外部协作步骤；不得取得额外 Owner Authority。

完成或阻断后按当前 canonical 结果要求回写。
```

## 已有 PR 的整改 / 续作

仅用于明确的外部/显式协作整改，不用于本地 Developer ordinary dispatch：

```text
任务：Issue #<issue> / PR #<pr>
分支：<branch>

请从仓库根 AGENTS.md 开始，读取 Issue、PR 及最新 Review / 评论。
本次仅处理 PR 最新评审中的 <R1～Rn / F1～Fn / 指定增量>。
不得扩大当前授权范围；触发 Stop condition 时停止并回写。

完成或阻断后按当前 canonical 结果要求回写。
```

## 本地 Developer 正常触发

本模板**不适用**。只允许 generic trigger，例如：

```text
作为项目高级开发工程师，执行当前工作
```

随后由 Developer 自主执行：

`Global Ready Queue -> Self Discovery -> CAS Claim -> Execute -> canonical Result -> release occupancy`

负责人不得在聊天中附加“执行 Issue #X / PR #Y”的 task-specific 路由；多个本地 Developer 也不得通过本模板被分配固定 lane。

## 允许的必要增量

显式外部协作文本只有以下情况允许增加内容：

1. Issue/PR 创建后产生了新的 Owner/PO 裁决：只指出要读取的最新评论 / Review；
2. 本轮只处理某一轮 bounded 整改：只写 `R1～Rn` / `F1～Fn` 等本次动作；
3. capability gap 或外部系统输入无法由目标协作者从 canonical facts 推导：只补该最小增量，并优先先回写 GitHub。

## 路由有歧义时的可选字段

仅外部/显式协作且确有路由歧义时，允许增加：

```text
目标 Agent：<role>
```

该字段不得用于把本地 homogeneous Developer 固定到产品/治理 lane。

## 禁止

- 不得把本模板用于本地 Developer ordinary Ready/Claim execution。
- 默认不得出现旧的厚重转发字段（如强制转发目标标记、手工转发需求标记、握手 ID、强制协议版本字段）。
- 不得内嵌 Issue 的范围清单与验收矩阵等厚重第二任务正文；这些属于 Issue/PR 事实源。
- 不实现旧的厚重握手式 handoff 协议。
- 不得通过显式协作创建第二 Ready Queue / Claim DB / Result Store / scheduler / Owner FSM。
