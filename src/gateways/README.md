# Gateway Core 网关核心

`src/gateways` 保存可复用的网关编排、协议接入、数据映射和消息桥接抽象。

网关进程入口**尚未**由单一服务承载：原记录的 `services/hy-gateway-service` 路径并不存在（`#2836` D58 取证更正）；当前协议接入进程为 `services/hy-service-adapter-*`。协议 SDK 集成必须位于 `src/protocols` 与 `src/infrastructure` 边界之后。现有网关实现继续保留，后续专项任务再对齐 `hy_gateway_core`。

Targets：`hy_gateway_core` 和现有 `hy_gateway`。
