# Windows 本地构建脚本修复 V3（PR-BH-FIX-3）

## 1. 当前真实构建链

| 组件 | 路径 | 用途 |
|------|------|------|
| CMake | `C:\Qt\Tools\CMake_64\bin\cmake.exe` | 构建系统 |
| 编译器 | `C:\Qt\Tools\mingw1310_64\bin\g++.exe` | GCC 13.1.0 (MinGW) |
| 构建工具 | `C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe` | Makefiles 生成器 |
| Qt | `C:\Qt\6.8.3\mingw_64` | Qt 6.8.3 MinGW 套件 |

**注意**：不是 MSVC 主线，不使用 `cl.exe`。

## 2. 为什么之前把 `cl.exe` 当主判断是错的

- 宿主机上没有安装 MSVC（`where cl` 始终找不到）。
- VSCode + GPT 路径能构建是因为使用了 Qt 的 **MinGW** 工具链。
- 项目 CMakeLists.txt 本身支持 MinGW，`CMAKE_CXX_COMPILER` 实际是 `g++.exe`。
- 把 `cl.exe` 当主判断会导致脚本在 MinGW 环境下持续失败。

## 3. Trae 阻断的真实根因

| 层次 | 问题 | 修复方式 |
|------|------|----------|
| CMAKE_INSTALL_PREFIX | 使用相对路径 `build\xxx\install`，Qt deploy 要求绝对路径 | `Join-Path $ProjectRoot "build\..."` |
| 编译器不在 PATH | MinGW bin 目录不在 Trae 终端 PATH 中 | 脚本显式设置 `$env:PATH` |
| 生成器不兼容 | Ninja 在 Trae sandbox 下 `GetOverlappedResult` 失败 | 改用 `MinGW Makefiles` |
| 项目根推导 | 3 层 `Split-Path` 退到 `scada` 而非 `huayan` | 修正为 2 层 |

## 4. 修了哪些脚本

### `tools/product/Invoke-LocalBuild.ps1`（主入口，推荐）
- 使用 `MinGW Makefiles` 生成器（替代 Ninja，绕过 sandbox 限制）
- `$ProjectRoot` 严格 2 层 `Split-Path`
- 所有路径用 `Join-Path $ProjectRoot` 确保绝对路径
- 显式注入 MinGW bin 到 PATH
- 前置依赖校验（cmake/gcc/make/Qt6）
- 完整流程：configure → build → install → smoke

### `build.bat`（兼容入口）
- 通过 `generate_build_bat.ps1` 生成，确保 UTF-8 无 BOM
- 使用 MinGW 工具链路径
- 纯英文注释（避免 cmd.exe 编码问题）

## 5. 正确的本地构建命令

### 推荐入口
```powershell
powershell -ExecutionPolicy Bypass -File tools\product\Invoke-LocalBuild.ps1 -j 4
```

### 兼容入口
```cmd
build.bat -j 4
```

## 6. 如何判断问题类型

| 错误现象 | 类型 | 排查 |
|----------|------|------|
| `锘緻echo off` | 脚本编码问题 | 检查 BOM |
| `source directory does not exist` | 路径推导错误 | 检查 `$ProjectRoot` |
| `CMAKE_MAKE_PROGRAM-NOTFOUND` | 构建工具不在 PATH | 检查 MinGW/Ninja 注入 |
| `GetOverlappedResult` 失败 | Sandbox 限制 | 改用 MinGW Makefiles |
| `qt.conf path is not absolute` | 安装路径非绝对 | 用 `Join-Path $ProjectRoot` |
| `No CMAKE_CXX_COMPILER` | 编译器未注入 | 检查 `$MingwBin` 路径 |

## 7. 编码规则

| 文件类型 | 编码要求 |
|---------|---------|
| `.bat` | UTF-8 无 BOM（通过 `[System.Text.UTF8Encoding]($false)` 写入） |
| `.ps1` | UTF-8 无 BOM |
