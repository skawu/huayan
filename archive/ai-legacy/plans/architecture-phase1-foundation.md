# [SUSPENDED] Phase 1: AI Project OS v2 架构落地（基础层）

> **状态**: Superseded by Product First Transition | **日期**: 2026-06-13
> **原因**: Owner 决定切换至产品建设阶段。`/.omo/plans/product-first-transition.md` 替代本计划。
> **ADR 保留**: T1-T4 全部暂缓，ADR 完整保留于 `arch-convergence-report.md`。

## TL;DR

> **核心**: 实现 6 个 Q 项架构决策（ADR-001 至 ADR-005）的基础实施
> **范围**: 创建根目录 PROJECT_CONSTITUTION.md、改革 AGENTS.md、建立 .ai-project-os/
> **非范围**: docs/05-ai-project-os/ 迁移、OpenSpec 集成、CI/CD 改造
> **耗时**: ~1 小时（人工审阅 + 自动化执行）
> **风险**: 低 — 大部分为新文件创建，不修改运行代码

---

## Context

AI Project OS v2 架构决策已完成（6 个 Q 项 × 5 个 ADR），现进入 Phase 1 基础实施。

### 当前状态（实施前）

| 文件/目录 | 现状 | 目标 |
|:----------|:-----|:-----|
| `AGENTS.md` | 200 行，含大量 governance 规则引用 | ~120 行紧凑 Constitution |
| `docs/00-project/project-constitution.md` | 105 行，位置在 docs/ | 提升至根目录 |
| `.ai-project-os/` | **不存在** | 新建 AI Project OS 目录 |
| `.agents/skills/` | ✅ 已是 canonical skills 目录 | 验证即可 |
| `.skills/` | **不存在** | 不必创建（ADR-002 已拒绝） |
| `docs/05-ai-project-os/` | 现有 AI Project OS 文档 | 保持不动（Phase 2 迁移） |

### 架构决策引用

| Q 项 | 决策 | ADR |
|:-----|:-----|:----|
| Q1 | **A**: PROJECT_CONSTITUTION.md 在根目录 | ADR-003 |
| Q2 | **T1**: AGENTS.md 压缩为 120 行 Constitution | ADR-001 |
| Q3 | **A**: gitleaks + 独立编码检查脚本 | ADR-002 |
| Q4 | **B**: `.ai-project-os/` 根目录 | ADR-004 |
| Q5 | **A**: OpenSpec = L1 工程事实源 | ADR-005 |
| Q6 | **接受**: L0 > L1 > L2 > L3 冲突裁决 | ADR-005 |

---

## 实施单元

### T1: 创建根目录 PROJECT_CONSTITUTION.md

**目标**: 将 `docs/00-project/project-constitution.md` 提升至根目录作为 L0 宪法

**做什么**:
- 复制 `docs/00-project/project-constitution.md` 至 `./PROJECT_CONSTITUTION.md`
- 在全文末尾追加以下 3 条新增原则（来源：ADR-003、ADR-005）：
  ```
  ## 事实源层次结构
  
  Huayan 采用四层事实源模型（ADR-005）：
  
  - **L0 — 宪法（Constitution）**：本文件、AGENTS.md、LICENSE。不可覆盖的顶层原则。
  - **L1 — 工程规范（Specifications）**：OpenSpec 格式的规格文档。决定"应该做什么"。
  - **L2 — 执行记录（Execution）**：GitHub Issue/PR。决定"当前在做什么"。
  - **L3 — 通信（Communication）**：聊天记录、会议笔记。仅记录决策过程。
  
  冲突裁决规则：**L0 > L1 > L2 > L3**。
  ```
- 更新文件头部 `Status: canonical` 保持
- 不删除 `docs/00-project/project-constitution.md` 中的原有内容（保持双向一致）

**验收标准**:
- `PROJECT_CONSTITUTION.md` 存在于根目录
- 包含原 105 行全部内容
- 新增"事实源层次结构"章节
- `docs/00-project/project-constitution.md` 不受影响

---

### T2: 改革 AGENTS.md（T1 方案）

**目标**: AGENTS.md 从 200 行压缩至 ~120 行，成为紧凑 Constitution

**原则**:
- 保留：项目定义、必读流程链、AI Agent 工作规范概览、构建/测试命令、技术栈
- 保留：语言规则（中文主体）、安全边界（精简版）
- 移出：详细 governance 规则 → 移至 `.ai-project-os/` 和 `.agents/rules/`
- 移出：PO Proxy 完成定义详情 → 引用 `.ai-project-os/`
- 移出：80% 的代理系统规则 → 引用 `.agents/rules/`
- 链接替换：原内联详细规则 → 引用路径

**关键变更**:
- `AGENTS.md` → 从 200 行 → ~120 行
- `.agents/README.md` → 补充被引用的规则路径
- `docs/05-ai-project-os/` → 暂不变（Phase 2 迁移）
- 所有原 AGENTS.md 中的详细 governance 规则保留在 `.agents/rules/`（原址不变）

**具体内容规划**:
1. 保留 §项目定义（不变）
2. 保留 §AI Project OS 制度主链（精简引用链）
3. 保留 §必读流程（完整路径列表）
4. 精简 §紧凑规则索引：
   - 保留：AGENTS.md 入口规则、.agents/ 唯一性、docs/05-ai-project-os 层级
   - 精简：PO Proxy → 链接至 `.ai-project-os/po-proxy.md`
   - 精简：完成定义 → 链接至 `.ai-project-os/completion-definition.md`
   - 精简：Owner Gate 超时绕过 → 链接至 `.ai-project-os/owner-gate.md`
   - 精简：PR/复核规范 → 引用 `.agents/rules/`
