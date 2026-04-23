# 仓库结构审计

## 审计范围

本审计覆盖以下活跃或关键路径：

- 仓库顶层目录
- `src/`
- `designer/`
- `runtime/`
- `runtime/components/`
- `runtime/templates/`
- `runtime/assets/`
- `docs/`
- 关键 QML Shell / Template / Component / Preset 文件
- 关键 C++ 入口文件

## 顶层目录作用

### 正式产品路径

- `designer/`
  - Designer 正式产品目录
- `runtime/`
  - Runtime 正式产品目录
- `shared/`
  - 共享组件和资源

### 当前活跃但具有临时性质

- `src/`
  - 当前仍承载 Designer 活跃 QML 根，但这是迁移中的临时状态

### 文档与验证材料

- `docs/`
  - 架构、设计、产品推进与验证材料

### 历史遗留或归属不清

- `qml/`
  - 非正式产品根，后续应标记为 legacy/demo 或退役
- `assets/`
  - 顶层资源归属不清

## 关键子目录作用

### Designer 侧

- `designer/src/`
  - Designer C++ 启动与控制器
- `designer/qml/components/`
  - Designer 已迁移的小块组件
- `src/components/`
  - 旧的临时 helper 位置，不应继续增长

### Runtime 侧

- `runtime/src/`
  - Runtime C++ 启动
- `runtime/components/`
  - Runtime 页面构成块
- `runtime/templates/`
  - Runtime 页面模板
- `runtime/assets/`
  - Runtime 正式资源

### 文档侧

- `docs/architecture/`
  - 工程结构、入口、命名、拆分与平台骨架
- `docs/design/`
  - 产品视觉基线与工业语义规则
- `docs/product/`
  - P0 页面推进和收口文档
- `docs/validation/`
  - 验证材料与归档

## 关键文件作用

### 正式入口

- `designer/src/designer_entry.cpp`
  - Designer 正式 C++ 入口
- `runtime/src/main.cpp`
  - Runtime 正式 C++ 入口
- `src/DesignerShell.qml`
  - 当前 Designer 正式 QML Shell
- `runtime/RuntimeShell.qml`
  - Runtime 正式 QML Shell

### 活跃大文件

- `src/DesignerShell.qml`
  - 仍然过大，已开始拆分但还需继续处理模板入口区、资源浏览区、参数区
- `runtime/RuntimeProjectScene.qml`
  - 仍然过大，已开始拆分验证态与场景视口，但后续仍需拆分模板分发 helper
- `runtime/RuntimeShell.qml`
  - 入口仍偏厚，后续再处理
- `runtime/templates/IndustrialProcessTemplate.qml`
  - 仍是偏大的活跃模板

### 已完成真实迁移的小块

- `designer/qml/components/DesignerInfoCard.qml`
- `designer/qml/components/DesignerPresetStatusCards.qml`
- `designer/qml/components/DesignerTemplateEntryPanel.qml`
- `runtime/components/RuntimeValidationStage.qml`
- `runtime/components/RuntimeSceneViewport.qml`

## 分类结论

### 合理部分

- `designer/` 和 `runtime/` 已经形成正式产品目标目录
- Runtime 已有 `components / templates / assets` 基础分层
- 文档目录已按 `architecture / design / product / validation` 分层
- `shared/core/project/` 已成为工程模型代码骨架的正式落点
- `shared/core/metadata/` 已建立组件元数据入口

### 不合理部分

- `src/` 仍承担过多 Designer 活跃 QML 责任
- `DesignerShell.qml` 与 `RuntimeProjectScene.qml` 仍偏大
- 顶层 `qml/` 与顶层 `assets/` 归属不清
- `resources.qrc` 还没有完全模块化

### 需要迁移 / 拆分 / 重命名 / 退役

- 继续把 Designer 小块迁到 `designer/qml/components/`
- 继续从 `RuntimeProjectScene.qml` 中拆分场景辅助逻辑
- 继续把工程模型相关代码稳定收口在 `shared/core/project/`
- 后续把顶层 `qml/` 标记为 `legacy/demo`
- 后续继续收口顶层 `assets/`
