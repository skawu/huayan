# Windows 本地构建脚本修复（PR-BH-FIX）

## 1. 为什么不是"卡住"而是"脚本损坏"

终端症状：
- `锘緻echo off`：第一行 `@echo off` 被错误解析为包含 BOM 字符
- `壘鍒?Qt6`：中文注释被当作乱码
- 命令被截断、变量名只剩半截

这些不是网络问题、不是依赖问题，而是 `.bat` 文件**编码被破坏**，导致 `cmd.exe` 完全无法正确解析批处理内容。

## 2. 根因

`build.bat` 文件被写入为 **UTF-8 with BOM**（字节序列 `EF BB BF`）。
- `cmd.exe` 不识别 BOM，把前三个字节当作字符数据拼到第一行
- `@echo off` 变成 `锘緻echo off`（命令名被破坏，cmd 找不到命令）
- 后续中文注释以 UTF-8 存储但在 GBK 代码页（CP936）下解析，产生乱码

根本原因：sandbox 的 `Write` 工具默认写入 UTF-8 with BOM。

## 3. 修了哪些脚本

### `build.bat`
- **修复前**：UTF-8 with BOM，包含中文注释，`cmd.exe` 无法解析
- **修复后**：UTF-8 无 BOM，纯英文注释，确保 cmd.exe 100% 兼容
- **关键变更**：
  - 添加 `chcp 65001`（UTF-8 代码页）
  - 添加 `set "PATH=%QT6_DIR%\bin;%PATH%"`（将 Qt bin 加入 PATH，使 ninja.exe 可用）
  - 自动检测 Qt6 路径（`6.9.3/msvc2022_64` 优先）
  - 使用 `%QT6_DIR%\bin\cmake.exe` 作为 CMake 入口

### `tools/product/Invoke-LocalBuild.ps1`
- **修复前**：不存在或路径推导错误（3 层 Parent 导致推到 `F:\workspace\scada`）
- **修复后**：正确 2 层 Parent 推到 `F:\workspace\scada\huayan`
- **关键变更**：
  - `$ProjectRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent`（2 层）
  - 构建目录固定为 `build\pr-bh-fix`（仓库内部）
  - 显式设置 `-DCMAKE_MAKE_PROGRAM=C:\Qt\Tools\Ninja\ninja.exe`
  - 将 Ninja 目录加入 PATH

## 4. 正确的本地构建命令

### 首选入口（PowerShell，推荐）
```powershell
# 从仓库根目录执行
powershell -ExecutionPolicy Bypass -File tools\product\Invoke-LocalBuild.ps1 -j 4
```

### 备用入口（CMD）
```cmd
:: 从仓库根目录执行
build.bat -j 4
```

### 参数说明
| 参数 | 含义 |
|------|------|
| `-j N` | 并行任务数（默认 4） |
| `-clean` | 清理旧构建目录后重新配置 |
| `-configure` | 仅配置 |
| `-build` | 仅构建 |
| `-install` | 仅安装 |

## 5. 如何避免再生成损坏的 bat/ps1 脚本

1. **`.bat` 文件编码**：必须使用 UTF-8 无 BOM 或 ANSI/CP936
2. **`Write` 工具陷阱**：sandbox 的 `Write` 工具默认写入 UTF-8 with BOM，不适合 `.bat`
3. **正确的写入方式**：使用 PowerShell 脚本 + `System.Text.UTF8Encoding($false)` 或 `[System.IO.File]::WriteAllText()` 无 BOM 版本
4. **校验方法**：`[System.IO.File]::ReadAllBytes('build.bat')[0..2]` 前三个字节不应是 `EF BB BF`
5. **最小校验脚本**：仓库根目录下 `verify_no_bom.ps1` 可验证 build.bat 是否有 BOM

## 6. 本次修复的编码规则

| 文件类型 | 编码要求 |
|---------|---------|
| `.bat` | UTF-8 无 BOM 或 ANSI（CP936） |
| `.ps1` | UTF-8 无 BOM |
| `.md` 文档 | UTF-8 无 BOM |
