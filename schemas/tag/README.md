# Tag 变量契约

用途：定义变量标识、值、质量、时间戳、元数据、读写请求和订阅事件。

边界：变量业务语义归属 `src/domain/tag`，流程编排归属 `src/application/tag`；协议与存储映射必须适配本契约，不得重新定义变量语义。

版本策略：值或质量语义变化必须提供兼容性说明并进行主版本复核。

## 文件

- `tag.schema.json`：Tag 数据点交换契约。
- `examples/basic-tag.json`：最小 Tag 快照示例。

## 架构链路

```text
schemas/tag
  -> src/domain/tag
  -> src/application/tag
  -> src/runtime/tag
  -> src/gateways/tag
  -> services/hy-runtime-service
```

本契约只描述跨层交换数据，不承载运行时行为。
