# hy-gateway-service

标准协议网关服务入口。

本目录只负责网关进程启动、配置、API 暴露和适配器注册。网关编排归属 `src/gateways`，协议契约与第三方适配归属 `src/protocols` 和 `src/infrastructure`。
