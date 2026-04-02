# PR-A Designer Error Fixes

## 中文

### 1. 语法错误

- 位置：[`src/designer_shell.qml:82`](/f:/workspace/scada/huayan/src/designer_shell.qml#L82)
- 报错：`Expected token ','`
- 原因：`themeAlert` 的三元表达式缺少中间条件分支。
- 修复：

```qml
readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : themeIndex === 2 ? "#ff9f43" : "#ff8a3d"
```

### 2. `index` 运行时错误

- 位置：[`src/designer_shell.qml:1698`](/f:/workspace/scada/huayan/src/designer_shell.qml#L1698) 附近的 Inspector `Repeater` delegate
- 报错：`ReferenceError: index is not defined`
- 原因：delegate 内使用了 `index`，但没有显式声明。
- 修复：

```qml
required property int index
```

该修复只是在 delegate 合同中显式声明 Qt 已经提供的索引值，不改变任何业务逻辑。

### 3. standalone context property 缺失

- 位置：
  - [`src/designer_shell.qml:38`](/f:/workspace/scada/huayan/src/designer_shell.qml#L38)
  - [`src/designer_shell.qml:55`](/f:/workspace/scada/huayan/src/designer_shell.qml#L55)
- 问题：直接使用 `qml.exe` 运行时，没有 C++ 侧注入的 `widgetFactory` 与 `projectDocumentController` 上下文属性。
- 修复：增加最小回退桩：
  - `widgetFactoryRef`
  - `projectDocumentControllerRef`

这两个回退桩只在上下文属性不存在时启用，作用仅限：

- 让 `addComponent()` 在 standalone 校验模式下可以创建预览对象
- 让保存/打开按钮在 standalone 校验模式下不会因为对象缺失而直接抛异常

### 4. 为什么不会破坏正常 C++ 运行

回退桩写法是条件选择，而不是覆盖正式对象：

```qml
readonly property var widgetFactoryRef: (typeof widgetFactory !== "undefined" && widgetFactory) ? widgetFactory : ({ ... })
readonly property var projectDocumentControllerRef: (typeof projectDocumentController !== "undefined" && projectDocumentController) ? projectDocumentController : ({ ... })
```

因此：

- 正常 Designer 入口注入上下文属性时，始终优先使用真实 C++ 对象。
- standalone 回退对象不会修改、替换、包装正式上下文对象。
- 这部分逻辑只为 `qml.exe` 验证提供最小兜底，不改变正式工程行为。

## English

### 1. Syntax Error

- Location: [`src/designer_shell.qml:82`](/f:/workspace/scada/huayan/src/designer_shell.qml#L82)
- Error: `Expected token ','`
- Cause: the `themeAlert` ternary expression was missing its middle conditional branch.
- Fix:

```qml
readonly property color themeAlert: themeIndex === 1 ? "#ff8c42" : themeIndex === 2 ? "#ff9f43" : "#ff8a3d"
```

### 2. `index` Runtime Error

- Location: the Inspector `Repeater` delegate around [`src/designer_shell.qml:1698`](/f:/workspace/scada/huayan/src/designer_shell.qml#L1698)
- Error: `ReferenceError: index is not defined`
- Cause: the delegate used `index` without declaring it.
- Fix:

```qml
required property int index
```

This only makes the delegate contract explicit for an index value already supplied by Qt.

### 3. Missing Standalone Context Properties

- Location:
  - [`src/designer_shell.qml:38`](/f:/workspace/scada/huayan/src/designer_shell.qml#L38)
  - [`src/designer_shell.qml:55`](/f:/workspace/scada/huayan/src/designer_shell.qml#L55)
- Issue: when the file is run directly by `qml.exe`, the C++-injected `widgetFactory` and `projectDocumentController` context properties are not present.
- Fix: add minimal fallback shims:
  - `widgetFactoryRef`
  - `projectDocumentControllerRef`

They exist only so standalone validation can create preview items and avoid immediate context-property exceptions on save/load actions.

### 4. Why These Fixes Do Not Break the Normal C++ Runtime

The fallback shims are conditional selectors, not overrides:

```qml
readonly property var widgetFactoryRef: (typeof widgetFactory !== "undefined" && widgetFactory) ? widgetFactory : ({ ... })
readonly property var projectDocumentControllerRef: (typeof projectDocumentController !== "undefined" && projectDocumentController) ? projectDocumentController : ({ ... })
```

Therefore:

- the real C++ objects always win when the Designer is launched normally,
- the fallback objects do not mutate or wrap the real runtime objects,
- and the shim exists only to support `qml.exe` validation.
