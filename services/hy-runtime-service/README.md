# hy-runtime-service

标准 Runtime 服务入口，通过 `hy_runtime_core` 加载工程并启动可复用运行上下文。

本目录只负责进程启动、配置加载、API 暴露和生命周期装配。运行调度与业务行为归属 `src/runtime`、`src/application` 和 `src/domain`。
