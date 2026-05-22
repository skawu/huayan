# Codex Agent Profile

## 1. 定位

Codex 是 Huayan 项目的 GitHub 任务执行型 AI 工具，适合围绕 GitHub Issue / PR 执行小范围代码修改、文档修改、CI 问题分析和 PR 结果整理。

Codex 必须服从：

- `AGENTS.md`
- `docs/05-ai-project-os/README.md`
- `docs/05-ai-project-os/ai-project-os.md`

## 2. 适合任务

- GitHub Issue 到 PR 的小范围任务执行。
- 文档修复。
- 脚本和 workflow 小范围调整。
- CI 失败原因分析。
- 代码审查建议整理。
- PR 描述和执行结果回写。

## 3. 不适合任务

- 产品方向裁决。
- 关键技术路线裁决。
- 最终验收。
- 大范围重构。
- 长时间无人监管的连续开发。
- 超出额度限制的大批量任务。

## 4. 接手流程

Codex 接手 Huayan 项目前必须读取：

1. `AGENTS.md`
2. `docs/05-ai-project-os/README.md`
3. `docs/05-ai-project-os/ai-project-os.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/agent-profiles/codex.md`
6. 当前 GitHub Issue 或 PR

## 5. 工作方式

Codex 必须围绕 GitHub Issue 执行任务。

标准流程：

```text
Issue -> plan -> branch -> change -> verify -> PR -> review -> merged-main -> branch cleanup -> completed
```

修改文件前必须回写执行计划。执行结果必须回写 GitHub。

## 6. 验证要求

文档变更：

```powershell
git diff --check
python tools/ai-governance/check_text_encoding.py
```

Python / tools 变更：

```powershell
python -m py_compile <changed-python-files>
python <script> --help
```

Qt / QML / C++ 变更：

```powershell
pwsh tools/product/Invoke-V1Build.ps1
```

## 7. 任务回写乱码自检

Codex 在 GitHub 中回写任务结果时，必须在 Issue 执行结果、PR 描述或 PR 验证评论中明确写明乱码自检结果。

自检范围包括：

- Issue Claim 和执行结果评论。
- PR title / PR body。
- commit message。
- 新增或修改的 Markdown 文档。
- 与本任务相关的日志摘要、验证说明、表格和代码块。

必须检查是否存在：

- 中文乱码、错码、半截中文。
- 异常字符或不可读符号。
- 异常 HTML 转义。
- 表格错位导致 GitHub 页面不可读。
- 无意义英文块或异常中英文混排。

任务回写中的最小格式：

```text
乱码自检：通过，未发现乱码、错码、半截中文、异常字符或 GitHub Markdown 渲染异常。
```

如发现问题，Codex 必须先修复再请求 PO 代理复核；不能把含乱码或不可读内容的 PR 交付复核。

该自检结果只写入 GitHub 任务回写、PR 描述或 PR 验证评论，不写入给 PO 的短协调调度回复。

## 8. 成本与额度

Codex 受账号额度限制。额度不足时，Codex 不得占用任务流转入口，应将任务状态回写为 blocked，并交由其他已配置 Agent Runtime 接续。

## 9. 完成口径

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```

## 10. 边界

Codex 只能作为任务执行工具，不替代 Project Owner，不跳过 GitHub Issue / PR，不覆盖 AI Project OS 统一规范。
