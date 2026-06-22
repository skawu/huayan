# ADR Retention List — Huayan Product First Phase

> **日期**: 2026-06-13 | **主体**: ADR-001 至 ADR-005 | **关联 Issue**: #661, #662, #663, #664

---

## Issue 重新评估

### #661: AI资产体系重构

| 组件 | 裁决 | 理由 |
|:-----|:-----|:------|
| AGENTS.md 改革（200→120） | **暂缓** | 当前 200 行工作正常。治理冻结规则 P3 |
| `.agents/skills/` convergence | **已实施** ✅ | `.skills/` 已不存在，已验证 |
| OpenSpec 适配器边界 | **ADR 保留** | 架构决策已记录，实施冻结 |
| gitleaks 集成 | **ADR 保留** | 架构决策已记录，实施冻结 |

**结论**: 保留 ADR-001（AGENTS.md 解耦）、ADR-002（gitleaks）。不实施。

### #662: AI Project OS 与 Huayan 边界

| 组件 | 裁决 | 理由 |
|:-----|:-----|:------|
| `.ai-project-os/` 目录 | **暂缓** | 冻结项 F1。`docs/05-ai-project-os/` 已足够 |
| `.ai-project-os/` → 独立仓库 | **暂缓** | 冻结项 F1。大迁移，零产品价值 |
| AI Project OS 与 .agents 关系 | **ADR 保留** | 当前关系已稳定 |

**结论**: 保留 ADR-004（`.ai-project-os/` 根目录）。不实施。

### #663: OpenSpec 落地方案

| 组件 | 裁决 | 理由 |
|:-----|:-----|:------|
| OpenSpec = L1 工程事实源 | **ADR 保留** | Q5 决策已记录。与产品工作流一致 |
| L0 > L1 > L2 > L3 冲突裁决 | **ADR 保留** | Q6 决策已记录 |
| OpenSpec 适配器实施 | **按需实施** | OpenSpec 已在官方工作流中，使用中持续优化 |
| OpenSpec 工具无关抽象 | **暂缓** | 冻结项 F5。"Practice Driven Abstraction" |

**结论**: 保留 ADR-005（分层事实源模型）。OpenSpec 日常使用正常推进，工具无关抽象冻结。

### #664: PROJECT_CONSTITUTION

| 组件 | 裁决 | 理由 |
|:-----|:-----|:------|
| 根目录 PROJECT_CONSTITUTION.md | **暂缓** | 冻结项 P2。`docs/00-project/project-constitution.md` 已足够 |
| 四层事实源模型写入宪法 | **ADR 保留** | 架构决策已记录 |
| Constitution 持续扩展 | **暂缓** | 冻结范围。不新增治理 |

**结论**: 保留 ADR-003（PROJECT_CONSTITUTION 分层）。不实施。

---

## ADR 保留清单

| ADR | 标题 | 状态 | 实施状态 | 保留位置 | 可恢复性 |
|:----|:-----|:-----|:---------|:---------|:---------|
| 001 | AGENTS.md 解耦 — 120 行 Constitution | ✅ Adopted | ⏸ 暂缓 | `arch-convergence-report.md` §1.2 + §3 | 🟢 完整 |
| 002 | gitleaks + 编码检查脚本 | ✅ Adopted | ⏸ 暂缓 | `arch-convergence-report.md` §2 | 🟢 完整 |
| 003 | PROJECT_CONSTITUTION 分层 | ✅ Adopted | ⏸ 暂缓 | `arch-convergence-report.md` §3 | 🟢 完整 |
| 004 | `.ai-project-os/` 根目录 vs docs/ | ✅ Adopted | ⏸ 暂缓 | `arch-convergence-report.md` §4 | 🟢 完整 |
| 005 | 四层事实源模型 L0-L3 | ✅ Adopted | ⏸ 暂缓 | `arch-convergence-report.md` §7 | 🟢 完整 |

### 保留规则

1. **ADR 不删除**：所有架构决策保持已采纳状态
2. **ADR 可回溯**：`arch-convergence-report.md` 是 ADR 唯一规范源
3. **ADR 可恢复**：解冻条件触发后可按 ADR 实施
4. **ADR 不扩展**：不新增 ADR-006+（除非产品阻塞触发）

---

## Issue 状态更新建议

| Issue | 建议标签 | 建议状态 | 说明 |
|:------|:---------|:---------|:-----|
| #661 | `governance`, `archived` | Close / Archived | ADR 已记录，实施暂缓 |
| #662 | `governance`, `archived` | Close / Archived | ADR 已记录，实施暂缓 |
| #663 | `governance`, `on-hold` | Keep open | OpenSpec 在官方工作流中，按需推进 |
| #664 | `governance`, `archived` | Close / Archived | ADR 已记录，实施暂缓 |

---

## 可交付物完整性验证

- [x] 5 个 ADR 全部在 `arch-convergence-report.md` 中可读
- [x] ADR 包含：问题描述、选项分析、决策理由、实施说明
- [x] Issue 讨论完整保留在 GitHub 记录中
- [x] 6 个 Q 项决策（Q1-Q6）已记录
- [x] 决策可恢复性等级：全部 🟢 完整（无需额外信息可恢复实施）
