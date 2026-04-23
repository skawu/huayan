# 华颜开发者快速上手

## 1. 正式入口

- Designer C++ 入口：`designer/src/designer_entry.cpp`
- Designer QML root：`qrc:/designer/qml/app/HyDesignerApp.qml`
- Runtime C++ 入口：`runtime/src/main.cpp`
- Runtime QML root：`qrc:/runtime/qml/app/HyRuntimeApp.qml`

## 2. 正式目录

- Designer：`designer/qml/app/`、`designer/qml/components/`
- Runtime：`runtime/qml/app/`、`runtime/qml/components/`、`runtime/templates/`
- Shared：`shared/core/`、`shared/qml/theme/`
- Samples：`examples/projects/v1/`、`examples/projects/regression/`
- Tools：`tools/product/`、`tools/validation/`

## 3. 新开发者最小路径

1. 先阅读 `docs/product/v1-commercial-scada-definition.md`
2. 再阅读 `docs/architecture/technical-architecture-v1.md`
3. 再阅读 `docs/developer/v1-build-run-package-guide.md`
4. 本地构建优先使用 `tools/product/Invoke-LocalBuild.ps1`
5. 产品流水线优先使用 `tools/product/Invoke-ProductPipeline.ps1`
6. 所有验证统一从 `tools/validation/` 进入，不要手拼零散命令

## 4. 样例工程

- 正式 V1 样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- 回归样例：`examples/projects/regression/mvp-configuration-loop.huayan.json`
