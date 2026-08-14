# Agent 结果回执信封

> 用途：Agent 完成或阻断后向发起方返回的统一结果格式。
> 原则：只返回执行状态信封；完整详情继续回写 Issue / PR。

## completed / partial

```text
任务：Issue #<issue> / PR #<pr，如有>
状态：completed | partial
Head：<sha，如产生提交>

完成：
- <最多数条关键完成项>

验证：
- <核心测试 / checker 摘要>

阻断：无 | <说明>
需要裁决：无 | <说明>
```

## blocked / needs-decision / failed

```text
任务：Issue #<issue> / PR #<pr，如有>
状态：blocked | needs-decision | failed

阻断：
<一句话说明无法继续的直接原因>

已执行：
- <是否修改仓库、是否已回写 Issue/PR>

需要裁决：
<需要 Owner / PO 决定的具体事项；无则写无>
```

## 状态值限定

- `completed`
- `partial`
- `blocked`
- `needs-decision`
- `failed`

## 约束

- 信封首行状态字段必须为 `状态：` 而非泛化的结果标题。
- 不得将本信封扩展为逐项整改报告 / 完整 diff / 长测试清单执行报告。
- `completed` / `partial` 必须有核心 `验证` 摘要。
- `blocked` / `needs-decision` 必须有 `阻断` 与 `需要裁决`。
- 全部证据详情回写 GitHub Issue / PR，不在此信封内复制厚重内容。
