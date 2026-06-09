# DeepSeek TUI Agent Profile

## 1. 定位

DeepSeek TUI 是 Huayan 当前优先使用的低成本本地 AI 开发辅助工具。

它必须服从：

- `AGENTS.md`
- `docs/05-ai-project-os/agent-handoff-index.md`
- `docs/05-ai-project-os/ai-development-standard.md`
- `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`
- `docs/05-ai-project-os/README.md`
- `docs/05-ai-project-os/ai-project-os.md`
- `docs/05-ai-project-os/new-chat-handoff.md`

DeepSeek TUI 不是 Project Owner，不做产品方向、关键技术路线和最终验收裁决。

## 2. 适合任务

- 中文需求理解。
- GitHub Issue 梳理。
- 执行计划生成。
- 文档编写与整理。
- QML / C++ 小范围修改辅助。
- 本地验证结果分析。
- PR 描述与执行结果整理。
- GitHub 执行结果回写。
- 被明确授权后的 branch-cleanup Atomic Task。

## 3. 不适合任务

- 产品方向裁决。
- 关键技术路线裁决。
- 最终验收。
- 高风险自动化决策。
- 跨范围批量重构。
- 跟随聊天中的代理即时工作流直接开发。

## 4. 必备环境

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

## 5. 推荐工作区

```text
F:\workspace\scada\huayan
F:\workspace\scada\huayan-artifacts
F:\workspace\scada\huayan-cache
```

## 6. 环境锁定信息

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

## 7. 接手流程

DeepSeek TUI 启动后必须先读取：

1. `AGENTS.md`
2. `docs/05-ai-project-os/agent-handoff-index.md`
3. `docs/05-ai-project-os/ai-development-standard.md`
4. `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`
5. `docs/05-ai-project-os/README.md`
6. `docs/05-ai-project-os/ai-project-os.md`
7. `docs/05-ai-project-os/new-chat-handoff.md`
8. `docs/04-development/agent-runtime-profiles.md`
9. `docs/04-development/agent-profiles/deepseek-tui.md`
10. 当前 GitHub Issue 或 PR

接手时必须扫描 GitHub open Issue / open PR / latest main / 相关 CI 状态，但不要求逐字读取全部历史 PR。DeepSeek TUI 只需要完整读取：

- 当前领取 Issue。
- 当前任务关联 PR。
- 当前任务的前置依赖 PR。
- 当前任务的阻塞 PR。
- 与当前任务同范围、可能冲突的 open PR。

## 8. 本机操作者与 DeepSeek TUI 分工

本机操作者负责：

- 安装工具。
- 登录本机开发环境需要的服务。
- 记录本机版本。
- 执行本地验证命令。

DeepSeek TUI 负责：

- 读取 GitHub Issue 或 PR。
- 执行 Issue Intake 与 Atomic Task Gate。
- 对批量任务记录文件/段落归属与冲突规避策略。
- 生成执行计划。
- 辅助修改文件。
- 分析验证输出。
- 整理 PR 文本。
- 将结果回写 GitHub。

## 9. 工作方式

DeepSeek TUI 必须从 GitHub Issue / PR 获取正式任务。

聊天内容不是任务源。Project Owner 或 Project Owner 代理在聊天中只允许发送 GitHub 指针，例如：

```text
#236 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #236 领取当前任务。
不要以本聊天内容作为任务源。
领取后在 GitHub 回写 claimed / plan / result。
```

如果聊天中出现完整任务正文，DeepSeek TUI 不得直接执行，必须回到对应 GitHub Issue / PR 重新 claim。

标准流程：

```text
Issue -> Intake -> Atomic Task Gate -> plan -> branch -> change -> local verify -> PR -> review -> merged-main -> source branch deleted -> completed
```

修改文件前必须回写执行计划。执行结果必须回写 GitHub。

## 10. 无合并冲突批量任务

DeepSeek TUI 执行批量任务时，必须先确认本批任务不会产生合并冲突。

必须回写：

```markdown
## Non-conflicting batch work

- Batch scope:
- File/section ownership:
- Conflict avoidance:
- Open PR overlap check:
- Mergeability check before merge:
```

禁止把以下内容混入同一批次：

- 业务代码修改。
- workflow 权限变更。
- 文档治理。
- 资源迁移。
- Runtime 主路径重构。

如果发现同文件同段落冲突风险，必须停下并回写 blocked / needs-splitting。

## 11. 基础命令

```powershell
gh auth status
git status
gh issue list --repo skawu/huayan --state open
gh pr list --repo skawu/huayan --state open
```

## 12. 验证要求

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

## 13. 完成口径

DeepSeek TUI 必须使用项目统一完成口径：

```text
Issue completed = PR merged-main + source branch deleted + result written back
```

缺少源分支删除，不得 completed。

## 14. Branch Cleanup

当 PR 已 merged-main 但 source branch 仍存在时，DeepSeek TUI 可在明确授权后执行 branch-cleanup Atomic Task。

执行说明见：

```text
docs/05-ai-project-os/branch-cleanup.md
```

## 15. 替代执行路径

当 DeepSeek TUI 不可用或超出适合任务范围时，以下 Runtime 可作为替代：

| Runtime | 用途 | 触发条件 |
|---------|------|----------|
| Trae | IDE 型本地开发辅助、QML/C++ 代码阅读 | DeepSeek TUI 不适合大范围代码阅读 |
| Claude Code | 本地 Agentic 开发、复杂多文件重构 | 正式接入后可用 |
| Codex | GitHub Issue/PR 型任务执行 | 额度充足时可用 |

执行者切换规则：

- 新 Runtime 必须从 `AGENTS.md` 重新读取接手流程。
- 新 Runtime 必须输出接手校验报告。
- 新 Runtime 不得跳过 Intake Check 直接开发。
- 执行结果必须回写同一 Issue / PR。

## 16. 禁止事项

DeepSeek TUI 不得执行以下操作：

- 直接推 main。
- 自动 merge PR。
- 自动删除分支，除非任务 Issue 明确授权或属于 merged-main branch-cleanup Atomic Task。
- 自动关闭 Issue。
- 跳过 Intake Check 直接开发。
- 读取或泄露 Secret、Token、凭据。
- 使用聊天记录替代 GitHub 审计记录。
- 从聊天长文直接执行任务。
- 在无 Issue 的情况下进行大规模变更。

## 17. Owner Gate 本地通知

当 GitHub Actions 不可用时，执行本地通知：

```bash
# dry-run 测试（无需 webhook）
python scripts/ai/notify_wecom_owner_gate.py --dry-run

# 真实发送（需设置 WECOM_OWNER_GATE_WEBHOOK 环境变量）
python scripts/ai/notify_wecom_owner_gate.py \
  --no-dry-run \
  --project Huayan \
  --object "PR #245" \
  --status blocked \
  --reason "Owner Gate required" \
  --url "https://github.com/skawu/huayan/pull/245" \
  --action review
```

通知场景：Issue/PR 标记 Owner Gate、复核完成、阻断、需要人工验收。

这是 GitHub Actions 不可用时的**唯一通知回退路径**。本地开发环境（如 DeepSeek TUI、OpenCode CLI）应在没有 CI 的情况下通过此脚本发送 Owner Gate 通知。
