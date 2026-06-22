# Huayan AI Agent 技能治理与映射

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Issue: #681

本目录是 Huayan 共享技能的治理、索引、审查和映射入口。

---

## 1. 定位

`.agents/skills/` 是仓库可发现的唯一 canonical 技能资产目录。

`docs/05-ai-project-os/skills/` 不保存可执行 Skill 副本，只保存治理规范、Registry、评估记录和外部引用审查记录。

---

## 2. 当前治理文件

| 文件 | 状态 | 说明 |
|---|---|---|
| `skill-governance-standard.md` | active | Skills 生命周期、风险等级、准入、禁用、外部 Skill Pack 和变更流程。 |
| `skills-registry.md` | active | 31 个 `.agents/skills/*/SKILL.md` 的状态、风险、Owner Gate 和验证边界。 |
| `agent-development-skills-evaluation.md` | reference | Agent 开发辅助技能评估记录。 |

---

## 3. canonical 技能源

`.agents/skills/` 当前登记 31 个 Skill，具体状态以 `skills-registry.md` 为准。

分类包括：

- Core
- Workflow
- Planning
- Review
- Governance
- Debug
- Utility
- Design
- Migration

`.agents/README.md` 保留快速索引；`skills-registry.md` 负责结构化治理清单。两者必须保持一致。

---

## 4. 外部技能规则

外部 Skill Pack 默认不得启用。

外部技能只能先作为 reference 记录，完成许可证、供应链、安全性、权限边界和可维护性审查后，才能通过 Owner Gate 转写为本地 Skill。

禁止直接把外部 Skill Pack 复制到 `.agents/skills/` 并默认启用。

---

## 5. 与 Worker Profile 的关系

- Worker Profile 定义角色、权限边界、默认读取路径和回写规则。
- Skill 定义可复用的任务流程。
- Registry 定义 Skill 是否可用、是否受限、是否触发 Owner Gate。

Worker Profile 不得覆盖 Skills Governance Standard 或 Skills Registry。

---

## 6. 治理边界

本目录：

- 不替代 `AGENTS.md`。
- 不替代 AI Project OS Core / Huayan Profile / Tool Adapter Policy。
- 不授权非原子工作。
- 不授权外部 Skill Pack 默认启用。
- 不授权自动合并、自动关闭 Issue 或自动发布。
