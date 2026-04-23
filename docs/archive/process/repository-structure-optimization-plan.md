# 仓库结构优化规划

## 当前合理的部分

- `designer/` 与 `runtime/` 已经形成正式产品目标目录
- Runtime 已具备 `templates / components / assets` 的基础分层
- 文档目录已分为 `architecture / design / product / validation`
- 正式入口与 `qml.exe` smoke-test 的概念已经分离

## 当前不合理的部分

- `src/` 仍然承担过多 Designer 活跃 QML 责任
- `DesignerShell.qml`、`RuntimeProjectScene.qml` 仍偏大
- 顶层 `qml/` 和顶层 `assets/` 归属不清
- `resources.qrc` 还偏总装式收录

## 推荐优化后的目录层级

- `designer/`
  - `src/`
  - `qml/components/`
- `runtime/`
  - `src/`
  - `components/`
  - `templates/`
  - `assets/`
- `shared/`
  - `components/`
  - `resources/`

## 已完成的真实动作

- `DesignerInfoCard.qml` 已迁到 `designer/qml/components/`
- `DesignerPresetStatusCards.qml` 已迁到 `designer/qml/components/`
- `DesignerTemplateEntryPanel.qml` 已迁到 `designer/qml/components/`
- `RuntimeValidationStage.qml` 已迁到 `runtime/components/`
- `RuntimeSceneViewport.qml` 已迁到 `runtime/components/`
- 监控类 SVG 已收口到 `runtime/assets/icons/monitoring/`
- `ProjectDocument / BindingModel / ActionModel` 已落到 `shared/core/project/`
- `ComponentMetadata / ComponentMetadataRegistry` 已落到 `shared/core/metadata/`

## 建议迁移的文件

- 继续从 `src/DesignerShell.qml` 迁出：
  - 资源浏览区
  - 预设参数区
- 继续从 `runtime/RuntimeProjectScene.qml` 迁出：
  - 模板分发 / 页面选择 helper
  - overlay / 辅助面板区
- 继续把工程模型读写从散落控制器逻辑收口到 `shared/core/project/`
- 逐步让组件元数据从代码入口走向实际接入点

## 建议拆分的文件

- `src/DesignerShell.qml`
- `runtime/RuntimeProjectScene.qml`
- `runtime/RuntimeShell.qml`
- `runtime/templates/IndustrialProcessTemplate.qml`

## 建议重命名或退役的路径

- 顶层 `qml/`
  - 后续标记为 `legacy/demo` 或退役
- 顶层 `assets/`
  - 后续按 `runtime/shared/demo` 重新归属

## 目录保留 / 合并 / 收口建议

### 保留

- `designer/`
- `runtime/`
- `shared/`
- `docs/`

### 收口

- `src/`
  - 继续作为 Designer 临时 QML 根，但不再扩张
- `docs/validation/`
  - 按 active / archive 继续归档

### 后续处理

- `qml/`
- 顶层 `assets/`

## 优先级

### P0

- 继续拆 `DesignerShell.qml`
- 继续拆 `RuntimeProjectScene.qml`
- 继续把 Designer 活跃 helper 迁到 `designer/qml/components/`
- 继续统一正式入口与 smoke-test 文档口径
- 让 `ProjectDocument` 接入 Designer / Runtime 主读写链

### P1

- 推进 `src/` 到 `designer/qml/` 的正式根迁移
- 推进 Runtime 更清晰的 QML root 设计
- 推进 `resources.qrc` 模块化收录

### P2

- 处理顶层 `qml/`
- 处理顶层 `assets/`
- 收口历史 demo / example / legacy 路径
