# 仓库结构审计

## 审计范围

本审计覆盖以下活跃范围：

- 仓库顶层目录
- `src/`
- `designer/`
- `runtime/`
- `runtime/components/`
- `runtime/templates/`
- `runtime/assets/`
- `docs/`
- 关键 QML Shell / Template / Component 文件
- 关键 C++ 入口文件

## 顶层目录作用

### 正式产品路径

- [designer](/f:/workspace/scada/huayan/designer)
  - Designer 正式产品目标目录
- [runtime](/f:/workspace/scada/huayan/runtime)
  - Runtime 正式产品目标目录
- [shared](/f:/workspace/scada/huayan/shared)
  - 共享组件、资源和基础能力

### 当前活跃但临时性较强的路径

- [src](/f:/workspace/scada/huayan/src)
  - 当前 Designer 活跃 QML 根，但长期看只是临时路径

### 文档与验证材料

- [docs](/f:/workspace/scada/huayan/docs)
  - 架构、设计、产品推进与验证材料

### 支持与验证路径

- [tests](/f:/workspace/scada/huayan/tests)
  - 自动化测试
- [tools](/f:/workspace/scada/huayan/tools)
  - 开发支持工具
- [examples](/f:/workspace/scada/huayan/examples)
  - 示例与演示材料

### 历史遗留或归属不清路径

- [qml](/f:/workspace/scada/huayan/qml)
  - 非当前正式产品根，属于待收口路径
- [assets](/f:/workspace/scada/huayan/assets)
  - 顶层资源归属不清
- [schemas](/f:/workspace/scada/huayan/schemas)
  - 与 `docs/schema` 之间仍存在职责交叠

## 关键子目录作用

### Designer 侧

- [designer/src](/f:/workspace/scada/huayan/designer/src)
  - Designer C++ 启动与控制器
- [designer/qml/components](/f:/workspace/scada/huayan/designer/qml/components)
  - Designer 自有 helper QML 新落点
- [src/components](/f:/workspace/scada/huayan/src/components)
  - 原临时 helper 路径，当前已不应继续增长

### Runtime 侧

- [runtime/src](/f:/workspace/scada/huayan/runtime/src)
  - Runtime C++ 启动
- [runtime/components](/f:/workspace/scada/huayan/runtime/components)
  - Runtime 页面构成块
- [runtime/templates](/f:/workspace/scada/huayan/runtime/templates)
  - Runtime 页面模板
- [runtime/assets](/f:/workspace/scada/huayan/runtime/assets)
  - Runtime 正式资源

### 文档侧

- [docs/architecture](/f:/workspace/scada/huayan/docs/architecture)
  - 工程结构、入口、命名、拆分与归属审计
- [docs/design](/f:/workspace/scada/huayan/docs/design)
  - 产品化视觉与语义规则
- [docs/product](/f:/workspace/scada/huayan/docs/product)
  - P0 页面推进与封板文档
- [docs/validation](/f:/workspace/scada/huayan/docs/validation)
  - 验证材料

## 关键文件作用

### 正式入口文件

- [designer/src/designer_entry.cpp](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
  - Designer 正式 C++ 入口
- [runtime/src/main.cpp](/f:/workspace/scada/huayan/runtime/src/main.cpp)
  - Runtime 正式 C++ 入口
- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - 当前 Designer 正式 QML Shell
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
  - Runtime 正式 QML Shell
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
  - Runtime 页面分发与场景组装核心

### 已完成真实迁移的小块

- [designer/qml/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerInfoCard.qml)
- [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)
- [runtime/components/RuntimeValidationStage.qml](/f:/workspace/scada/huayan/runtime/components/RuntimeValidationStage.qml)

### 仍然偏大的活跃文件

- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- [runtime/templates/IndustrialProcessTemplate.qml](/f:/workspace/scada/huayan/runtime/templates/IndustrialProcessTemplate.qml)

## 分类结论

### 正式产品路径

- `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`
- `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`
- `runtime/templates/*`
- `runtime/components/*`
- `runtime/assets/*`

### 开发验证路径

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`
- `docs/validation/*`

### 阶段性历史遗留

- `qml/`
- 顶层 `assets/`
- 部分 `examples/`

## 当前不合理点

- `src/` 仍然同时承担正式 Designer QML 根和临时 helper 落点语义
- `RuntimeProjectScene.qml` 仍然过重，场景组装与验证态辅助仍混在一起
- 顶层 `qml/` 和顶层 `assets/` 仍存在正式归属歧义
- 文档已经开始中文化，但仓库内仍有不少英文主文档尚未完成收口

## 本轮新增审计结论

- 四份活跃架构文档已切换为中文主文档
- `RuntimeProjectScene.qml` 已完成一处真实小拆分：
  - 验证态舞台块迁到 [runtime/components/RuntimeValidationStage.qml](/f:/workspace/scada/huayan/runtime/components/RuntimeValidationStage.qml)
- 下一步应继续优先拆：
  - `DesignerShell.qml` 的模板入口区、资源浏览区或预设参数区
  - `RuntimeProjectScene.qml` 的模板分发或辅助 overlay 区