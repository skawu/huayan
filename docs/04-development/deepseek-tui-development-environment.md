# DeepSeek TUI 标准二次开发环境

本文定义 Huayan 项目当前推荐的 DeepSeek TUI 本地 AI 开发环境。DeepSeek TUI 必须服从 `AGENTS.md` 和 AI Project OS 流程规范。

## 1. 适用范围

DeepSeek TUI 用于低成本中文开发辅助，适合承担：

- GitHub Issue 理解。
- 开发计划生成。
- 文档和代码修改辅助。
- 本地验证结果分析。
- PR 说明整理。
- GitHub 执行结果回写。

DeepSeek TUI 不是 Project Owner，不做产品方向、关键技术路线和最终验收裁决。

## 2. 必备环境

- Windows 10 或 Windows 11。
- Git。
- GitHub CLI。
- PowerShell 7。
- Python 3.12 或更高版本。
- CMake 3.25 或更高版本。
- Ninja 1.11 或更高版本。
- Qt 6.8.3。
- MSVC 2022 或 MinGW 13.1.0。
- DeepSeek TUI。

## 3. 推荐工作区

```text
F:\workspace\scada\huayan
F:\workspace\scada\huayan-artifacts
F:\workspace\scada\huayan-cache
```

## 4. 环境锁定信息

本机操作者需要记录以下信息：

```text
DeepSeek TUI 安装来源：
DeepSeek TUI 版本：
启动命令：
模型名称：
服务地址：
配置文件路径：
仓库路径：
```

私密配置值不得写入仓库。

## 5. 首次启动

在 Huayan 仓库目录中启动 DeepSeek TUI 后，按顺序读取：

1. `AGENTS.md`
2. `docs/05-ai-project-os/README.md`
3. `docs/05-ai-project-os/ai-project-os.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/agent-runtime-profiles.md`
6. 当前 GitHub Issue 或 PR

## 6. 本机操作者与 DeepSeek TUI 分工

本机操作者负责：

- 安装工具。
- 登录本机开发环境需要的服务。
- 记录本机版本。
- 执行本地验证命令。

DeepSeek TUI 负责：

- 读取 GitHub Issue 或 PR。
- 生成执行计划。
- 辅助修改文件。
- 分析验证输出。
- 整理 PR 文本。
- 将结果回写 GitHub。

## 7. 标准流程

```text
Issue -> plan -> branch -> change -> verify -> PR -> review -> merged-main -> branch cleanup -> completed
```

## 8. 基础命令

```powershell
gh auth status
git status
gh issue list --repo skawu/huayan --state open
```

文档变更验证：

```powershell
git diff --check
python tools/ai-governance/check_text_encoding.py
```

Qt / QML / C++ 变更验证：

```powershell
pwsh tools/product/Invoke-V1Build.ps1
```

需要 CTest 时：

```powershell
cmake -S . -B build -G Ninja -DHUAYAN_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 9. 完成口径

DeepSeek TUI 必须使用项目统一完成口径：

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```
