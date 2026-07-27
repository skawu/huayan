# Services Legacy Archive

本目录存放已从 Huayan 目标态微服务构建中迁出的**旧式/历史**服务源码，仅作代码保全与追溯，**不参与构建**（无 `add_subdirectory` 引用）。

迁移依据：`docs/huayan/微服务架构/03-命名规范.md` 的「旧命名迁移原则」与 `04-目标态微服务清单.md`。

## 归档内容

| 原目录 | 命名风格 | 对应目标态服务 | 归档原因 |
|---|---|---|---|
| `hy-asset-service` | 旧式 `hy-*-service` | `hy-service-engineering-asset` | 含 `AssetCatalogProvider` 真实实现；新 `hy-service-engineering-asset` 已有独立 `AssetServiceImpl`/`AssetRepository`，二者职责重叠，旧实现暂存待合并 |
| `hy-adapter-mqtt-bridge-service` | 旧式 `hy-*-service` | `hy-service-adapter-mqtt` | 含 `HyMqttBridgeService` 真实实现；新 `hy-service-adapter-mqtt` 已有独立实现，旧实现暂存待合并 |

## 处理原则

- 当对应目标态服务的实现成熟后，应将本目录中的独有逻辑合并进 `../hy-service-*`，随后删除本归档。
- 不得在本目录新增功能；新功能只进目标态 `hy-service-{类别}-{名称}`。
- 第三方依赖已统一以 submodule 形式置于仓库根 `thirdpart/`（见根 `.gitmodules`），原 `third_party/` 已废弃。
