# Governance Freeze List

> **签发**: Owner | **日期**: 2026-06-13 | **自动解冻条件**: 见 §3

---

## 1. 冻结范围

以下工作**立即停止**扩展，进入冻结状态。冻结 = 不新增投入、不创建新文件、不推进实施。已有内容（ADR、文档、讨论）保持只读存档。

### 核心冻结项

| # | 冻结项 | 来源 | 冻结原因 |
|:--|:-------|:-----|:---------|
| F1 | **AI Project OS 独立仓库** | Issue #662 | 无产品交付价值。当前 `.agents/` + `AGENTS.md` + `docs/05-ai-project-os/` 足够 |
| F2 | **通用 Agent OS**（跨项目 AI 制度框架） | 架构讨论 | 不满足"产品第一"原则。需求不明，前置依赖不成熟 |
| F3 | **跨工具治理框架**（多 MCP 兼容、多 Agent 适配） | 架构讨论 | 官方工作流已固定（OpenCode + OpenSpec + OMO），无需兼容其余 |
| F4 | **多框架兼容规范** | 架构讨论 | 与 F3 同。当前只有 OMO 生态，无兼容需求 |
| F5 | **工具无关抽象** | ADR-005 延伸讨论 | 与"Practice Driven Abstraction"矛盾。有实际约束时再抽象 |

### 已停止的具体计划

| # | 已停止的工作 | 原计划文件 | 叫停原因 |
|:--|:------------|:-----------|:---------|
| P1 | `.ai-project-os/` 目录创建（6 个文件） | `architecture-phase1-foundation.md` T3 | P2 治理，不提升研发效率 |
| P2 | `PROJECT_CONSTITUTION.md` root 提升 | `architecture-phase1-foundation.md` T1 | P2 治理。`docs/00-project/project-constitution.md` 已足够 |
| P3 | `AGENTS.md` 200→120 行改革 | `architecture-phase1-foundation.md` T2 | P2 治理。当前 200 行不影响日常开发 |
| P4 | `docs/05-ai-project-os/` → `.ai-project-os/` 迁移 | 架构路线图 Phase 2 | 大迁移工作量，零产品价值 |

---

## 2. 冻结治理规则

1. **不新增**：不创建新的 governance 文件、目录、规则
2. **不迁移**：不移动已有的 governance 位置（`docs/05-ai-project-os/` 保持原位）
3. **不重构**：不修改 AGENTS.md 结构（仅增补紧急安全规则时例外）
4. **不创建**：不创建 `.ai-project-os/`、`.skills/`、`.ai-project/` 等新目录
5. **不立项**：不创建新的 Governance/Constitution/AI Project OS Issue

---

## 3. 自动解冻条件

以下任一条件满足时，受影响的冻结项自动解冻：

| 条件 | 触发 | 解冻项 |
|:-----|:-----|:--------|
| C1 | 产品研发因缺少某个 skill 规则而阻塞 | 仅该 skill 相关冻结 |
| C2 | AI Agent 因 AGENTS.md 不清晰产生可测量的错误率 | AGENTS.md 改革 |
| C3 | 工具链变动导致 OpenCode/OpenSpec/OMO 不兼容 | 跨工具适配器 |
| C4 | 新增协作者达到 3+ 人且 onboarding 效率 < 1 天 | PROJECT_CONSTITUTION + Onboarding 文档 |
| C5 | 安全事件直接归因于规则缺失 | 仅该安全域规则 |

冻结自动解冻条件同时满足时，由 Owner 确认后恢复工作。

---

## 4. 例外申请流程

如需在冻结范围内开展工作，需提交简短申请：

```
例外编号: EX-xxx
目标冻结项: F1-F5 / P1-P4
理由: 必须证明满足 §3 任一条件
Owner 裁决: Approve / Reject / Defer
```

---

## 5. 回顾周期

| 周期 | 活动 |
|:-----|:-----|
| 每月 | Owner 审阅冻结列表，判断是否需要调整 |
| 季度 | 评估 C1-C5 条件是否触发 |
| 里程碑 | 每个 P0 版本发布后评估解冻需求 |
