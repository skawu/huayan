# Storage Core 存储核心

`src/storage` 定义对象存储、本地存储和历史数据持久化边界。

存储接口归属 `hy_storage_core`，具体后端归属面向基础设施的子目录。现有 RustFS 集成保持在 `src/storage/rustfs`，后续专项任务再与本层接口对齐。

Target：`hy_storage_core`。
