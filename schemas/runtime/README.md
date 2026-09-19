# Runtime 运行时契约

用途：定义运行时启动、工程加载、生命周期、健康状态和执行上下文状态契约。

边界：`services/hy-service-runtime-engine` 暴露本契约；调度与运行行为归属 `src/runtime` 和 `src/application`。

版本策略：消费者必须能够协商或拒绝不支持的主版本。Runtime 内部 C++ 类型默认不是公开契约。

## 文件

- `runtime-session.schema.json`：运行时会话最小状态契约。
- `examples/basic-session.json`：运行中会话示例。

## 架构链路

```text
schemas/runtime
  -> src/runtime/session
  -> services/hy-service-runtime-engine
```

Runtime 契约描述外部可见状态，不暴露内部调度实现细节。
