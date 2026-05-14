# Owner Decision Template

负责人在 GitHub Issue / PR 中回复以下指令之一即可形成裁决记录。

```text
/approve
```

同意继续。AI / Worker 可以按当前范围推进。

```text
/rework
```

要求返工。需要说明返工原因、必须调整的范围或验收标准。

```text
/pause
```

暂停任务。AI / Worker 不应继续推进该任务，直到负责人重新裁决。

```text
/scope-change
```

调整范围。需要说明新增、删除或降级的范围。

```text
/human
```

转人工处理。AI / Worker 停止自治执行，仅保留辅助分析。

> 本轮只提供回复模板，不实现命令解析 Bot。
