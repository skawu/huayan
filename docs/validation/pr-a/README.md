# PR-A Designer QML Validation

## 中文

### 验证目标

- 验证 [`src/designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml) 能被本机 Qt 6.8.3 QML 工具直接加载。
- 验证 PR-A 的六区 IDE 壳层可以实际显示，而不是只停留在静态代码改动。
- 验证 standalone 回退桩只服务于 `qml.exe` 校验，不改变正常 C++ 注入运行路径。

### 工具路径

- `C:\Qt\6.8.3\mingw_64\bin\qml.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmllint.exe`

### 执行命令

最终通过验证的命令：

```powershell
$env:QT_QUICK_CONTROLS_STYLE='Basic'
& 'C:\Qt\6.8.3\mingw_64\bin\qml.exe' 'f:\workspace\scada\huayan\src\designer_shell.qml'
```

用于定位早期错误的辅助命令：

```powershell
& 'C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe' -platform offscreen 'file:///f:/workspace/scada/huayan/src/designer_shell.qml'
& 'C:\Qt\6.8.3\mingw_64\bin\qmllint.exe' 'f:\workspace\scada\huayan\src\designer_shell.qml'
```

### 验证环境说明

- 操作系统：Windows
- Qt 版本：6.8.3 MinGW 64-bit
- 工程路径：`f:\workspace\scada\huayan`
- 验证对象：QML 壳层，不编译完整 C++ 工程

### 为什么需要 `QT_QUICK_CONTROLS_STYLE=Basic`

当前 Designer 壳层对 `Button`、`ComboBox`、`TextField` 等控件做了明确的 `background`、`contentItem`、`indicator` 自定义。在默认原生 style 下，Qt 会提示当前 style 不支持这些自定义，导致验证日志混入大量与壳层结构无关的 style 噪音。

设置 `QT_QUICK_CONTROLS_STYLE=Basic` 的目的不是改变产品行为，而是让 Qt Quick Controls 使用官方支持自定义外观的非原生 style，从而准确验证：

- QML 是否能正常加载
- 对象是否能正常创建
- 壳层布局是否能实际显示
- 是否仍有真实运行时错误

### 最终结果

- `designer_shell.qml` 可以被 `qml.exe` 直接加载。
- 最终验证命令运行后，窗口进入运行状态，`stdout` 和 `stderr` 均为空。
- 相关错误修复记录见 [`designer-error-fixes.md`](/f:/workspace/scada/huayan/docs/validation/pr-a/designer-error-fixes.md)。
- 本次实际运行截图已提交到当前目录。

## English

### Validation Target

- Verify that [`src/designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml) can be loaded directly by the local Qt 6.8.3 QML tool.
- Verify that the PR-A six-zone IDE shell is actually runnable and visible, not just statically edited.
- Verify that the standalone fallback shims exist only for `qml.exe` validation and do not alter the normal C++-injected runtime path.

### Tool Path

- `C:\Qt\6.8.3\mingw_64\bin\qml.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe`
- `C:\Qt\6.8.3\mingw_64\bin\qmllint.exe`

### Commands

Final successful validation command:

```powershell
$env:QT_QUICK_CONTROLS_STYLE='Basic'
& 'C:\Qt\6.8.3\mingw_64\bin\qml.exe' 'f:\workspace\scada\huayan\src\designer_shell.qml'
```

Auxiliary commands used to diagnose earlier failures:

```powershell
& 'C:\Qt\6.8.3\mingw_64\bin\qmlscene.exe' -platform offscreen 'file:///f:/workspace/scada/huayan/src/designer_shell.qml'
& 'C:\Qt\6.8.3\mingw_64\bin\qmllint.exe' 'f:\workspace\scada\huayan\src\designer_shell.qml'
```

### Environment

- OS: Windows
- Qt: 6.8.3 MinGW 64-bit
- Workspace: `f:\workspace\scada\huayan`
- Scope: QML shell validation only, without building the full C++ application

### Why `QT_QUICK_CONTROLS_STYLE=Basic` Was Required

The current Designer shell explicitly customizes `background`, `contentItem`, and `indicator` on several Qt Quick Controls. Under the default native style, Qt emits style-support warnings that are unrelated to the structural validity of the PR-A shell.

Using `QT_QUICK_CONTROLS_STYLE=Basic` keeps the validation focused on actual shell correctness:

- whether the QML loads,
- whether objects are created,
- whether the shell layout is displayed,
- and whether any real runtime errors remain.

### Final Result

- `designer_shell.qml` loads directly through `qml.exe`.
- The final validation run entered the running state with empty `stdout` and `stderr`.
- Detailed fixes are documented in [`designer-error-fixes.md`](/f:/workspace/scada/huayan/docs/validation/pr-a/designer-error-fixes.md).
- The four validation screenshots are committed in this directory.
