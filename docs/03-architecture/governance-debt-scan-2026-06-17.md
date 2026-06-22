# 治理债务扫描报告 2026-06-17

> 状态：一次性扫描报告
> 范围：全仓库 governance 债务
> 方法：8 路并行扫描（直接工具 + 2 个 explore agent）
> 用途：为 PROJ-089（系统治理扫描）提供证据基线

---

## 1. AGENTS.md——ADR-002 合规检查

| 检查项 | 标准 | 实际 | 状态 |
|--------|------|------|------|
| 总行数 | ~120 | 122 | ⚠️ 边界（超 2 行，原则上通过） |
| 各章节 ≤50 行 | 是 | 每节 ≤30 行 | ✅ |
| 根目录唯一入口 | 是 | 仅 AGENTS.md | ✅ |
| 项目定义（非 SCADA） | 是 | 第 10 行明确定义为"模型驱动工业应用平台" | ✅ |
| 引用 docs/05-ai-project-os/ | 是 | 第 4、22-23、35-37、45-47、66-70、89 行 | ⚠️ ADR-004 迁移后需更新 |

### AGENTS.md 待更新项
- 第 4 行：`docs/05-ai-project-os/` → 需改为 `.ai-project-os/`（ADR-004）
- 第 22-23、35-37、45-47 行：同上
- 第 53 行：`".ai-project" 禁止` 需排除 `.ai-project-os/`（目录非文件）

---

## 2. ADR-003：根目录 PROJECT_CONSTITUTION.md

| 项目 | 值 |
|------|-----|
| 是否存在于根目录 | ❌ **不存在** |
| 建议内容 | 从 `docs/00-project/project-constitution.md` 或 `archive/project-brain/project-constitution.md` 提升或合并 |
| 采用旧 ADR 编号 | PROJ-089 确认是否需要重建 |

---

## 3. ADR-004：根目录 .ai-project-os/

| 项目 | 值 |
|------|-----|
| 是否存在于根目录 | ❌ **不存在** |
| docs/05-ai-project-os/ 文件数 | **50 个**（37 .md + 6 skills/ + 4 worker-profiles/ + 3 README） |
| 迁移目标 | `.ai-project-os/`（根目录隐藏目录） |
| 迁移后需更新文件 | `AGENTS.md`（6 处引用）、`.agents/README.md`（继承关系链）、`docs/03-architecture/` 引用 |
| 迁移后 docs/05-ai-project-os/ | 应保留符号链接或 README 重定向 |

### 需迁移的文件清单

**根文件（15）：**
agent-handoff-index.md, ai-development-standard.md, ai-development-standard-traceability.md, ai-engineering-automation.md, ai-project-os-core.md, ai-project-os-core_EN.md, ai-token-cost-control.md, arch-convergence-report.md, atomic-task-gate.md, atomic-task-local-validation-branch-cleanup.md, batch-pipeline.md, batch-pipeline-self-review-protocol.md, ci-cd-strategy.md, codegraph-index.md, governance.md, huayan-agent-context-pack.md, huayan-implementation-profile.md, huayan-implementation-profile_EN.md, huayan-light-omo-runbook.md, issue-token-budget-and-label-governance.md, local-ai-tooling-quickstart.md, new-chat-handoff.md, owner-gate-wecom-notify.md, po-agent.md, po-worker-coordination-hard-gate.md, rfc-process.md, risk-register.md, role-conversation-record-policy.md, standard-cpp-backend-architecture.md, tool-adapter-operation-playbook.md, tool-adapter-policy.md, tool-adapter-registry.md, tool-directory-boundary.md, worker-local-branch-hygiene.md

**子目录：**
skills/ (6 文件), worker-profiles/ (6 文件)

---

## 4. 交叉引用完整性——断裂引用

| 严重性 | 文件 | 行 | 问题 |
|--------|------|----|------|
| 🔴 严重 | `docs/04-development/document-boundary-rules.md` | 54, 105, 127, 147, 165 | 5 处路径指向已删除目录（`docs/user/`, `docs/product/`, `docs/design/`, `docs/project-brain/`, `docs/epics/`） |
| 🔴 严重 | `docs/05-ai-project-os/ai-engineering-automation.md` | 13 | 将 `docs/project-brain/current-state.md` 列为当前项目状态入口；该文件不存在 |
| 🟡 中 | `docs/archive/ai-executor-rules.md` | 73 | 引用 `docs/developer/executor-workflow-standard.md`——代码库中不存在 |
| 🟡 中 | `docs/07-release/release-gates-v1.md` | 33, 36-37 | 引用 `docs/user/sample-projects-v1.md`——实际在 `archive/user/` |
| 🟡 中 | `docs/07-release/release-assets-v1.md` | 9, 12, 19-20 | 同上 |
| 🟡 中 | `docs/07-release/v1.0-owner-gate-release-decision.md` | 49-50 | 同上 |

### 归档文档中的低风险引用（无需修复）
- `docs/archive/roles/*.md` (9 文件) — 多处引用 project-brain/ 路径（归档角色文件，历史内容）
- `docs/archive/developer/project-operating-system.md` — 引用 project-brain/（已归档）
- `docs/archive/developer/new-chat-handoff.md` — 引用 project-brain/（已归档）
- `docs/archive/audits/full-project-governance-and-delivery-audit-2026-05-14.md` — 提及 project-brain（审计记录）

---

## 5. 过时架构术语——按模式分类

