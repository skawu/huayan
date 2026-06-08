---
name: audit
description: Audit AI Agent outputs for traceability, gateway compliance, scope fidelity, evidence completeness, PR compliance, security vulnerabilities, and CI/CD workflow correctness against Huayan governance standards.
---

## Purpose

对 AI Agent（Worker、PO 代理等）的执行输出及 PR 变更进行审计，确保每个任务的执行路径可追溯、符合网关（Atomic Task Gate、Owner Gate）要求、范围无漂移、证据链完整、无安全漏洞、CI/CD 工作流配置正确。审计结果作为持续改进和合规证据。

## When to use

- 任务完成标记 `completed` 后需要审计归档。
- PO 要求对 Worker 执行结果进行合规抽查。
- 发现执行异常需要回溯问题根因。
- 项目治理周期性审计（如里程碑审计）。
- PR Review 中需要 scope compliance、regression risk 和 validation evidence 审查。
- 需要 OWASP 安全扫描（机密泄露、注入、日志泄漏、许可证违规）。
- CI/CD 工作流变更需要审计（权限、密钥、运行器、触发器）。
- 发布前最终安全检查。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 任务源头和完成状态 |
| GitHub PR | `gh pr view` | 代码变更记录 |
| PR diff | `gh pr diff <N>` | 变更文件内容和列表 |
| 执行日志 | Issue/PR comments | 步骤记录和证据 |
| 治理规范 | `.agents/rules/`、`AGENTS.md` | 合规基准 |
| Workflow YAML | `.github/workflows/*.yml` | CI/CD 配置审计 |
| 变更文件列表 | `git diff --name-only` | Scope 合规检查输入 |

## Outputs

| 产出 | 路径/形式 | 说明 |
|---|---|---|
| 审计报告 | GitHub Issue comment | 逐项合规检查结果 |
| 不合规项清单 | Issue comment | 每项问题、严重度和修复建议 |
| 审计结论 | Issue comment | PASS / NEEDS-REWORK / BLOCKED |
| 安全检查报告 | PR Review comment | OWASP 扫描结果（机密/注入/日志/许可证） |
| CI/CD 审计表 | PR Review comment | 每 workflow 权限/密钥/运行器/触发器检查 |

## Steps

### A. AI Agent 执行审计

1. **来源追溯**：确认执行起点为 GitHub Issue，范围与 Action Plan 一致。
2. **网关合规**：检查 Atomic Task Gate（是否直接开发了 epic/parent）和 Owner Gate（是否跳过裁决）。
3. **范围保真**：对比 Issue 范围和实际变更文件，检查范围漂移。
4. **证据完整性**：检查构建、测试、编码检查的验证证据是否存在且分类正确。
5. **生命周期合规**：检查 PR merged-main、源分支删除、Issue completed 状态。
6. **回写完整性**：检查 claimed、result、验证证据是否写回 GitHub，chat 是否仅作指针。
7. **QA 验证**：审计结论自身是否可被第三方复现（所有检查点有 GitHub 事实支撑）。

### B. PR Scope 合规与 Regression Risk

8. **Scope compliance**：逐文件检查变更是否映射到 Issue 范围，标记漂移文件（scope drift）。
9. **Regression risk 评估**：检查变更是否引入重构风险、过期引用、失效链接、治理漂移。
10. **Validation evidence 审查**：确认本地验证证据（构建、测试、编码检查）已提交并在 PR 中可查。

### C. 安全漏洞扫描

11. **机密扫描**：用 grep 搜索 `git diff` 中是否出现 `password`、`token`、`secret`、`api_key`、`cert`、`.env` 等关键字，逐一确认是否为占位符或真实凭据。
12. **日志安全检查**：搜索变更代码中所有 `qDebug`、`qWarning`、`spdlog`、`std::cout` 调用，确认未输出凭据、令牌、敏感路径。
13. **注入检查**：检查用户输入处理代码（SQL 查询、shell 命令构造、文件路径拼接）是否经过消毒与参数化处理。
14. **路径遍历检查**：检查文件 I/O 代码中用户可控路径是否经过规范化与范围限制。
15. **许可证检查**：读取 `CMakeLists.txt` 中新增的 `find_package` 和 `FetchContent`，确认所有新依赖使用允许的许可证（Apache 2.0 / MIT / BSD / LGPL），排除 GPL-only 和 Commercial-only。
16. **配置泄露检查**：检查 `git diff` 中是否包含生产环境配置、数据库连接字符串、API 端点等。
17. **汇总报告**：将所有发现按严重程度分类，标注 Must-Fix / Should-Fix / Info。

### D. CI/CD 工作流审计

18. **列出变更**：从 `git diff --name-only` 获取所有变更的 workflow 文件路径。
19. **权限检查**：确认 default 为 `contents: read`，标记任何 `write` 权限且无正当理由的情况。
20. **密钥检查**：`${{ secrets.GITHUB_TOKEN }}` 安全。自定义密钥（如 `WECOM_WEBHOOK`）要求 PR body 声明用途。标记 `echo ${{ secrets.X }}` 等日志暴露。
21. **运行器检查**：`ubuntu-latest` 安全。`self-hosted` 需 Owner Gate。`windows-latest` 仅限 Windows 专项测试。
22. **签出检查**：`fetch-depth: 0` 仅当完整历史必需时使用（如 branch-cleanup），默认浅克隆。
23. **触发器检查**：`pull_request_target` 立即标记。验证 `push:` 上的分支过滤配置。
24. **Owner Gate 判定**：涉及 release/deploy 或 self-hosted runner 的变更需 Owner Gate。
25. **严重度分类**：Block（阻塞合并）、Warn（建议修复）、Ok（通过）。

## Validation

- 所有检查点均有 GitHub 事实链接。
- 审计结论明确（PASS / NEEDS-REWORK / BLOCKED）。
- 不合规项附严重度和修复建议。
- 审计报告写入对应 Issue comment。
- 安全发现写入 PR Review 评论，标注文件路径和行号。
- CI/CD 审计表每 workflow 独立评估。

## GitHub write-back

- 审计报告写入对应 Issue comment（或新建独立审计 Issue）。
- 不合规项逐条列出，附 GitHub 链接作为证据。
- Chat reply 仅输出审计结论摘要（≤ 3 行）。
- 安全审查和 CI/CD 审计以 PR Review 评论形式回写。
- 高风险发现（Block 级别）单独列出 Must-Fix 清单。

## Forbidden

- 不可跳过任意审计检查点。
- 不可仅凭 chat 记录做出审计结论（必须以 GitHub 为准）。
- 不可对不合规项自行修复（审计只报告，修复需另建 Issue）。
- 不可修改被审计的 Issue/PR 来掩盖问题。
- 不可在审计中扩展现有变更范围。

## Blocked conditions

- 被审计的 Issue/PR 信息不完整，无法追溯。
- 治理规范缺失对应条款，无法判定合规性。
- 审计发现需要 Owner 裁决但未响应。
- 证据链断裂无法形成完整审计结论。
- CI/CD 变更涉及 `self-hosted` 运行器但无 Owner Gate 批准记录。
