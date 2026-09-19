# Gateway 网关契约

用途：定义协议网关配置、适配器注册、数据映射、入口/出口消息和网关健康状态。

边界：`src/gateways` 暴露进程 API，协议会话由 `services/hy-service-adapter-*` 承载；可复用编排归属 `src/gateways`，协议抽象归属 `src/protocols`，厂商 SDK 细节归属 `src/infrastructure`。

版本策略：协议专用载荷演进不得静默改变公共网关信封格式。

## 文件

- `gateway.schema.json`：最小网关配置契约。
- `examples/basic-gateway.json`：最小网关配置示例。

## 架构链路

```text
schemas/gateway -> src/gateways -> services/hy-service-adapter-*
```
