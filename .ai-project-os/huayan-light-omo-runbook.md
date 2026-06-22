# Huayan Light OMO Workflow Runbook

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #665

本文定义 Huayan 中 OpenSpec + OpenCode + Oh-My-OpenAgent 的最小可运行闭环。目标是让任务可执行、可验证、可审计，而不是启用高自治 swarm。

---

## 1. 入口原则

1. `AGENTS.md` 是唯一根入口。
2. GitHub Issue / PR 是当前任务事实源。
3. OpenSpec、OpenCode、Oh-My-OpenAgent 都是适配器。
4. `.omo/` 是过程输出，不是 canonical 事实源。
5. 聊天只保留指针和简短状态，不承载任务正文。
6. 工具输出必须写回 GitHub Issue / PR 后才能进入交付链路。

---

## 2. 新 Agent 读取顺序

新 Agent 进入 Huayan 仓库后，按以下顺序读取：

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/skills/issue-triage/SKILL.md`
4. `.agents/skills/atomic-task-gate/SKILL.md`
5. `.agents/skills/light-omo-workflow/SKILL.md`
6. `docs/05-ai-project-os/local-ai-tooling-quickstart.md`
7. `docs/05-ai-project-os/tool-adapter-policy.md`
8. `docs/05-ai-project-os/tool-adapter-registry.md`
9. 当前 GitHub Issue 或 PR

完成读取后只输出初始化摘要，不创建分支，不修改文件，直到 Issue 通过 Atomic Task Gate。

---

## 3. 标准闭环

```text
Issue Intake
  -> Atomic Task Gate
  -> Spec Decision
  -> Plan Write-back
  -> Owner Gate Check
  -> Branch
  -> OpenCode / controlled execution
  -> Local Validation
  -> PR
  -> Review Evidence
  -> PR / Issue Write-back
```

每个节点都必须存在。小任务可以用 Markdown 计划替代 OpenSpec，但不能跳过计划、验证和回写。

---

## 4. Atomic Task Gate

通过条件：

1. 一个明确目标。
2. 范围限定到一个模块或一组直接相关文件。
3. 可以通过一个 PR 完成。
4. 有清晰不做范围。
5. 有可验证验收标准。
6. 没有未裁决 Owner Gate。
7. 没有冲突中的开放 PR。
8. 不依赖聊天正文作为事实源。

阻断条件：

- Epic、Parent Task、needs-splitting。
- 缺少验收标准。
- 涉及安全、架构、许可证、发布或外部访问但无 Owner Gate 记录。
- 与开放 PR 范围冲突。

---

## 5. OpenSpec 启用条件

以下情况启用 OpenSpec 或 Markdown Spec：

- 中大型功能闭环。
- 多模块变更。
- 明确影响架构边界。
- 标准 C++ 后台业务、领域模型或 Runtime 核心变更。
- 需要 Spec / Design / Tasks 分离。

以下情况不启用 OpenSpec：

- 小型文档修正。
- 模板补齐。
- 单脚本守卫。
- 已有 Issue 范围足够明确的小补丁。

OpenSpec 不替代 GitHub Issue、Owner Gate 或 PR 验证。

---

## 6. OpenCode 执行边界

OpenCode 可执行：

- 在已授权 Issue 范围内修改文档、脚本、QML、C++ 或 workflow。
- 创建分支和提交 PR。
- 运行本地验证命令。
- 整理 diff 和验证证据。

OpenCode 不可执行：

- 直接推 main。
- 扩大 Issue 范围。
- 默认启用 MCP、hooks、webhook、外部 Skill Pack 或自动修复循环。
- 写入凭据、令牌、客户数据或生产配置。
- 自行合并 PR 或关闭 Issue。

---

## 7. Oh-My-OpenAgent 使用边界

允许用途：

- Prometheus 生成计划。
- Oracle 或专项 reviewer 生成复核证据。
- Atlas / Sisyphus 在受控范围内执行已授权 Atomic Task。

限制：

- Team Mode、Ultrawork、高自治执行默认关闭。
- Hephaestus 不得默认用于 Runtime、模型格式、协议链路、发布或依赖变更。
- `.omo/plans/` 与 `.omo/boulder.json` 只能作为过程输出。
- OMO 不得自动合并 PR、自动关闭 Issue 或扩大任务范围。

---

## 8. Owner Gate 触发条件

以下情况必须触发 Owner Gate：

1. 修改 `AGENTS.md` 根入口或制度边界。
2. 修改工具默认启用策略。
3. 引入 MCP、hooks、webhook、外部 Skill Pack 或外部服务。
4. 配置模型 API Key、GitHub token 或其他凭据。
5. 允许自动合并、自动关闭 Issue 或自动 release。
6. 涉及架构、安全、许可证、发布、外部访问、客户数据或生产数据。

无 Owner Gate 记录时，执行者只能回写 blocked 原因，不能继续越权修改。

---

## 9. 本地验证命令

文档、模板、治理脚本类任务至少运行：

```bash
python tools/ai-governance/check_text_encoding.py
python tools/ai-governance/check_agent_assets.py
python tools/ai-governance/check_pr_writeback.py
```

代码类任务按 Issue 要求补充：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

验证失败必须分类为 code-failure、environment-failure、ci-baseline-failure 或 quota-limited，并写回 PR。

---

## 10. GitHub 回写格式

Issue 接手使用：

- `.agents/templates/issue-intake.md`
- `.agents/templates/atomic-task-plan.md`
- `.agents/templates/openspec-change.md`

PR 回写使用：

- `.agents/templates/pr-writeback.md`
- `.agents/templates/review-evidence.md`
- `.agents/templates/PR_TEMPLATE.md`

回写必须包含：范围、不做范围、变更文件、验证证据、Owner Gate 状态、阻断项。

---

## 11. 降级路径

| 不可用项 | 降级方案 |
|---|---|
| OpenSpec 不可用 | Markdown Spec 模板 |
| OpenCode 不可用 | Codex、DeepSeek TUI、Trae、人工 patch |
| OMO 不可用 | 单 Agent + Review Checklist |
| GitHub Actions 不可用 | 本地构建、CTest、smoke、人工 checklist |
| GitHub 暂不可用 | 临时 Work Item 记录，恢复后回写 GitHub |

降级不等于跳过验证，也不等于改变事实源。

---

## 12. 完成定义

```text
Issue completed = PR merged-main + source branch deleted + result written back
```

缺少任一条件，不得标记 completed。
