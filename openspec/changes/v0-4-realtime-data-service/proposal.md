## Why

V0.4.0.0 是 Huayan 微服务通信系列的起点。当前 Runtime 使用嵌入式进程内总线（`HyEmbeddedBus`），仅支持基本的 listener 转发模式，缺乏 topic 路由、消息过滤和外部通信能力。要支持真正的工业数据采集和分发场景（Sparkplug B、MQTT 5.0、数千 Tag 实时更新），必须构建一个完整的实时数据服务层。

这是 V0.4.x 系列（MQTT 总线→协议网关→工程服务→在线模式）的基础依赖版本。

## What Changes

1. 重构 `src/messaging/bus/HyEmbeddedBus`：从简单 listener 转发升级为 topic 匹配 pub/sub
2. 实现 `src/messaging/sparkplug/` 编解码器、topic 解析、payload 序列化/反序列化
3. 实现 `src/messaging/mqtt/` MQTT 5.0 客户端集成（基于 Paho MQTT C++）
4. 实现 `services/hy-tag-service/`：Tag 注册、查询、值更新 API（REST + 嵌入式总线）
5. 扩展 `src/tags/HyTagService`：值变更通知机制、tag 发现
6. 新增单元测试覆盖核心数据路径（总线、编解码、Tag 服务）

## Capabilities

### New Capabilities

- `embedded-bus`: 基于 topic 的发布/订阅/取消订阅消息总线，支持通配符匹配和消息过滤
- `sparkplug-codec`: Sparkplug B v1.0 topic 解析、payload 编码（protobuf）、NBIRTH/NDEATH/DDATA 生命周期消息
- `mqtt-client`: MQTT 5.0 客户端封装，支持连接/断开/重连/订阅/发布，基于 Paho MQTT C++ 库
- `tag-service`: Tag 注册中心、值存储、查询 API（REST + 嵌入式总线通知），支持标签元数据管理

### Modified Capabilities

*(No existing capabilities have requirement changes — all are new.)*

## Impact

- `src/messaging/`: HyEmbeddedBus API 扩展（新增 subscribe/unsubscribe/topicMatch），不影响现有 `onBusMessage` 监听接口
- `src/tags/`: HyTagService 新增 `requestTags`/`registerTag` 等 API
- `services/hy-tag-service/`: 从 `.gitkeep` 变为完整 C++20 服务（CMake target + main + REST API）
- `cmake/Dependencies.cmake`: 增加 Paho MQTT C++ 依赖
- 测试：`tests/messaging/` 和 `tests/tags/` 新增测试目录
