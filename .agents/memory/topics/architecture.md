# 架构与依赖

> 稳定架构事实。最后更新：2026-08-04（自 `.codebuddy/memory/MEMORY.md` 迁入）

## 服务与模块

- 13 个 hy-service-* 微服务。
- Designer V0.1 离线优先，C++ 桥接层嵌入 ProjectRepository + AssetRepository。

## 第三方依赖（dependence/ 5 子模块）

- libmodbus / spdlog / paho.mqtt.c / open62541 client / rapidjson（JSON 统一 rapidjson）。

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
