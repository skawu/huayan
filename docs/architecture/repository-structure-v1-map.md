# 华颜 V1 仓库结构地图

## 1. 目标

这份地图只回答三件事：

1. 哪些目录已经是 V1 的正式主路径
2. 哪些目录只是兼容保留路径
3. 下一轮应该优先迁什么

## 2. 已正式路径

### 2.1 Designer

- `designer/src/`
- `designer/qml/app/`
- `designer/qml/components/`

说明：

- `designer/src/` 承担 C++ 入口与桥接控制器
- `designer/qml/app/` 承担正式 QML app root
- `designer/qml/components/` 承担可持续拆壳后的活跃区块

### 2.2 Runtime

- `runtime/src/`
- `runtime/qml/app/`
- `runtime/qml/components/base/`
- `runtime/qml/components/phase2/`
- `runtime/qml/components/overview/`
- `runtime/qml/components/video/`
- `runtime/qml/components/legacy/`
- `runtime/qml/theme/`
- `runtime/templates/`

说明：

- `runtime/qml/components/legacy/` 虽然名字带 legacy，但已经是当前承接旧工业组件迁移的正式过渡目录
- `runtime/components/` 不再是主路径

### 2.3 Shared / Core

- `shared/core/project/`
- `shared/core/metadata/`
- `shared/designtokens/`

### 2.4 样例与工具

- `examples/projects/regression/`
- `examples/projects/v1/`
- `examples/projects/experimental/`
- `tools/product/`
- `tools/validation/`
- `tools/validation/core/`
- `tools/validation/smoke/`
- `tools/validation/regression/`

## 3. 兼容保留路径

- `src/DesignerShell.qml`
- `runtime/RuntimeShell.qml`

说明：

- 这两条路径仍保留入口兼容价值
- 但都不应继续承载新的大块活跃实现

## 4. 待退役路径

- `runtime/components/`
- `src/` 下除兼容壳外的历史 QML 路径

约束：

- `runtime/components/` 从现在开始只减不增
- `src/` 只允许继续拆出，不允许回填新的活跃区块

## 5. 本轮 PR-BM 的真实结构收口

### 5.1 Designer 壳层继续缩薄

本轮已拆出并接入正式路径：

- `designer/qml/components/DesignerHeaderToolBar.qml`
- `designer/qml/components/DesignerSideNavPanel.qml`
- `designer/qml/components/DesignerStatusBar.qml`

`src/DesignerShell.qml` 不再内联头部栏、侧边导航和状态栏实现。

### 5.2 Runtime 活跃链路继续摆脱旧路径

本轮已迁移：

- `runtime/components/IndustrialMetricCard.qml`
  - → `runtime/qml/components/legacy/IndustrialMetricCard.qml`
- `runtime/components/IndustrialSummaryStrip.qml`
  - → `runtime/qml/components/legacy/IndustrialSummaryStrip.qml`

同时：

- `IndustrialOverviewTemplate.qml`
- `IndustrialDetailTemplate.qml`
- `IndustrialVideoTemplate.qml`
- `IndustrialProcessTemplate.qml`

已开始改为优先使用 `LegacyComponents`，不再直接从旧 `runtime/components/` 拉这两个组件。

### 5.3 导入链稳定化推进

本轮继续统一：

- `runtime/qml/components/legacy/qmldir`
- `runtime/qml/components/overview/qmldir`
- `runtime/qml/components/video/qmldir`

并让 overview / video 活跃组件继续优先走 `../../legacy` 或同层 `qmldir`，减少深层相对路径范围。

### 5.4 正式 V1 样例不再占位

正式样例路径：

- `examples/projects/v1/huayan-v1-baseline.huayan.json`

该样例已经明确 3 张 P0 页角色，并保留结构化 `bindingModels` / `actionModels`。

## 6. 哪些路径已经成为主路径

1. `designer/qml/components/` 已经成为 Designer 拆壳主路径
2. `runtime/qml/components/legacy/` 已经成为 Runtime 历史工业组件的正式过渡主路径
3. `examples/projects/v1/` 已经成为正式 V1 样例主路径
4. `tools/validation/regression/` 已经成为回归实现主路径

## 7. 哪些兼容/legacy 路径仍在拖慢 V1 交付

1. `src/DesignerShell.qml` 仍然过大
2. `runtime/components/` 仍残留一批活跃旧组件
3. 部分模板仍需要通过兼容层才能跑通，不是最终稳定模块边界

## 8. 下一轮迁移优先级

1. 继续从 `src/DesignerShell.qml` 拆 Inspector / 资源区 / 左侧主面板
2. 继续迁移 `runtime/components/IndustrialEventList.qml`、`IndustrialTrendPanel.qml`、`IndustrialStatusLight.qml` 等高频组件
3. 继续把正式 V1 样例接入更明确的验证链，避免只在 Runtime 临时命令下验证
