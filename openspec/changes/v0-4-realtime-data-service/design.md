## Context

当前状态:
- `HyEmbeddedBus`: 仅支持 `addListener`/`publish`，所有 listener 收到全部消息，无 topic 路由
- `src/messaging/sparkplug/`: 5 个空骨架目录（codec/lifecycle/mapping/payload/topic）
- `src/messaging/mqtt/`: 3 个空骨架目录（broker/client/session）
- `HyTagService.h`: 存在头文件定义，含 `addListener`/`hasTag`/`value`，但实现仅骨架
- `services/hy-tag-service/`: 仅 `.gitkeep`，无服务入口
- 外部 MQTT 依赖：Paho MQTT C++ 未集成到 `cmake/Dependencies.cmake`

约束:
- C++20，无 Qt 依赖在 `src/messaging/` 和 `src/tags/` 层
- 向后兼容：现有 `HyBusListener` 接口不变
- Sparkplug B v1.0 协议兼容

## Goals / Non-Goals

**Goals:**
- HyEmbeddedBus 支持 topic 发布/订阅/取消订阅，通配符匹配（`+`/`#`）
- Sparkplug B topic 解析（namespace/group/edge/device/metric）
- Sparkplug B payload protobuf 编码/解码（NBIRTH/NDEATH/DDATA）
- MQTT 5.0 客户端：连接/断开/自动重连/发布/订阅（Paho MQTT C++）
- Tag 注册/查询/值更新 API（REST + 嵌入式总线通知）
- 单元测试覆盖所有核心模块

**Non-Goals:**
- 本版本不实现 MQTT broker（使用外部 Mosquitto）
- 本版本不实现 Sparkplug B STATE/DBIRTH/DDEATH（V0.4.1.0）
- 本版本不实现 Tag 历史存储（V0.5.3.0）
- 本版本不实现安全认证（V0.6.0.0）

## Decisions

### D1: 总线升级策略 — 新增 TopicBus 而非修改 EmbeddedBus

- **选项 A**: 在 `HyEmbeddedBus` 上直接叠加 topic 路由
- **选项 B**: 新增 `HyTopicBus` 类继承/组合 `HyEmbeddedBus`
- **选项 C**: 新建独立 `TopicBus` 实现，保留旧类不变

**选择: A** — 在 `HyEmbeddedBus` 上直接叠加。原因是:
1. 当前只有一个运行时实例，不需要两个总线并存
2. 向后兼容：现有 `addListener(HyBusListener*)` 注册的 listener 仍能收到全部消息
3. 新增 `subscribe(const std::string& topic, HyBusListener*)` 实现 topic 过滤
4. 接口小巧（~5 个方法），无需复杂继承树

### D2: Sparkplug B Topic 编解码 — 分层结构

```
HySparkplugTopic (解析器)
  ├── topic(): 完整 topic 字符串
  ├── namespace(): spBv1.0
  ├── groupId() / edgeId() / deviceId()
  └── metricName(): 末级度量名称

HySparkplugPayload (编解码)
  ├── encodeBirth(payload) → bytes
  ├── decodeBirth(bytes) → Payload
  ├── encodeData(payload) → bytes
  └── decodeData(bytes) → Payload
```

### D3: MQTT 集成 — 适配器模式

```
HyMqttClient (接口抽象)
  ├── connect() / disconnect() / isConnected()
  ├── publish(topic, payload, qos)
  └── subscribe(topic, callback)

HyMqttPahoClient (Paho 实现)
  └── 内部使用 paho.mqtt.cpp 的 client
```

这样允许未来替换 MQTT 库（如 MQTT-C）而不影响业务代码。

### D4: Tag Service — 嵌入式总线 + REST 双通道

```
HyTagService (核心)
  ├── 注册 Tag (registerTag / unregisterTag)
  ├── 查询 Tag (listTags / getTag / findTags)
  ├── 值更新 (updateTagValue → 通知 listener + 发总线消息)
  └── 总线监听 (onBusMessage → 匹配 topic → 更新值)

hy-tag-service (HTTP 服务)
  ├── POST /api/v1/tags — 注册 Tag
  ├── GET  /api/v1/tags — 查询 Tag 列表
  ├── GET  /api/v1/tags/:id — 查询单个 Tag 值
  └── WebSocket /api/v1/tags/stream — 实时值推送
```

## Risks / Trade-offs

| 风险 | 缓解措施 |
|------|---------|
| Paho MQTT C++ 库在 CMake 中集成复杂 | 先使用 `FetchContent`，V0.4.1.0 再固化到 `third_party/` |
| Protobuf 编译链增加构建时间 | Sparkplug payload 轻量，仅编译少量 `.proto`；考虑 `nanopb` 作为备选 |
| HyEmbeddedBus 升级破坏现有 Runtime | 保持 `addListener` 向后兼容；现有 Runtime 测试通过再合并 |
| tag-service REST API 可能牵涉 HTTP server 依赖 | 使用 Qt 的 `QHttpServer`（已在 designer 中依赖）或独立 httplib |