| 严重性 | 模式 | 文件 | 行 | 问题 |
|--------|------|------|----|------|
| 🔴 严重 | SCADA 作为顶层定义 | `docs/01-product/product-strategy.md` | 5, 25, 130, 148 | 定义为"开源 SCADA 基础框架"/"单应用 SCADA"——与"模型驱动工业应用平台"矛盾 |
| 🔴 严重 | SCADA 作为顶层定义 | `docs/01-product/design-language.md` | 7 | "HMI/SCADA 设计系统"——应为"模型驱动工业应用平台" |
| 🔴 严重 | SCADA 作为顶层定义 | `docs/03-architecture/component-catalog.md` | 9 | "future commercial SCADA page work" |
| 🟡 中 | shared/core/services 视为服务层 | `docs/03-architecture/core-services.md` | 5, 21-29, 33-41, 69-71, 80-81 | 将 `shared/core/services/` 视为演进中的服务层，但修正后架构称其为历史混合物 |
| 🟡 中 | Designer 含 backend 暗示 | `docs/01-product/business-architecture.md` | 35 | "Designer should eventually support backend configuration"——可能暗示 Designer 含后端逻辑 |
| 🟢 低 | 通用"backend"用法 | `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` | 146, 409 | "后端操作"、"backend environment"——应明确定位为 Runtime Backend Services |
| 🟢 低 | "前端"泛化引用 | `docs/03-architecture/deployment-architecture.md` | 152 | "前端属性更新"——应为"Runtime Frontend" |
| 🟢 低 | "Runtime service" | `docs/03-architecture/technical-architecture.md` | 300 | "Runtime service boundary specification"——应为 Runtime Backend Services |
| 🟢 低 | 通用"后端" | `docs/03-architecture/designer-offline-online-boundary-v0.1.md` | 36, 38, 41, 42, 65 | 多处使用"后端"指代 Runtime Backend——V0.1 文档通用用法 |
| 🟢 低 | "后端"指代 tag provider | `docs/03-architecture/tag-service-backends.md` | 36, 40, 50, 69, 89 | 用"后端"描述标签源——可能混淆，建议改为"标签源/标签提供者" |

---

## 6. 技能目录治理

| 检查项 | 结果 |
|--------|------|
| `.agents/skills/` 技能数 | 35（含 TEMPLATE.md） |
| `.opencode/skills/` 技能数 | 5（不含 ui-ux-pro-max） |
| 重叠技能 | `ui-ux-pro-max` 同时存在于两者 |
| ADR-001 合规 | ⚠️ `.opencode/skills/` 存在与"唯一规范目录"陈述的张力——但被标记为"兼容层" |
| `.agents/README.md` 未列出的技能 | TEMPLATE.md, coding（但 coding 存在于磁盘上） |

**建议：** 移除 `.opencode/skills/ui-ux-pro-max`（使用 `.agents/skills/ui-ux-pro-max`）；考虑将 OpenSpec 技能（openspec-*）从 `.opencode/skills/` 移至 `.agents/skills/`，或在 `.agents/README.md` 中明确记录并行技能目录的合理性。

---

## 7. 编码与构建基础

| 检查项 | 结果 |
|--------|------|
| 文本编码检查 | ✅ 已通过（285 个文件，排除归档） |
| AGENTS.md 架构术语 | ✅ 正确——第 10 行明确定义 |
| 根目录不含 `.ai-project` 文件 | ✅ 未发现 |

---

## 8. 累计划汇总

| 类别 | 🔴 严重 | 🟡 中 | 🟢 低 | ✅ 干净 |
|------|---------|-------|-------|--------|
| AGENTS.md 结构 | 0 | 0 | 2 | 4 |
| ADR-003/004 缺失 | 2 | 0 | 0 | 0 |
| 断裂引用 | 2 | 3 | 0 | — |
| 过时术语 | 3 | 2 | 5 | — |
| 技能治理 | 0 | 1 | 0 | — |
| 编码检查 | 0 | 0 | 0 | 1 |
| **总计** | **7** | **6** | **7** | **5** |

### 按优先级排序的修复建议

**P0——立即（修复时间 <30 分钟）：**
1. `product-strategy.md` 第 5/25/148 行——SCADA 措辞与定义矛盾
2. `design-language.md` 第 7 行——SCADA 顶层定义

**P1——本周（修复时间 <2 小时）：**
3. `document-boundary-rules.md` 第 54/105/127/147/165 行——5 处目录路径损坏
4. `core-services.md` 添加标题注释——遗留范式文档
5. `component-catalog.md` 第 9 行——"SCADA page work"

**P2——此 sprint（修复时间 <4 小时）：**
6. 创建根目录 `.ai-project-os/` 并迁移 docs/05-ai-project-os/（ADR-004）
7. 创建根目录 `PROJECT_CONSTITUTION.md`（ADR-003）
8. 更新 `AGENTS.md` 引用路径（ADR-004 后）
9. 修复 v1 发布文档中的 `archive/user/` 路径

**P3——积压项目：**
10. 更新 `ai-engineering-automation.md:13`——project-brain 引用
11. 清理 `.opencode/skills/ui-ux-pro-max` 重复
12. 5 处轻微泛化术语补丁
- 本文档是其输出；所有发现的问题都源于代码库扫描，而不是人工审计。

---

## 局限性

- 语义解释：某些"过时术语"判定取决于上下文——报告已标记，但最终分类由项目决策确定。
- 部分过时术语可能具有合理的 V0.1/V0.2 历史原因（记录在文档演进背景中）。
- AGENTS.md ADR-002 "~120 行"指引的意图是保持精炼——122 行符合该意图，但严格来说超了目标值 2 行。
