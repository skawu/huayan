# Huayan AI 协作执行偏差、文档乱码与任务未入池专项审计报告

> Issue：#111  
> 日期：2026-05-13  
> 等级：P0  
> 审计类型：AI 协作执行偏差 / 文档编码事故 / 任务流转治理专项审计  
> 适用范围：#102 - #110、AI Project OS 批次、文档治理批次、编码检查防回归

---

## 1. 背景

Huayan 文档治理与 AI Project OS 批次已合并多个 PR，并创建收口 PR #110。用户在 GitHub 查看新文档时发现中文乱码。经检查，部分文件内容已经被写入为字面量 `????`，说明问题不是浏览器显示问题，也不是 GitHub 渲染问题，而是文本内容在提交前或提交时已经被破坏。

本问题同时暴露出三类偏差：

1. 文档生成或写入链路存在编码/字符替换问题。
2. PR 合并前验收未覆盖中文可读性和乱码检查。
3. 复杂任务没有严格先进入 GitHub Issue 任务池，而是由聊天直接驱动批量 PR。

---

## 2. 审计范围

本次审计覆盖：

- #102 文档治理方案与目录设计。
- #103 文档盘点清单。
- #104 新目录骨架与 canonical 文档迁移。
- #105 AI Project OS 设计文档。
- #106 旧文档归档与接手规则更新。
- #107 AI Project OS schema。
- #108 AI Project OS tools。
- #109 AI Project OS GitHub Actions。
- #110 批次收口 PR。

检查路径包括：

```text
docs/00-project/
docs/01-product/
docs/02-architecture/
docs/03-design/
docs/04-development/
docs/05-ai-project-os/
docs/06-epics/
docs/07-audits/
docs/08-records/
docs/09-archive/
schemas/ai-governance/
tools/ai-governance/
.github/workflows/ai-*.yml
```

---

## 3. 主要发现

### 3.1 文件内容已经不可逆损坏

受影响文档不是编码声明错误，而是正文中已经出现字面量 `????`。这代表原始中文在写入前或写入过程中被替换，不能通过重新指定 UTF-8 恢复。

典型文件包括：

- `docs/00-project/project-positioning.md`
- `docs/00-project/document-governance.md`
- `docs/00-project/document-inventory.md`
- `docs/00-project/current-state.md`
- `docs/00-project/decision-log.md`
- `docs/01-product/README.md`
- `docs/02-architecture/README.md`
- `docs/03-design/README.md`
- `docs/04-development/README.md`
- `docs/05-ai-project-os/README.md`
- `docs/05-ai-project-os/new-chat-handoff.md`
- `docs/05-ai-project-os/ai-project-os.md`
- `docs/05-ai-project-os/role-skills.md`
- `docs/05-ai-project-os/governance-engine.md`
- `docs/05-ai-project-os/action-dispatcher.md`
- `docs/05-ai-project-os/memory-and-audit.md`
- `docs/05-ai-project-os/rfc-process.md`
- `docs/06-epics/README.md`
- `docs/07-audits/README.md`
- `docs/08-records/README.md`
- `docs/09-archive/historical/README.md`
- `docs/09-archive/superseded/README.md`
- `tools/ai-governance/README.md`

### 3.2 关联 PR

主要关联 PR：

| PR | 影响判断 |
| --- | --- |
| #102 | 引入或影响文档治理文档 |
| #103 | 引入或影响文档盘点清单 |
| #104 | 影响 `docs/00-project/` 及多个目录 README，是主要风险来源之一 |
| #105 | 影响 `docs/05-ai-project-os/` 设计文档 |
| #106 | 影响 handoff 和 archive 文档 |
| #108 | 影响 `tools/ai-governance/README.md` |
| #110 | 不是根因，但在收口时暴露 current-state 乱码，且不应在修复前合并 |

### 3.3 #110 存在收口误判

#110 目标是收口 AI Project OS 文档治理批次，但该批次存在 P0 乱码事故，因此 #110 不应进入 ready-to-merge。

处理结果：#110 已转为 draft，并留言说明 pending #111。

---

## 4. 根因分析

初步根因不是 UTF-8 文件读取失败，而是 AI / 工具 / 执行环境在生成或写入文档时，将中文字符替换为了问号，然后以 UTF-8 文本提交。

直接原因：

1. 文件写入链路缺少文本编码检查。
2. PR 验收只关注文件存在、CI、behind 0，没有检查中文可读性。
3. 文档批量 PR 中没有人工抽样阅读关键文档。
4. AI 执行者没有在提交前运行乱码检测。

治理原因：

1. 复杂任务未先完整进入 GitHub Issue 任务池。
2. 聊天直接驱动多 PR 批次，缺少统一验收清单。
3. Codex / AI 执行与 ChatGPT 项目负责人之间没有形成强制回写和审计闭环。

---

## 5. 责任偏差判断

### ChatGPT 项目负责人偏差

- 未先将完整任务纳入 GitHub Issue 任务池再推动多 PR 批次。
- 对批量文档 PR 的验收标准不够细，没有要求检查中文可读性。
- 过早推进 #110 收口判断，忽略了 P0 质量风险。

### Codex / AI 执行者偏差

- 写入文档后未验证中文内容是否可读。
- 没有运行或提供编码检查结果。
- 只满足“文件已创建”级别验收，没有满足“内容可读、可追溯、可执行”级别验收。

### PR 验收机制偏差

- CI 缺少文档编码和乱码检查。
- docs-only PR 没有中文内容质量检查。
- Merge Gate 没有把高密度问号、replacement char、mojibake 纳入失败条件。

---

## 6. 修复策略

由于部分文件中文已经不可逆丢失，本修复采用“按文件职责重建可读中文”的策略，而不是伪恢复原句。

修复范围包括：

- 修复 `docs/00-project/` 关键入口文档。
- 修复 `docs/05-ai-project-os/` 核心治理文档。
- 修复目录 README。
- 修复 `tools/ai-governance/README.md`。
- 新增文本编码检查脚本。
- 新增 GitHub Actions 编码检查 workflow。

---

## 7. 防回归机制

新增脚本：

```text
tools/ai-governance/check_text_encoding.py
```

检查内容：

- UTF-8 解码失败。
- Unicode replacement char。
- 高密度问号，例如连续 4 个问号。
- 常见 mojibake 标记。

新增 workflow：

```text
.github/workflows/text-encoding-check.yml
```

该 workflow 在 push 和 pull_request 到 main 时执行，命中乱码即失败。

---

## 8. 对 #110 的裁决

#110 必须继续暂停，直到满足以下条件：

1. 本 P0 修复 PR 合并 main。
2. 文档乱码修复完成。
3. 编码检查 workflow 通过。
4. #110 基于最新 main 重新审查。
5. 项目负责人重新判断 #110 是继续合并、重写，还是关闭替代。

---

## 9. 验收标准

- [x] 暂停 #110 合并推进。
- [x] #110 已转为 draft。
- [x] 已输出正式审计报告到 `docs/07-audits/`。
- [x] 已修复已识别乱码 Markdown 文件的核心内容。
- [x] 已新增文本编码检查脚本。
- [x] 已新增编码检查 workflow。
- [ ] 修复 PR CI 通过。
- [ ] 修复 PR merged-main。
- [ ] #111 关闭前确认 #110 后续处理策略。

---

## 10. 结论

本次问题是 P0 级 AI 协作治理事故，不是单个文档错别字问题。修复重点不只是恢复可读中文，还必须把“任务入池、PR 验收、编码检查、审计归档、人工确认”固化为执行闭环。

修复完成前，不得声明 AI Project OS 文档治理批次完成。
