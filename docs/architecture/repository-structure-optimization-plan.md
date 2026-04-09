# 仓库结构优化规划

## 当前合理的部分

- `designer/` 与 `runtime/` 已经形成正式产品目标的基本分离
- Runtime 已具备 `templates / components / assets` 的基本结构
- 文档已按 architecture / design / product / validation 分层
- 正式入口与 `qml.exe` smoke-test 路径已经文档化区分

## 当前不合理的部分

- `src/` 仍然承担过多 Designer 活跃 QML 责任
- `RuntimeProjectScene.qml`、`DesignerShell.qml` 仍偏大
- 顶层 `qml/` 和顶层 `assets/` 仍然归属不清
- `resources.qrc` 仍偏总装式，而不是更清晰的模块式组织

## 推荐目标层级

- `designer/`
  - `src/`
    - Designer C++ 启动
  - `qml/`
    - Designer 正式 QML 根与 helper
- `runtime/`
  - `src/`
    - Runtime C++ 启动
  - `components/`
    - Runtime 页面构成块
  - `templates/`
    - Runtime 页面模板
  - `assets/`
    - Runtime 正式资源
- `shared/`
  - 真正共享的 QML / C++ / 资源

## 建议迁移项

### 已落地

- `DesignerInfoCard.qml`
  - 已从 `src/components/` 迁到 `designer/qml/components/`
- `DesignerPresetStatusCards.qml`
  - 已在 `designer/qml/components/` 落地
  - 承接 `DesignerShell.qml` 中的预设状态说明卡片区
- `RuntimeValidationStage.qml`
  - 已在 `runtime/components/` 落地
  - 承接 `RuntimeProjectScene.qml` 中的验证态舞台块

### 下一步建议迁移

- 从 `DesignerShell.qml` 继续抽离：
  - 模板入口区
  - 资源浏览区
  - 预设参数区
- 从 `RuntimeProjectScene.qml` 继续抽离：
  - 模板分发/页面选择 helper
  - overlay / 辅助面板区

## 建议拆分项

- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - 继续抽离重复面板与参数区
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
  - 继续抽离模板分发和验证态辅助逻辑
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
  - 后续再处理重复 helper UI

## 建议重命名或退役项

- 顶层 `qml/`
  - 建议后续明确标记为 `legacy/demo` 或逐步退役
- 顶层 `assets/`
  - 建议后续按 runtime/shared/demo 重新归属

## 目录动作建议

### 保留

- `designer/`
- `runtime/`
- `shared/`
- `docs/`

### 收口

- `src/`
  - 继续作为临时 Designer QML 根，但要持续减负
- `docs/validation/`
  - 继续推进 active / archive 归档

### 后续处理

- `qml/`
- 顶层 `assets/`
- 归属不清的 demo/example 目录

## 优先级

### P0

- 继续拆 `DesignerShell.qml`
- 继续拆 `RuntimeProjectScene.qml`
- 继续统一正式入口与 smoke-test 入口表述
- 继续把 Designer helper 迁到 `designer/qml/components/`

### P1

- 推进 `src/` 向 `designer/qml/` 的正式根迁移
- 推进 Runtime 更清晰的模块化收口
- 推进资源正式归属收口

### P2

- 处理顶层 `qml/`
- 处理顶层 `assets/`
- 进一步减少历史遗留路径

## 本轮新增规划结论

- 中文主文档规则已开始真正落地到活跃架构文档
- Runtime 侧拆分已从文档规划进入真实落地阶段
- 下一轮工程化收口应优先继续拆：
  - `DesignerShell.qml` 的资源浏览或模板入口块
  - `RuntimeProjectScene.qml` 的模板分发 helper