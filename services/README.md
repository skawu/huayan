# Services

本目录仅承载 Huayan 目标态后台微服务（`hy-service-{服务类别}-{服务名称}`）。
旧式 `hy-*-service` 命名服务已废弃并移出构建；其遗留代码归档于 `services/legacy/`。

命名与边界遵循 `docs/huayan/微服务架构/`（`03-命名规范.md`、`04-目标态微服务清单.md`）。

## 工程域（engineering）
- `hy-service-engineering-project` 工程模型服务
- `hy-service-engineering-asset` 工程资产服务
- `hy-service-engineering-package` 发布包服务
- `hy-service-engineering-deployment` 部署编排服务
- `hy-service-engineering-release` 发布服务

## 治理域（governance）
- `hy-service-governance-version` 版本治理服务

## 运行域（runtime）
- `hy-service-runtime-engine` 运行引擎服务
- `hy-service-runtime-state` 运行状态服务
- `hy-service-runtime-rule` 运行规则服务
- `hy-service-runtime-action` 动作执行服务
- `hy-service-runtime-alarm` 告警状态服务
- `hy-service-runtime-trend` 实时趋势服务
- `hy-service-runtime-binding` 运行绑定服务

## 适配域（adapter，待接入构建）
- `hy-service-adapter-modbus`
- `hy-service-adapter-mqtt`
- `hy-service-adapter-opcua`

## 存储域（storage，待接入构建）
- `hy-service-storage-history`

## 说明
- 可复用业务逻辑属于 `src/`（domain/application/runtime/gateways/storage），不在本目录内实现。
- 工程设计端应用 `hy-designer` 与运行交互端应用 `hy-runtime` 在 `apps/` 下，不在此目录。
- 第三方依赖以 git submodule 形式置于仓库根 `thirdpart/` 目录（见 `.gitmodules`），原 `third_party/` 已废弃。
