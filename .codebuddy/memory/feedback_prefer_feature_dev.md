---
name: Prefer feature development over adding tests
description: Don't add non-essential tests; prioritize functional/feature development. Aligning an existing failing test to a new contract is OK; proactively adding new test scaffolding is not.
type: feedback
---

优先推进功能开发，不要增加非必要测试。

**Why:** 用户在 #1438 验证收尾时给了我这条原则（此前我修好 #1438 并提议"给 MQTT 测试加 broker 可用性探测自动 skip"、以及继续做更多测试验证；用户明确不想走测试扩张路线，要的是功能推进的势头）。

**How to apply:**
- 当"新增/扩展测试脚手架"与"推进功能代码"二选一时，选功能代码。
- 修正/对齐一个已有的、因契约变更而过期的测试（如 #1438 里 `testFallbackWithoutDataBridge` 改为断言 fail-closed 契约）是可接受的——那是让既有套件反映新契约，不是新增测试。
- 主动新增测试设施（如 broker 探测/skip、冗余覆盖）属于要避免的"非必要测试"。
- 验证保持轻量：依赖 `build.cmd` + 既有套件即可，不为了绿色去补测试。
- 环境性失败（如本沙箱无 MQTT broker 导致的 `test_mqtt_boundary`/`test_runtime_mqtt_live_link` 失败）不要靠加测试绕过，如实汇报即可。