5. 保留 §语言规则
6. 保留 §技术栈
7. 保留 §构建与测试（命令不变）
8. 精简 §安全边界（保留关键条目，详细版移至 `.agents/rules/`）

**验收标准**:
- `AGENTS.md` 行数 100-140 行
- 所有有效链接仍然可访问
- 构建命令完整保留
- 不丢失任何规则含义（规则移至子文件，不删除）
- `grep "AGENTS.md" .omo/plans/architecture-phase1-foundation.md` 不相关

---

### T3: 建立 `.ai-project-os/` 目录

**目标**: 创建根目录 `.ai-project-os/` 作为 AI Project OS 架构文档的规范位置

**做什么**:
- 创建 `.ai-project-os/` 目录
- 创建以下初始文件：

**`.ai-project-os/README.md`**：
```
# AI Project OS - Huayan Implementation

> 本目录是 Huayan 对 AI Project OS 制度的项目级适配文档存储位置。
> 详细规范见 `docs/05-ai-project-os/ai-project-os-core.md`。
>
> 本目录与 `docs/05-ai-project-os/` 保持双向同步。
```

**`.ai-project-os/po-proxy.md`**：
从 AGENTS.md §PO Proxy 角色定义拆出，内容不变：
- 6 项授权列表
- 边界（架构决策/安全审查/Release 批准/合规决策）
- AI 不替代人原则声明

**`.ai-project-os/completion-definition.md`**：
从 AGENTS.md §完成定义 + §Ready-for-Merge 替代路径拆出：
- `Issue completed = PR merged-main + source branch deleted + result written back`
- 缺少源分支删除不得标记 completed
- Ready-for-merge 替代路径条件
- 不适用于安全修复或外部依赖

**`.ai-project-os/owner-gate.md`**：
从 AGENTS.md §Owner Gate 超时绕过拆出：
- 4h 超时规则
- bypass-with-record 流程
- 风险声明必须包含的 4 项内容
- PO Proxy 授权 bypass 规则

**`.ai-project-os/fact-source-model.md`**（新）：
```
# 四层事实源模型（L0-L3）

Huayan 项目采用四层事实源模型（ADR-005）：

| 层级 | 名称 | 内容 | 规范位置 |
|:-----|:-----|:-----|:---------|
| L0 | 宪法 | 项目原则、许可证、AI 入口 | PROJECT_CONSTITUTION.md、AGENTS.md、LICENSE |
| L1 | 工程规范 | 规格文档、ADR | OpenSpec 格式 |
| L2 | 执行记录 | 任务跟踪、审核 | GitHub Issue、PR |
| L3 | 通信 | 决策过程记录 | 聊天记录、会议笔记 |

冲突裁决：L0 > L1 > L2 > L3。
```

**`.ai-project-os/ADR-INDEX.md`**（新）：
记录 ADR-001 至 ADR-005 的摘要索引，每个 ADR 包含：
- 标题、状态（Approved/Proposed/Deprecated）
- 核心决策
- 链接至 `docs/05-ai-project-os/arch-convergence-report.md`

**验收标准**:
- `ls .ai-project-os/` 返回 README.md + po-proxy.md + completion-definition.md + owner-gate.md + fact-source-model.md + ADR-INDEX.md
- 每个文件包含有意义的内容（非空模板）
- 内容与 AGENTS.md 中对应段落一致（仅移出，不修改含义）

---

### T4: 技能目录收敛验证

**目标**: 确认 `.agents/skills/` 是唯一的 canonical skills 目录

**做什么**:
- `.skills/` 已不存在 → ✅
- 检查是否有其他技能注册路径冲突：
  - `.opencode/skills/`（已有 openspec 相关技能）→ 保持兼容层，不做强制迁移
  - `.agents/skills/` → canonical
  - `.opencode/skills/` → OpenCode 工具专属兼容层（符合 tool-adapter-policy.md）

**验证命令**:
```bash
# 确认无 .skills/ 目录
ls -d .skills/ 2>/dev/null || echo "CLEAN: no .skills/"

# 确认所有技能在 .agents/skills/ 中
ls .agents/skills/ 2>/dev/null

# 确认 .opencode/skills/ 仅包含工具专属技能（codegraph, openspec-*, ui-ux-pro-max）
ls .opencode/skills/ 2>/dev/null
```

**验收标准**:
- `.skills/` 不存在
- `.agents/skills/` 包含所有 project-level skills
- `.opencode/skills/` 仅包含 OpenCode 工具适配器技能

---

## 执行顺序

```
T1 (PROJECT_CONSTITUTION.md) → T2 (AGENTS.md 改革) → T3 (.ai-project-os/) → T4 (验证)
```

T1-T3 有轻微依赖（T2 引用 .ai-project-os/ 路径），但可以并行执行后统一验证链接。

**推荐策略**: T1 + T3 并行（无依赖），T2 在 T3 之后（确保链接有效），T4 最后。

---

## 成功标准

- [ ] `PROJECT_CONSTITUTION.md` 存在于根目录，包含四层事实源模型
- [ ] `AGENTS.md` 从 200 行压缩至 100-140 行，所有内容可追溯至子文件
- [ ] `.ai-project-os/` 包含 6 个初始文件，内容完整
- [ ] 技能目录已收敛（`.skills/` 不存在，`.agents/skills/` 是唯一 canonical 来源）
- [ ] 无运行时代码被修改
- [ ] `git status` 变化仅为新增文件和 AGENTS.md 编辑
