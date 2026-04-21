# 华颜 V1 仓库结构地图

## 1. 当前正式路径
- `designer/src/`：Designer C++ 入口与桥接控制器。
- `designer/qml/app/`：Designer 正式活跃 QML root。
- `designer/qml/components/`：Designer 活跃组件与面板区块。
- `runtime/src/`：Runtime C++ 入口。
- `runtime/qml/app/`：Runtime 正式活跃 QML root 与场景分发辅助。
- `runtime/qml/components/`：Runtime 正式活跃组件目录。
- `runtime/qml/theme/`：Runtime 令牌入口。
- `shared/`：Designer / Runtime 共用核心代码、元数据、共享令牌、公共资源。
- `examples/projects/regression/`：正式回归样例。
- `tools/product/`：本地构建、产品流水线、package 入口。
- `tools/validation/`：smoke、regression、encoding check。

## 2. 兼容保留路径
- `src/DesignerShell.qml`：Designer 兼容壳，仍承载历史实现，但不再视为正式活跃 root。
- `runtime/RuntimeShell.qml`：Runtime 兼容壳，仍保留入口兼容价值。
- `tools/validation/Invoke-MvpRegression.ps1`：顶层兼容 wrapper，正式实现已下沉到 `tools/validation/regression/`。

## 3. 待退役路径
- `runtime/components/`：仍保留大量历史 Runtime 组件，后续按活跃度逐步迁往 `runtime/qml/components/`。
- `examples/projects/` 根目录：只保留目录分层说明，不再混放正式回归样例。
- `src/` 下历史 QML/旧结构：后续继续压缩到 `designer/qml/` 正式路径。

## 4. 本轮真实收口
1. `IndustrialOverviewHeaderSection`、`IndustrialOverviewKpiBand`、`IndustrialOverviewMainRegion` 迁入 `runtime/qml/components/overview/`。
2. `IndustrialVideoP0HeaderSection`、`IndustrialVideoP0WallSection`、`IndustrialVideoP0OperationsRail` 迁入 `runtime/qml/components/video/`。
3. `examples/projects/` 明确拆分为 `regression/`、`v1/`、`experimental/` 三层边界。
4. `resources.qrc`、模板导入路径、`ComponentMetadata.runtimeEntry` 已同步到正式路径。

## 5. examples/projects 边界
- `examples/projects/regression/`：正式回归样例，服务 smoke/regression/pipeline。
- `examples/projects/v1/`：后续正式 V1 交付样例目录。
- `examples/projects/experimental/`：临时或实验性样例目录。

## 6. tools 边界
- `tools/product/`：负责 configure/build/install/package/pipeline 编排。
- `tools/validation/`：负责 smoke、regression、encoding 等验证动作。
- `tools/validation/core/`：验证脚本共用函数与内部辅助。
- `tools/validation/regression/`：正式回归实现。
- `tools/validation/smoke/`：Designer / Runtime 短时验证。

## 7. 下一轮迁移优先级
1. 继续把活跃 Runtime 组件从 `runtime/components/` 下沉到 `runtime/qml/components/`。
2. 继续压缩 `src/DesignerShell.qml` 的历史实现，把活跃区块迁到 `designer/qml/components/`。
3. 给 `examples/projects/v1/` 落正式交付样例，而不是只保留回归样例。
