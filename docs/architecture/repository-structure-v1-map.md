# 华颜 V1 仓库结构映射

## 1. 正式活跃路径
- `designer/qml/`：Designer 正式活跃 QML 根。
- `runtime/qml/`：Runtime 正式活跃 QML 根。
- `shared/`：Designer/Runtime 共用代码、元数据、共享令牌、公共资源。
- `tools/product/`：本地构建、产品流水线、交付链。
- `tools/validation/`：smoke、regression、encoding check。

## 2. 样例与回归
- `examples/projects/regression/`：正式回归样例。
- `examples/projects/`：后续可再细分为 regression / demo / experimental，本轮先把正式回归样例收口到 `regression/`。

## 3. 本轮真实收口
1. 正式回归样例迁入 `examples/projects/regression/`。
2. `IndustrialOverviewSummaryRail`、`IndustrialOverviewBottomSummary` 迁入 `runtime/qml/components/overview/`。
3. `tools/validation/regression/Invoke-MvpRegression.ps1` 成为正式 regression 实现，顶层保留兼容 wrapper。

## 4. 当前边界
- `src/DesignerShell.qml`、`runtime/RuntimeShell.qml`：兼容壳仍存在，但正式活跃 root 已在 `designer/qml/app/` 与 `runtime/qml/app/`。
- `tools/product/` 不负责细粒度 smoke，本轮只做构建/流水线/交付入口。
- `tools/validation/` 只负责验证，不承载产品构建逻辑。

## 5. 下一步
1. 继续把活跃组件从历史路径迁到正式 QML 根附近。
2. 继续压缩兼容壳职责。
3. 继续清晰区分正式样例、回归样例、实验样例。
