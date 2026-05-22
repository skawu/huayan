# 华颜 V1 仓库正式结构地图

## 1. 已正式生效的目录

- `designer/src/`：Designer C++ 正式入口
- `designer/qml/app/`：Designer 正式 QML root
- `designer/qml/components/`：Designer 活跃组件主路径
- `runtime/src/`：Runtime C++ 正式入口
- `runtime/qml/app/`：Runtime 正式 QML root
- `runtime/qml/components/base/`
- `runtime/qml/components/common/`
- `runtime/qml/components/overview/`
- `runtime/qml/components/process/`
- `runtime/qml/components/video/`
- `runtime/qml/components/phase2/`
- `runtime/templates/`
- `shared/core/`
- `shared/qml/theme/`
- `shared/resources/`
- `examples/projects/regression/`
- `examples/projects/v1/`
- `examples/projects/experimental/`
- `tools/product/`
- `tools/validation/`

## 2. 本轮已清除的废弃目录

- `src/`
- `src/components/`
- `runtime/components/`
- `runtime/qml/components/legacy/`
- `shared/components/`
- `shared/designtokens/`
- `qml/`
- `tests/`

## 3. 本轮已清除的废弃文件

- `designer/InfoDialog.qml`
- `examples/BasicComponentsExample.qml`
- `examples/component_usage_example.qml`
- `examples/IndustrialComponentsExample.qml`
- `examples/MainExample.qml`
- `examples/ThreeDComponentsExample.qml`
- `examples/WaterTreatmentSystemExample.qml`

## 4. 最终结构结论

- 仓库中不再保留仅为过渡存在的 `legacy` 或 `deprecated` 路径。
- 活跃实现全部落在正式 Designer / Runtime / Shared / Examples / Tools 路径内。
- `HyDesignerApp.qml`、`HyDesignerWindow.qml`、`HyRuntimeApp.qml`、`HyRuntimeWindow.qml`、`HyRuntimeScene.qml` 已成为正式主入口体系。

## 5. 命名体系现状

- Runtime 公共活跃组件已开始向 `Hy*` 收口：
  - `HyAlarmTable`
  - `HyMetricCard`
  - `HyPageHeader`
  - `HyPanelSurface`
  - `HyStatusCard`
  - `HyStatusLight`
  - `HySummaryStrip`
- 正式入口与共享令牌也已进入 `Hy*` 命名体系。

## 6. 后续非阻断收口点

- 元数据里的组件 kind 仍保留 `Industrial*` 兼容名，后续继续向统一品牌命名迁移。
- 设计器侧组件命名后续继续推进 `Hy*` 收口，但不影响当前正式目录结构完成。
