---
name: Runtime 数据状态 canonical 契约
description: Runtime 质量/新鲜度/连接三轴的唯一权威定义，以及禁止用 legacy QML 数字映射推断
type: project
---

Runtime 数据状态的唯一权威契约在 `src/domain/include/huayan/domain/tag/Tag.h`：
- `SampleQuality`: Good=0, Uncertain=1, Bad=2, Unknown=3
- `TagFreshness`: NeverObserved=0, Fresh=1, Stale=2
- `TagConnectivity`: Unknown=0, Connecting=1, Connected=2, Disconnected=3, Error=4

`RuntimeDataBridge::getTagInfo()` 实际转发 `TagServiceAdapter::getTagCurrentState()`，QML 拿到的是 canonical 三轴字符串（observation/freshness/sampleQuality/connectivity）。`getTagInfo().quality` 是另一套 legacy 5 值 presentation 码（1=Stale），与 canonical SampleQuality=1=Uncertain 语义冲突，绝不能用它推断质量。

**Why:** 2026-11-23 修复 `HyTagMetadataDisplay.qml` 时发现它用 legacy 码把 Bad 归 Offline、Uncertain 无分支、查不到点位显示 Offline；诊断统计用 int 与字符串比较恒落 Unknown。ChatGPT 源码核查指出后经 C++ 契约核对确认。

**How to apply:** 任何 Runtime 质量/连接/新鲜度显示或判断，先读 Tag.h 与 getTagCurrentState()，不要从 QML 现有数字映射反推。七态必须区分：NeverObserved、Offline、Fresh Good、Fresh Bad、Uncertain、Stale、重连后未收新样本（stale+connected）；三轴分别表达，无有效值显示 `—`，历史值标"历史"，重连不直接显示 Good。mock backend 下 sourceTimestamp 可为无效 QDateTime，显示时间用 lastUpdate 并判 isValid/getTime。
