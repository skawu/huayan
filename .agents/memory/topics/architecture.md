# 架构与依赖

> 稳定架构事实。最后更新：2026-08-05（07-25~08-05 日志整合补全）

## 服务与模块

- 13 个 hy-service-* 微服务。
- Designer V0.1 离线优先，C++ 桥接层嵌入 ProjectRepository + AssetRepository。

## 第三方依赖（dependence/ 子模块）

- 当前权威依赖（dependence/）：libmodbus / spdlog / paho.mqtt.c（**C API，paho.mqtt.cpp 已移除**）/ open62541 client / rapidjson（JSON 统一 rapidjson）。
- 依赖锁已加入 open62541；rapidjson vendored 旧版在 GCC 15 下 `template-body` 警告升为错误，需 `-Wno-error=template-body`。
- **目录演进（消歧）**：历史曾用 `third_party/`→`thirdpart/`，当前权威路径 = `dependence/`，旧名已废弃，勿在新代码引用。

## 资产 / 组件真源（架构边界）

- 三套互不相通来源：(A) `src/application/.../IndustrialAssetCatalog.h` 半孤儿；(B) JSON 资产 `assets/primitives/industrial-assets/`；(C) `ComponentMetadataRegistry` + `WidgetMetaRegistry` 是真正驱动 UI 的真源。启动链经 `loadBuiltinAssetCatalog()` 由 B→C 接入。
- 组件渲染分发器：`RuntimeComponentHost.qml` / `DesignerComponentHost.qml` 按 `runtimeEntry` uri 动态 `Loader`；新增组件只改 JSON+QML，不需改渲染层。
- 资产 catalog 查找路径顺序：qrc → `HUAYAN_ASSET_CATALOG_DIR` 环境变量 → 文件系统。
- 工程 schema 权威源：运行时实际用根目录 `schemas/project.schema.json`（非 `docs/.../project-model.schema.json`）。
- 源码布局：`src/domain`、`src/application` 仅头文件（类型/契约）无 .cpp；`src/storage`、`src/common` 有实现。

## 原生构建入口体系（PR #1194 后）

- 入口：`build.cmd` / `build.sh` / `CMakePresets.json` / `cmake/scripts/HuayanBuild.cmake` / `cmake/scope-targets.cmake`；Python 编排器已废弃。
- 六 Scope：runtime-minimal / designer / desktop-core / backend-local / gateway-dev / full-platform；preset 三维 3×2×6=36。
- **`huayan_apply_scope` 语义**：会无条件 reset 所有 `HUAYAN_BUILD_*` 为 OFF，Scope 内需显式重开（如 desktop-core/full-platform 补 `HUAYAN_BUILD_MQTT ON`）；在 `scopes.json` 设开关会被覆盖、无效。
- `CMakeUserPresets.json` 是旧 Python 编排器生成物，已随原生入口迁移废弃，不应恢复。

## MQTT / 总线架构约束

- HyEmbeddedBus / MqttDataBridge：注册表加 `std::mutex`，publish 锁内快照 listener、锁外回调；连接态唯一源 = `setPrimarySourceName()`，仅主源 + `kind=="mqtt"` 才改 connected。
- 外部质量码仅 0/1/2/64/192；`spBv1.0/` → `UnsupportedEncoding`（Sparkplug B 明确不支持）。

## Designer 工作区↔页面映射基线

- 7 工作区 / 23 页面（project P01-06 / model P07-09 / screen P10-12 / data P13-15 / logic P16-18 / run P19-21 / publish P22-23）；P00 仅 UI fallback，不在 catalog/pageIds()。

## 链接策略（动态优先，PR #967）

- BUILD_SHARED_LIBS 默认 ON；核心层 SHARED + generate_export_header。
- Qt UI 依赖独立 `src/uibridge/`；install DLL 到 bin。
- MSVC `WINDOWS_EXPORT_ALL_SYMBOLS` 对 QObject `staticMetaObject` 有盲区，须逐类 export 宏。

## 配置加载器（PR #908）

- `ServiceConfig.h`：env 为主 + `HUAYAN_CONFIG_FILE` JSON 覆盖。
- 引用 foundation 头须显式 link hy_foundation。

## Schema 约束

- rapidjson 仅 draft-04，`$defs`/`$ref` 不支持（SchemaDocument 构造失败会 abort()）。
- SchemaRegistry 降级为 required 字段检查。
