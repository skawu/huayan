# Storage 存储契约

用途：定义对象存储、历史持久化、保留策略、查询、快照和存储健康状态契约。

边界：`services/hy-service-storage-history` 暴露进程 API；接口归属 `src/storage`；具体后端与第三方客户端归属 `src/infrastructure` 或已复核的存储子目录。

版本策略：存储实现细节保持私有；公开标识、查询语义和保留行为必须遵循显式契约版本。

## 文件

- `storage.schema.json`：最小存储项契约。
- `examples/basic-storage-item.json`：最小存储项示例。

## 架构链路

```text
schemas/storage -> src/storage -> services/hy-service-storage-history
```
