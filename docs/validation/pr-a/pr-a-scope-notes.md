# PR-A Scope Notes

## 中文

### 1. PR-A 原目标

PR-A 的原目标是 Designer 纯 UI 架构重构，也就是把 [`src/designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml) 从偏产品展示的工业大屏外壳，重构成更接近 IDE 的六区工作台：

- 顶栏收缩
- 左侧 `Activity Bar + Sidebar`
- 中央 `Tabs + Canvas Toolbar + Canvas + Bottom Panel`
- 右侧 Inspector 收口为专业检查器布局

### 2. 本轮实际改动

本轮实际改动包括：

- 六区布局重构
- 顶部、侧边、底部、Inspector 的视觉与结构重排
- standalone QML validation 所需的最小回退桩
- 为让 PR-A 能实际运行而补的语法和 delegate 运行时错误修复

### 3. 哪些改动属于“为了让 PR-A 能运行而必须做的修复”

以下改动属于运行修复，不属于功能扩张：

- `themeAlert` 三元表达式语法修复
- Inspector `Repeater` delegate 增加 `required property int index`
- `widgetFactoryRef` 回退桩
- `projectDocumentControllerRef` 回退桩

这些改动的目的都是让 `qml.exe` 能直接加载 Designer 壳层并完成实际验证。

### 4. 哪些内容已经开始触碰 PR-B 或后续阶段

`projectTags` 相关 Inspector 区块已经轻微越过了 PR-A 的“纯 UI 架构重构”边界。它涉及：

- `projectTags`
- `selectedProjectTagIndex`
- tag 列表选择
- tag 明细编辑字段

这些内容已经不只是壳层结构问题，而是具体编辑能力和 Inspector 数据行为。

### 5. 是否在 PR-A 中引入了额外范围

是，引入了额外范围。最明显的就是 `projectTags / tag inspector` 相关 UI。

### 6. 这些额外范围是否应该保留

明确结论：

- `projectTags` Inspector 区块不属于 PR-A 的纯 UI 架构重构范围。
- 这次把它一起带进来，是因为 PR-A 重构时直接沿用了当时活动 Designer 壳层里已经存在的 Inspector 内容，没有先把结构重构与编辑器细节做严格拆分。
- 当前建议是“保留，但冻结”，不在 PR-A 再继续扩展它。

原因是：

- 现在再回退它，会再次扰动已经验证通过的壳层结构。
- 它目前没有阻断 PR-A 的 UI 架构验收。
- 但后续评审必须把它明确视为范围偏移，不能把这部分当成 PR-A 的核心交付成果。

如果后续需要更严格的阶段隔离，应在专门的 Inspector/Tag 编辑阶段再做整理，而不是在 PR-A 里继续扩张。

## English

### 1. Original Goal of PR-A

The original goal of PR-A was a pure Designer UI architecture refactor: convert [`src/designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml) from a product-style industrial dashboard shell into a six-zone IDE-like workspace.

### 2. What Was Actually Changed

The actual changes included:

- the six-zone shell refactor,
- the top/left/center/right/bottom layout reorganization,
- the minimal standalone validation shims,
- and the syntax/runtime fixes required to make the shell actually runnable.

### 3. What Was Strictly Required to Make PR-A Runnable

The following changes were necessary runtime fixes rather than feature expansion:

- the `themeAlert` ternary syntax fix,
- adding `required property int index` in the Inspector delegate,
- the `widgetFactoryRef` fallback shim,
- the `projectDocumentControllerRef` fallback shim.

### 4. What Already Touches PR-B or Later Phases

The `projectTags` Inspector area already crosses the boundary of a pure UI shell refactor. It introduces concrete editing behavior and inspector data handling, not just shell architecture.

### 5. Was Extra Scope Introduced in PR-A

Yes. The clearest example is the `projectTags / tag inspector` UI.

### 6. Keep or Split/Revert

Explicit conclusion:

- The `projectTags` Inspector block is not part of PR-A's pure UI architecture scope.
- It was carried into PR-A because the refactor reused the active Designer shell state instead of first separating shell architecture from editor-detail logic.
- The recommendation is to keep it in place for now, but freeze it and treat it as scope drift rather than a core PR-A deliverable.

If stricter stage isolation is required later, this area should be cleaned up in a dedicated Inspector/Tag-editing pass, not by expanding PR-A further.
