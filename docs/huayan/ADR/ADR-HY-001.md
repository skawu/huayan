# ADR-HY-001: JSON 资产作为组件/套件/模板的单一真源

- 状态：已采纳（2026-07-25）
- 决策人：PO Proxy / 架构复核

## 背景

代码探查发现项目存在三套互不连通的组件/资产真源：

1. C++ 资产目录 `src/application/include/huayan/application/assets/IndustrialAssetCatalog.h`（`registerBuiltinIndustrialAssets`）——半孤儿，有解析器 `BuiltinRuntimeAssets` 但未接入 App 启动链；
2. C++ 组件元数据注册表 `ComponentMetadataRegistry` / `WidgetMetaRegistry`（`src/common/core/metadata/componentmetadata.cpp`、`src/common/core/widgets/widgetmetaregistry.cpp`）——**真正驱动 Designer/Runtime UI 的真源**；
3. JSON 资产 `assets/primitives/industrial-assets/`（catalog.json + components/kits/templates）——**孤儿**，仅有 CLI 工具 `AssetCatalogProvider` 读取，不进入任何 App。

开发计划原诊断的"双真源"并不完整：实际阻断点是 C++ 注册表(2)与 JSON(3)之间没有任何桥接，且 (1) 与 (3) 字段体系不同（`runtimeEntryUri` vs `runtimeEntry`、`AssetRegistry` vs `ComponentMetadataRegistry`）。

## 决策

- JSON 资产目录（`assets/primitives/industrial-assets/`）为组件、套件、模板的**唯一权威来源**。
- `ComponentMetadataRegistry` 与 `WidgetMetaRegistry` 在 App 启动期通过新增的 `loadBuiltinAssetCatalog()` 从 JSON 加载，并**覆盖**同名 C++ 内置注册（`registerMetadata` 以 type 为键，后写覆盖）。
- 资源加载优先级（实现见 `assetCatalogCandidates()`）：
  1. qrc 编译资源 `qrc:/assets/primitives/industrial-assets`（已在 `resources.qrc` 注册 JSON 资产）；
  2. 环境变量 `HUAYAN_ASSET_CATALOG_DIR`；
  3. 文件系统相对路径候选（基于 `applicationDirPath` 逐级上溯）。
- 后续废弃 `IndustrialAssetCatalog.h` 中与 JSON 重复的硬编码定义（(1) 降为待删除），避免双真源回归。

## 后果

- 新增组件类型只需：改 JSON 资产 + 新建 QML 两处，**不再改 C++**。
- 通用渲染器（`RuntimeComponentHost` / `DesignerComponentHost` 按 `runtimeEntry` 动态 `Loader`）天然支持新组件，无需改动。
- 已接通的 JSON 资产经 `resources.qrc` 编译进二进制，加载可靠。
