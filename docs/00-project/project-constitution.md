# Huayan Project Constitution

> Status: canonical
> Source: `docs/00-project/documentation-index.md`

# Huayan Project Constitution

## 1. 目的

本文档是 Huayan 的项目宪章，用于保证任何负责人、AI 执行者、设计者或开发者接手后，项目长期方向不漂移。

## 2. 不可漂移原则

### 2.1 Qt / QML 主线不可漂移

Huayan 主线技术栈固定为：

- Qt 6.8.3
- QML
- CMake
- C++
- Qt 风格 Industrial Design System

不允许把 Designer 或 Runtime 主线改为 Web、Electron、React、Vue 或浏览器壳。

### 2.2 Runtime First 不可漂移

Huayan 的最终产品价值在 Runtime。

Designer 是工程模型编辑器，Runtime 是工业运行空间。

不允许把 Huayan 退化为配置工具或后台管理系统。

### 2.3 模型驱动不可漂移

Huayan 的核心模型包括：

- DataFlow
- EventFlow
- ProtocolAdapter
- AlarmState
- TrendService
- RuntimeGraph
- SceneGraph
- ServiceGraph

任何功能必须回到工程模型和运行模型中，不能形成孤立 UI 逻辑。

### 2.4 工业可信度不可漂移

Huayan 必须看起来、运行起来、表达起来都像真实工业系统。

工业可信度优先于普通后台美观。

### 2.5 禁止后台化不可漂移

禁止把 Huayan 做成：

- 深色后台管理系统
- 控件堆叠式工业页面
- 技术 Demo 风格页面
- 低可信度仿真页面

### 2.6 煤矿优先不可遗忘

煤矿是 Huayan 当前优先行业方向。

综采、综掘、皮带、泵站、配电、视频融合和应急通信，是 Huayan 工业可信度与差异化的重要来源。

### 2.7 GitHub 是事实源

任何负责人接手时必须以 GitHub 当前状态为准：

- latest main
- open PR
- open Issue
- CI 状态
- remote branches
- Project Brain

聊天历史不是事实源。

## 3. 负责人接手要求

新负责人必须先读：

1. `docs/05-ai-project-os/new-chat-handoff.md`
2. `docs/project-brain/project-constitution.md`
3. `docs/project-brain/current-state.md`
4. `docs/project-brain/product-philosophy.md`
5. `docs/project-brain/industrial-visual-strategy.md`
6. `docs/04-development/pr-merge-gate.md`

## 4. 修改宪章规则

修改本宪章必须单独创建 PR，并说明：

- 修改原因
- 影响范围
- 是否改变 Qt/QML 主线
- 是否改变 Runtime First
- 是否改变模型驱动方向
- 是否影响煤矿优先战略

未经项目负责人明确确认，不得修改不可漂移原则。
