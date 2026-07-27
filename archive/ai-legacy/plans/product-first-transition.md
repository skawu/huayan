# Huayan Product First Transition Plan

> **状态**: Adopted | **日期**: 2026-06-13 | **签发人**: Owner
> **替换**: 所有 Phase 1 架构实施计划（`.omo/plans/architecture-phase1-foundation.md` 不执行）

---

## 1. 战略转向

Huayan 完成 AI 治理体系建设第一阶段。项目正式进入**产品建设阶段（Product Delivery Phase）**。

### 已具备能力

| 能力 | 状态 |
|:-----|:-----|
| OpenCode 工作流 | ✅ 稳定运行 |
| OpenSpec 工作流 | ✅ 可用 |
| OMO Skill 体系 | ✅ `.agents/skills/` 31 skills |
| 多 Agent 协作机制 | ✅ Prometheus → Sisyphus-Junior 链 |
| GitHub 协作机制 | ✅ Issue → PR → Merge 流程 |

### 核心原则

**原则 1 — Product First**
治理服务于产品。任何治理工作必须证明：
- 提升研发效率
- 提升产品质量
- 提升产品可维护性
否则不予立项。

**原则 2 — Practice Driven Abstraction**
采用：实践 → 总结 → 抽象。
不采用：预先抽象 → 等待验证。

### 官方工作流

```
OpenCode + OpenSpec + Oh-My-OpenAgent（OMO）
```

当前阶段不以工具无关性为目标。优先保证该工作流稳定运行。未来出现明确约束再抽象。

---

## 2. Issue 优先级（重排）

| 优先级 | 领域 | 说明 |
|:-------|:-----|:-----|
| **P0** | Runtime、Designer、IEC61499、Streaming、Coal Mine | 产品核心交付 |
| **P1** | OpenCode、OpenSpec、OMO 集成优化 | 工作流稳定性与效率 |
| **P2** | Governance、Constitution、AI Project OS | 治理类，冻结 |

---

## 3. 已交付成果清单

以下治理工作已完成，进入维护模式（不继续扩展）：

### 架构决策（已归档）

| ADR | 标题 | 状态 | 位置 |
|:----|:-----|:-----|:-----|
| ADR-001 | AGENTS.md 解耦 — 120 行 Constitution | ✅ Adopted | `arch-convergence-report.md` |
| ADR-002 | gitleaks + 编码检查脚本 | ✅ Adopted | `arch-convergence-report.md` |
| ADR-003 | PROJECT_CONSTITUTION 分层 | ✅ Adopted | `arch-convergence-report.md` |
| ADR-004 | `.ai-project-os/` 根目录 vs docs/ | ✅ Adopted | `arch-convergence-report.md` |
| ADR-005 | 四层事实源模型 L0-L3 | ✅ Adopted | `arch-convergence-report.md` |

### 实际交付物

| 交付物 | 状态 |
|:-------|:-----|
| `AGENTS.md` 200 行治理规则（紧凑规则索引） | ✅ 稳定 |
| `.agents/` 目录体系（README.md + skills/ + rules/） | ✅ 稳定 |
| `docs/05-ai-project-os/` AI Project OS 文档 | ✅ 稳定 |
| 4 个架构 Issue（#661-#664）讨论记录 | ✅ 已归档 |
| `arch-convergence-report.md` 完整收敛报告 | ✅ 已归档 |

---

## 4. 产品阶段工作流

### 日研发流程

```
Issue (GitHub) 
  → OpenSpec（规格定义，需要时）
  → Prometheus（计划）
  → Sisyphus-Junior（实施）
  → PR（含验证证据）
  → Merge
```

### 治理介入条件

仅在以下情况启动治理相关工作：
1. 产品研发流程出现明确阻塞（如 skill 缺失导致无法实施某功能）
2. 工作流效率下降可测量（如 PR 周期超过基准线 2x）
3. 安全事件直接触发

---

## 5. 过渡动作清单

| # | 动作 | 优先级 | 归属 |
|:--|:-----|:-------|:-----|
| A1 | 将 4 个架构 Issue（#661-#664）标记为 `Archived/Deferred`（ADR 已记录） | 立即 | P2 |
| A2 | 确认 5 个 ADR 记录完整，具备可恢复性 | 立即 | P2 |
| A3 | 冻结 `.ai-project-os/` 创建计划 | 立即 | - |
| A4 | 冻结 AGENTS.md 改革（保持当前 200 行） | 立即 | - |
| A5 | 冻结 `docs/05-ai-project-os/` 迁移 | 立即 | - |
| A6 | 重新以 P0 产品工作流启动下一个 Issue | 持续 | P0 |
