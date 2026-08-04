# Issue Intake / Preflight 回写模板

> 用途：接手 GitHub Issue 后，完成正式事实读取、Atomic Gate、Route、依赖与验证入口核对。标签缺失本身不等于不可开发，关键是正文事实和 Gate 是否完整。

## Issue 信息

- Issue：#<编号>
- 标题：<标题>
- 当前状态：open / closed
- 当前标签：<仅作提示，不替代正文事实>
- 当前 / 目标分支：<branch / planned branch>
- Base / Head：<base / head or planned>

## 正式事实源确认

- 已读取 Issue body：是 / 否
- 已读取相关 comments：是 / 否
- 已读取 linked/open PR：是 / 否
- 聊天、memory、工具输出是否仅作指针：是 / 否
- 语义事实源：<route 与 Issue 要求的最小已生效事实>
- 机器事实源：<代码 / Schema / CMake / 测试 / manifest 等>
- 事实冲突：none / <冲突与 Owner>

## Atomic Task Gate

- Gate comment：<GitHub link>
- Classification：atomic-task / needs-splitting / parent / epic / blocked
- Claimability：claimable / not-claimable
- Reason：<证据化简述>
- Next action：claim / plan-split / await-owner / resolve-conflict / complete-input

> 本模板只引用 `atomic-task-gate` 的结论，不重新判定。

## Owner Gate

- 状态：not-required / approved / pending / blocked
- 触发项：<产品、架构、安全、许可证、权限、外部工具、发布等>
- 裁决指针：<GitHub link / none>

## Route 与执行资产

- Route ID：<registry route>
- Validation profile：<profile-id>
- 必需 Rule / Skill：<route.rules / route.skills>
- 命中的 conditional Rule / Skill：<id + when；无则写 none>
- Applicable cross-cutting Rule：<security / autonomous-execution / ai-collaboration>
- Memory：<明确需要的派生主题；无则写 none>

## 范围与验收

| 项 | 内容 |
|---|---|
| 目标 | <一个明确目标> |
| 允许修改范围 | <文件或目录> |
| 禁止修改范围 | <明确排除项> |
| 验收标准 | <可验证标准> |
| Task-specific checks | <Issue 补充检查> |

## 依赖与冲突

- 前置 Issue / PR：<none 或编号>
- 前置状态：merged-main / pending / blocked
- 同范围开放 PR：none / <编号与冲突范围>
- 文件/章节所有权冲突：none / <说明>
- 可并行 / 不可并行：<说明>

## 元数据治理授权

- Issue Gardener 是否需要：no / advisory-only / authorized-mutation
- 授权范围：none / <Issue 集合 + 字段 + 动作 + GitHub 指针>
- Owner Gate：not-required / required / approved / pending
- 未授权字段：<必须保持不变>

## Stop conditions

- <route stop condition>
- <Issue 特有阻断>
- <Owner Gate / 权限 / 事实冲突>
- <范围、依赖或开放 PR 变化>

## Intake 结论

### claimable

仅当 Atomic Gate=`atomic-task + claimable`、Owner Gate 已满足、依赖合入 main、无同范围冲突且 Route/Profile 完整：

- 回写 Atomic Task Plan；
- 创建/切换独立任务分支；
- 完成 Preflight 后连续执行。

### not-claimable

按 Gate next action 执行：

- `plan-split`：调用 `planning`，不创建实现分支；
- `await-owner`：等待 Owner Gate；
- `resolve-conflict`：处理依赖或开放 PR；
- `complete-input`：补齐正文事实或验收标准。

## 回写要求

- Intake、Gate、Owner Gate、计划、阻断和验证必须进入当前 GitHub Issue/PR；
- 不以标签缺失代替正文判断；
- 不在本模板中修改 metadata、拆分任务或判定 claimability；
- Chat 只返回简短摘要与 GitHub 指针。
