# PR-BA Runtime 验证失效分析

## 结论

PR-BA 首次验收中的 Runtime 结论无效，根因不是页面代码或工程模型闭环本身，而是验证时错误地把 `build/pr-ba-check/bin/SCADARuntime.exe` 当成可直接运行的交付目录。

当前项目的 Qt Runtime/QML 插件部署链是通过 `cmake --install` 触发 `qt_generate_deploy_qml_app_script()` 完成的。仅执行构建时，`build/.../bin` 下只有应用程序本体，不包含完整的 Qt 运行时库、QML 模块目录、平台插件目录和 `qt.conf`。

因此：

- 直接以 `build/.../bin` 作为 Runtime 验证目录是不成立的
- 有效验证必须优先使用 `install` 后目录
- 本次问题属于：
  - deploy 验证路径使用错误
  - 运行目录组织使用错误

不是以下问题：

- 不是 `ProjectDocument` 闭环代码直接导致 Runtime 无法启动
- 不是 install 脚本完全失效
- 不是 package 阶段问题

## 无效验证的根因

### 1. build 目录不是 deploy 目录

`build/pr-ba-check/bin` 中只有：

- `SCADARuntime.exe`
- `SCADADesigner.exe`

没有以下运行时依赖：

- `Qt6*.dll`
- `plugins/platforms/qwindows.dll`
- `qml/QtQuick/...`
- `qt.conf`

所以把它当成可运行目录会导致 Runtime 验证结论失真。

### 2. deploy 脚本只在 install 阶段执行

当前 CMake 已在 `runtime/CMakeLists.txt` 和 `designer/CMakeLists.txt` 中接入：

- `qt_generate_deploy_qml_app_script()`
- `install(SCRIPT ...)`

这意味着：

- `cmake --build` 只生成应用本体
- `cmake --install` 才补齐部署依赖

### 3. Runtime 首次验收用了错误目录

首次 PR-BA 验收时使用的是未 deploy 的目录，所以不能据此声称 Runtime 验证通过。

## 本轮修正了什么

### 1. 重新核对 install/deploy 链

执行：

```powershell
$env:PATH='C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;'+$env:PATH
cmake --install build\pr-ba-check
```

确认：

- `install/bin/SCADARuntime.exe` 已生成
- `install/bin/Qt6*.dll` 已生成
- `install/plugins/platforms/qwindows.dll` 已生成
- `install/qml/QtQuick/...` 已生成
- `install/bin/qt.conf` 已生成

### 2. 明确正式 Runtime 验证目录

本轮起，PR-BA Runtime 验证以以下目录为准：

- `build/pr-ba-check/install`

其中实际启动文件：

- `build/pr-ba-check/install/bin/SCADARuntime.exe`

### 3. 保留 deploy 告警但不误判根因

`windeployqt` 仍提示：

- `dxcompiler.dll`
- `dxil.dll`

未找到。

当前这两项没有阻断本次 Runtime 启动验证，属于后续部署完整性收口项，不是本次 Runtime 无效验证的主因。

## 最终如何验证通过

### Runtime 验证命令

```powershell
$env:QT_QUICK_CONTROLS_STYLE='Basic'
$installRoot='f:\workspace\scada\huayan\build\pr-ba-check\install'
$runtimeExe=Join-Path $installRoot 'bin\SCADARuntime.exe'
$project='f:\workspace\scada\huayan\examples\projects\regression\mvp-configuration-loop.huayan.json'
Push-Location $installRoot
$p=Start-Process -FilePath $runtimeExe -ArgumentList @('--project',$project) -PassThru -WorkingDirectory $installRoot
Start-Sleep -Seconds 2
$alive = (Get-Process -Id $p.Id -ErrorAction SilentlyContinue) -ne $null
if ($alive) { Stop-Process -Id $p.Id -Force }
Pop-Location
```

### 本次有效结果

- 运行目录明确：`build/pr-ba-check/install`
- Runtime 进程成功创建
- 2 秒内保持存活
- `stdout/stderr` 为空
- 可以确认这是一次有效 Runtime 启动验证

## 后续如何避免再次出现同类问题

1. Runtime 验证先区分“构建产物目录”和“已部署运行目录”
2. 若验证目标是可运行性，优先使用 `cmake --install` 后目录
3. 若使用 `build/.../bin`，必须同时明确说明依赖来源，否则不算有效 Runtime 验证
4. 后续验收中，若 Runtime 未在明确 deploy 目录中启动成功，不得写“Runtime 验证通过”
