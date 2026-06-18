# hy-storage-service

标准存储服务入口。

本目录只负责进程启动、配置、API 暴露和后端选择。存储契约归属 `src/storage`，具体持久化与对象存储适配归属 `src/infrastructure` 或受控存储子模块。
