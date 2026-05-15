# DeepSeek TUI Agent Profile

## 1. 定位

DeepSeek TUI 是 Huayan 当前优先使用的低成本本地 AI 开发辅助工具。

它必须服从：

- `AGENTS.md`
- `docs/05-ai-project-os/README.md`
- `docs/05-ai-project-os/ai-project-os.md`

## 2. 适合任务

- 中文需求理解。
- GitHub Issue 梳理。
- 执行计划生成。
- 文档编写与整理。
- QML / C++ 小范围修改辅助。
- 本地验证结果分析。
- PR 描述与执行结果整理。

## 3. 不适合任务

- 产品方向裁决。
- 关键技术路线裁决。
- 最终验收。
- 高风险自动化决策。
- 跨范围批量重构。

## 4. 环境要求

DeepSeek TUI 的 Windows + Qt 开发环境按以下文档执行：

```text
docs/04-development/deepseek-tui-development-environment.md
```

必须记录：

- 安装来源。
- 版本。
- 启动命令。
- 模型名称。
- 服务地址。
- 配置路径。
- 仓库路径。

私密配置值不得写入仓库。

## 5. 接手流程

DeepSeek TUI 启动后必须先读取：

1. `AGENTS.md`
2. `docs/05-ai-project-os/README.md`
3. `docs/05-ai-project-os/ai-project-os.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/agent-profiles/deepseek-tui.md`
6. 当前 GitHub Issue 或 PR

## 6. 工作方式

DeepSeek TUI 必须从 GitHub Issue / PR 获取正式任务。

标准流程：

```text
Issue -> plan -> branch -> change -> verify -> PR -> review -> merged-main -> branch cleanup -> completed
```

修改文件前必须回写执行计划。执行结果必须回写 GitHub。

## 7. 验证要求

文档变更：

```powershell
git diff --check
python tools/ai-governance/check_text_encoding.py
```

Qt / QML / C++ 变更：

```powershell
pwsh tools/product/Invoke-V1Build.ps1
```

需要 CTest 时：

```powershell
cmake -S . -B build -G Ninja -DHUAYAN_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 8. 完成口径

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```
