# UI/UX PR-A Designer Shell

This phase restructures the active Designer shell into a clearer IDE-style workspace without changing the shared project model, save/open flow, or runtime contracts.

本阶段将当前活动的 Designer 外壳重构为更清晰的 IDE 风格工作台，不改变共享工程模型、保存/打开链路和运行时契约。

## Scope

- compact the top header and reduce brand weight
- split the left side into `Activity Bar + Secondary Sidebar`
- turn the center workspace into `Page Tabs + Canvas Toolbar + Canvas + Bottom Panel`
- keep the right side as an inspector-oriented property area
- preserve existing project save/open/page-switch behavior

## 范围

- 收缩顶栏，降低品牌展示占比
- 将左侧拆成 `Activity Bar + Secondary Sidebar`
- 将中间工作区收口为 `Page Tabs + Canvas Toolbar + Canvas + Bottom Panel`
- 保持右侧为面向 inspector 的属性区
- 保留现有工程保存/打开/分页切换行为

## Out Of Scope

- runtime fullscreen refactor
- protocol backends
- binding or action engine rewrites
- project schema changes

## 不在本阶段

- Runtime 全屏化重构
- 协议后端扩展
- binding 或 action 引擎重写
- project schema 变更

## Implementation

- [`designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml)
