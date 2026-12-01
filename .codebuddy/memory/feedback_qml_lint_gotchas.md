---
name: QML qmllint 门禁避坑（Huayan designer）
description: Huayan designer QML 改写时易触发 huayan.qml-lint 门禁的陷阱与定位方法，用于避免重复消耗 verify 轮次
type: feedback
---

Huayan 的 `huayan.qml-lint` 门禁（CMake target，基线只挡**新增** per-file/per-category 违规）对 designer QML 改写较敏感。以下是从 2026-10-26 P12→画布资产复用切片中踩到的、可复用的坑：

**1. 不要给 `Popup` 写显式几何 / 无效枚举成员**
- `Popup` 上写 `x/y/width/height` 会被判 `Quick.layout-positioning`（基线规则集含此项，新增即挡）。
- 用不存在的枚举值（如 `Popup.CloseOnOutsideClick`，正确应为 `Popup.CloseOnPressOutside`/`CloseOnReleaseOutside`）会被判 `missing-property`。
- **替代**：浮动面板用**普通 `Item` 覆盖层 + 内部 `ColumnLayout` + `Layout.preferredWidth/Height` 居中**（Layout.* 属性不触发该判定），不要用 `Popup`。

**2. 不要把带 `anchors` 的 `Item` 放进 `ColumnLayout`/`RowLayout`/`GridLayout` 内部**
- qmllint 报 `Detected anchors on an item that is managed by a layout`（"undefined behavior"）。
- 浮动覆盖层应作为**页面 root 的直接子项**（与布局同级），不要夹在工具栏与画布等布局子项之间；否则会被误判为"被布局托管"，其 `anchors.fill: parent` 直接触发上述违规。

**3. 门禁只给聚合计数，不给行号——定位需直接跑 qmllint**
- 门禁输出只报 `Quick.layout-positioning: N > baseline 0` 这类聚合，看不到 `file:line:col`。
- 定位：用项目脚本 + 原始 dump，并把 Qt 的 `qmllint.exe` 与 CMake 加进 PATH：
  `set PATH=C:\Qt\6.8.3\llvm-mingw_64\bin;C:\Qt\Tools\CMake_64\bin;%PATH% && cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_QML_LINT_DUMP=tmp/ql_raw.txt -P cmake/scripts/HuayanQmlLint.cmake`
  然后 grep `ql_raw.txt` 中对应文件名的 `:line:col:` 与 `[Quick.layout-positioning]` / `[missing-property]`。

**Why:** 2026-10-26 这一轮为了一个浮动构件库选择器，因上述 1、2 连续触发 qml-lint 新增违规，反复跑 `build.cmd verify`（每轮 ~40s）才定位——本可一次避开。
**How to apply:** 在 designer QML 里加浮动 UI 前，默认用「普通 Item 覆盖层（root 直接子项）+ ColumnLayout + Layout.preferred*」模式而非 `Popup`；QML 改动后先跑上面的 dump 确认所改文件零新增违规，再依赖完整 verify。基线刷新需人工审阅，不要为这类风格/误报擅自抬基线。
