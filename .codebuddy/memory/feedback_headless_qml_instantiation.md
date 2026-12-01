---
name: 头less QML 实例化须用 QGuiApplication
description: QQmlComponent::create() 实例化 QQuickItem 派生树(矩形/布局)需 QGuiApplication；QCoreApplication 会因场景图初始化崩溃
type: feedback
---

用 `QQmlComponent` 在无头测试里**实例化** QML 组件（`create()`）时：若组件是 `QQuickItem`
派生树（`Rectangle` / `RowLayout` / 任何 Qt Quick 可视项），**必须用 `QGuiApplication`**，不能
用 `QCoreApplication`——后者在场景图/渲染循环初始化阶段会崩溃（进程退出码 3、无 stdout，且
`create()` 会挂起/崩，表现为 CTest 失败且无输出）。

编译期检查（`comp.isReady()`）用 `QCoreApplication` 即可（不实例化项），所以既有
`tst_qml_shell_construction` 只做 import/编译验证、从不 `create()` 正是规避此坑。

**Why:** 2026-10-27 为 Runtime `RuntimeStatusBar.qml` 写组件测试时，初用 `QCoreApplication`
→ 测试崩溃（exit 3、空输出、CTest 19s 失败）；改 `QGuiApplication` 后 3 模式断言全过。
**How to apply:** 任何要 `create()` 真实 QML 可视组件的无头测试，入口 app 用 `QGuiApplication`，
并设 `QT_QPA_PLATFORM=offscreen`（CI/无显示器）；纯编译验证才用 `QCoreApplication`。
