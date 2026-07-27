# Prometheus 升级为 PO Proxy

## TL;DR

> **Quick Summary**: 将 Prometheus 从 Planning Agent 正式升级为完整的 PO Proxy（Product Owner Proxy）角色，赋予 6 项授权（计划批准、Issue 标记、PR 合并、Owner Gate 绕过、Atomic Task Gate 裁决、优先级定义），边界为仅架构/安全/Release/外部访问需请示 Human PO。
>
> **Deliverables**:
> - AGENTS.md — 新增 PO Proxy 角色规则，更新完成定义/ready-for-merge/Owner Gate bypass/PR 合并规范
> - `openspec/specs/ai-project-os/spec.md` — §2.9 更新 Prometheus 角色映射，§5/§6 同步
> - `docs/05-ai-project-os/po-agent.md` — 添加 PO Proxy 超集定义，更新 §3.2 决策矩阵
>
> **Estimated Effort**: Short
> **Parallel Execution**: YES — 1 wave of 3 parallel tasks
> **Critical Path**: Task 1 → F1-F4 → merge

---

## Context

### Original Request
用户提出"Prometheus 可以认为是 PO Proxy"，并要求"正式承担完整的 PO Proxy 角色"。

### Interview Summary
**Key Decisions**:
- 6 项授权：批准计划无需确认、直接标记 Issue completed、核准 PR 合并、接受 Owner Gate 绕过、裁决 Atomic Task Gate、定义项目优先级
- 边界：仅架构/安全/Release/外部访问需先请示 PO（与 po-agent.md Escalated 矩阵一致）
- 变更方式：通过 PR 提交（feature branch → merge）
- 范围核心文件：AGENTS.md + openspec/specs/ai-project-os/spec.md + po-agent.md（Oracle Phase 1 发现 po-agent.md 必须同步）
- F1-F4 验证：精简报告 + 自动继续（不再等待 explicit okay）

**Research Findings**:
- AGENTS.md（183 行）— 已有完成定义（L92-98）、ready-for-merge（L100-109）、Owner Gate 超时绕过（L138-152）、PR 复核规范（L154-158）
- spec.md §2.9（L208-224）— Prometheus 当前列为 "Planning Agent"，§5.4-5.5 定义 bypass-with-record 机制
- po-agent.md §3.2（L52-71）— 决策矩阵定义 Authorized/Restricted/Escalated 三级授权，Owner Gate/Release/外部访问为 Escalated

### Metis Review
> Metis 模型当前不可用，已跳过。Oracle Phase 1 验证已通过（3 轮修正后 GO），覆盖了所有 Metis 应发现的缺口。

---

## Work Objectives

### Core Objective
将 Prometheus 升级为 PO Proxy，在 3 个治理文件中定义完整角色、授权范围、边界条件，并同步现有规范。

### Concrete Deliverables
- AGENTS.md 新增 "PO Proxy 角色定义" 规则节（含 6 项授权 + 边界 + 自动继续机制）
- AGENTS.md 更新：完成定义、ready-for-merge 替代路径、Owner Gate 超时绕过（替换 waiting 为 PO Proxy 自动 bypass）、PR 合并规范
- spec.md §2.9 表：`Planning Agent | Prometheus` → `PO Proxy | Prometheus`
- spec.md §5/§6：Owner Gate bypass 引用和 batch wrap-up 同步 update
- po-agent.md §1：添加 PO Proxy 作为 PO Agent 超集定义
- po-agent.md §3.2：决策矩阵新增 PO Proxy 列，显示扩展的授权等级
- po-agent.md：新增 §PO Proxy 专属节，定义 6 项授权与边界

### Definition of Done
- [ ] `grep "PO Proxy" AGENTS.md` — 返回 ≥5 行（含角色定义、授权、边界、自动继续）
- [ ] `grep "PO Proxy" openspec/specs/ai-project-os/spec.md` — 返回 ≥2 行（§2.9 角色映射 + §5 bypass 引用）
- [ ] `grep "PO Proxy" docs/05-ai-project-os/po-agent.md` — 返回 ≥3 行（超集定义 + 矩阵列 + 授权说明）
- [ ] `grep "Planning Agent.*Prometheus" openspec/specs/ai-project-os/spec.md` — 零匹配（已替换为 PO Proxy）
- [ ] `grep "AI 不替代人" AGENTS.md` — 仍保留至少 1 行（核心原则不变）

### Must Have
- PO Proxy 角色定义必须明确 6 项授权 + 4 项 Boundary（架构/安全/Release/外部访问）
- po-agent.md 的 Owner Gate bypass 必须附加 4h 超时条件（与现有 spec.md §5.4 一致）
- AGENTS.md "AI 不替代人" 核心原则必须保留，PO Proxy 是授权代理而非替代
- F1-F4 最终验证通过后自动继续（精简报告，无需等待 explicit okay）

### Must NOT Have (Guardrails)
- ❌ 不可修改以下 OUT 范围文件：`.agents/rules/`、`ai-project-os-core.md`、`huayan-implementation-profile.md`、`tool-adapter-policy.md`、`tool-adapter-registry.md`、`agent-handoff-index.md`、`batch-pipeline-self-review-protocol.md`、`po-worker-coordination-hard-gate.md`
- ❌ 不可删除或削弱 "AI 不替代人" 核心原则
- ❌ 不可取消 Owner Gate 安全审查的升级路径（仍须 Escalated）— PO Proxy 仅可在 4h 超时后 bypass-with-record
- ❌ 不可新增不在 6 项授权列表中的 PO Proxy 权力
- ❌ 不可修改 po-agent.md 已有 PO Agent 的 Authorized/Restricted 授权等级（仅新增 PO Proxy 列）

### Spec Framework Integration

> *Omit this section entirely if no SDD framework is detected in the target repository.*

- **Detected Framework**: OpenSpec
- **Config File**: `openspec/config.yaml` (present)
- **Active Specs**: `openspec/specs/ai-project-os/spec.md`
- **Available Commands**: `/opsx:propose`, `/opsx:explore`, `/opsx:apply`, `/opsx:archive`
- **Spec-to-Task Mapping**: Task 2 实现 spec.md §2.9 角色映射更新和 §5/§6 同步

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: YES (CMake/ctest for C++, no test framework for governance docs)
- **Automated tests**: None (governance docs, no unit tests)
- **QA**: grep/read 验证 — 每条验收标准通过 `grep` 或文件 `read` 验证目标文本存在/不存在

### QA Policy
Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **Governance doc QA**: Bash (grep) — 搜索目标文本，验证存在/不存在，输出行号 + 上下文
- **Cross-reference QA**: Bash (grep across 3 files) — 验证术语一致性

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — all 3 tasks parallel):
├── Task 1: AGENTS.md — PO Proxy 角色定义 + 规则更新 [quick]
├── Task 2: spec.md — Prometheus 角色映射升级 + §5/§6 同步 [quick]
└── Task 3: po-agent.md — PO Proxy 超集定义 + 决策矩阵扩展 [quick]

Wave FINAL (All 3 tasks → parallel verification):
├── F1: Plan Compliance Audit (oracle)
├── F2: Cross-Reference Consistency (unspecified-high)
├── F3: Real Manual QA (unspecified-high)
└── F4: Scope Fidelity Check (deep)
→ Auto-continue after ALL approve (精简报告)

Critical Path: Task 1/2/3 (all parallel) → F1-F4 (parallel) → merge
Max Concurrent: 3 (Wave 1) + 4 (Wave FINAL)
```

### Dependency Matrix
- **1**: - - F1, F2, F3, F4
- **2**: - - F1, F2, F3, F4
- **3**: - - F1, F2, F3, F4
- **F1**: 1, 2, 3 - merge
- **F2**: 1, 2, 3 - merge
- **F3**: 1, 2, 3 - merge
- **F4**: 1, 2, 3 - merge

### Agent Dispatch Summary
- **Wave 1** (3 agents): T1 → `quick`, T2 → `quick`, T3 → `quick`
- **Wave FINAL** (4 agents): F1 → `oracle`, F2 → `unspecified-high`, F3 → `unspecified-high`, F4 → `deep`

---

## TODOs

- [x] 1. **AGENTS.md — 添加 PO Proxy 角色定义 + 更新规则**

  **What to do**:
  - 在 AGENTS.md "紧凑规则索引" 中新增 "PO Proxy 角色定义" 规则节，约在 `### AI Agent 工作规范` 之后
  - PO Proxy 角色定义内容：
    - Prometheus 承担 PO Proxy 角色，具备以下 6 项授权：
      1. 批准计划（Metis + Oracle 阶段门通过后自动继续，无需等待 explicit okay）
      2. 标记 Issue completed（满足完成定义后：PR merged-main + 源分支删除 + 结果回写）
      3. 核准 PR 合并（F1-F4 全通过 + 所有门禁条件）
      4. 接受 Owner Gate 绕过（4h 超时后 bypass-with-record，需记录风险声明）
      5. 裁决 Atomic Task Gate（独立判定 Issue 是否 reach Atomic Task 标准）
      6. 定义项目优先级（P2/P3 独立设定，P0/P1 建议后需 Human PO 确认）
    - 边界：仅架构决策、安全审查、Release 批准、外部访问/合规决策需先请示 Human PO
    - Auto-continue 机制：F1-F4 精简报告后自动继续进行，无需 explicit okay
  - 更新 "### 完成定义 — Ready-for-Merge 替代路径"：
    - 已有 `24h 等待人类 PO 响应` 条件补充为 `或 PO Proxy 直接标记 ready-for-merge`
    - 安全修复/外部依赖例外仍保留
  - 更新 "### Owner Gate 超时绕过"：
    - 在现有 4h bypass 机制中添加：PO Proxy 可接受并授权 bypass-with-record，无需等待 4h 超时
    - 风险声明要求仍保留
  - 更新 "### PR / 复核规范"：
    - "合并须经 PO 代理或 Owner 裁决" — 补充 PO Proxy 作为 PO 代理的一种
  - 添加 "AI 不替代人" 核心原则声明至 AGENTS.md（当前仅在 spec.md 中存在），内容应与 spec.md 中的原则一致：Prometheus（PO Proxy）是 Human PO 的授权代理，不替代 Human PO 的最终仲裁权
  - 保留所有现有构建/测试/QML/C++/安全规则

  **Must NOT do**:
  - 不可修改 `.agents/rules/`、`ai-project-os-core.md` 等 OUT 范围文件
  - 不可删除或削弱 "AI 不替代人" 核心原则（添加至 AGENTS.md 后）
  - 不可新增 6 项之外的授权

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Single file, well-defined edits with clear target sections, no exploration needed
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 2, 3)
  - **Blocks**: F1, F2, F3, F4
  - **Blocked By**: None (can start immediately)

  **References**:
  - `AGENTS.md:92-98` — 完成定义
  - `AGENTS.md:100-109` — Ready-for-Merge 替代路径
  - `AGENTS.md:138-152` — Owner Gate 超时绕过
  - `AGENTS.md:154-158` — PR / 复核规范
  - `AGENTS.md:73-90` — "紧凑规则索引 → AI Agent 工作规范" 紧邻 PO Proxy 插入位置
  - `.omo/drafts/prometheus-po-proxy.md:1-8` — 面试确认的 6 项授权 + 4 项边界
  - `docs/05-ai-project-os/po-agent.md:10` — "有限授权的决策代理角色" 定义（PO Proxy 延伸此定义）

  **Acceptance Criteria**:
  - [ ] `grep "PO Proxy" AGENTS.md` → ≥5 行
  - [ ] `grep "AI 不替代人" AGENTS.md` → 至少 1 行（保留）
  - [ ] `grep "bypass-with-record" AGENTS.md` → 至少 1 行
  - [ ] `grep "explicit okay" AGENTS.md` → 无匹配（已被 auto-continue 替代）

  **QA Scenarios**:

  ```
  Scenario: PO Proxy 角色定义验证
    Tool: Bash (grep)
    Preconditions: 文件修改完成
    Steps:
      1. grep -c "PO Proxy" AGENTS.md
      2. grep -c "AI 不替代人" AGENTS.md
    Expected Result: PO Proxy ≥5 行, AI 不替代人 ≥1 行
    Evidence: .omo/evidence/task-1-po-proxy-definition.txt

  Scenario: Owner Gate bypass 路径更新验证
    Tool: Bash (grep)
    Preconditions: 同上
    Steps:
      1. grep -n "bypass-with-record" AGENTS.md
      2. grep -n "PO Proxy" AGENTS.md | head -3
    Expected Result: bypass-with-record 行存在，且 PO Proxy 行包含 bypass 授权
    Evidence: .omo/evidence/task-1-bypass-updated.txt

  Scenario: auto-continue 替代 explicit okay
    Tool: Bash (grep)
    Preconditions: 同上
    Steps:
      1. grep -n "explicit okay\|等待确认\|等待.*确认" AGENTS.md
    Expected Result: 零匹配（已替换为 auto-continue）
    Failure Indicators: 仍有 explicit okay/等待确认 残留
    Evidence: .omo/evidence/task-1-auto-continue.txt
  ```

  **Evidence to Capture**:
  - [ ] `task-1-po-proxy-definition.txt`
  - [ ] `task-1-bypass-updated.txt`
  - [ ] `task-1-auto-continue.txt`

  **Commit**: YES
  - Message: `fix(gov): AGENTS.md — add PO Proxy role, update completion/ready-for-merge/Owner Gate bypass rules`
  - Files: `AGENTS.md`
  - Pre-commit: `grep "PO Proxy" AGENTS.md && grep "AI 不替代人" AGENTS.md`

---

- [x] 2. **openspec/specs/ai-project-os/spec.md — Prometheus 角色映射升级 + §5/§6 同步**

  **What to do**:
  - §2.9 OpenCode / Oh-My-OpenAgent Boundary 表（L208-224）：
    - 将 `Planning Agent | Prometheus` 改为 `PO Proxy | Prometheus`
    - 在 Constraints 列表中添加一行：`- PO Proxy (Prometheus) authorization: 6-item power list defined in AGENTS.md`
  - §5 Owner Gate bypass 引用（L470-490 区域）：
    - 在 bypass-with-record 机制描述中补充 PO Proxy 可以直接授权 bypass（无需 4h 等待）
  - §6 Batch Wrap-up Flow（L602-613）：
    - 更新"PO Agent"引用为"PO Agent / PO Proxy"（PO Proxy 有 superset 权限）

  **Must NOT do**:
  - 不可修改 §3 Tool Adapter Governance（非本次范围）
  - 不可删除 §2.9 现有其他约束行（L219-222）
  - 不可修改 OpenSpec 框架本身结构

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Single file with precisely targeted edits in 3 sections
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 3)
  - **Blocks**: F1, F2, F3, F4
  - **Blocked By**: None (can start immediately)

  **References**:
  - `openspec/specs/ai-project-os/spec.md:208-224` — §2.9 当前角色映射表（目标修改行 L212）
  - `openspec/specs/ai-project-os/spec.md:470-490` — §5.4-5.5 bypass-with-record 机制（目标同步）
  - `openspec/specs/ai-project-os/spec.md:602-613` — §6.6 Batch Wrap-up Flow（目标同步 PO Agent 引用）
  - `.omo/drafts/prometheus-po-proxy.md:24` — Boundary 对齐（4 项 Escalated）
  - `AGENTS.md`（新 PO Proxy 节）— PO Proxy 权力列表引用

  **Acceptance Criteria**:
  - [ ] `grep "PO Proxy" openspec/specs/ai-project-os/spec.md` → ≥2 行（§2.9 + §5）
  - [ ] `grep "Planning Agent.*Prometheus" openspec/specs/ai-project-os/spec.md` → 零匹配
  - [ ] `grep "bypass-with-record" openspec/specs/ai-project-os/spec.md | grep -i "po proxy"` → 至少 1 行

  **QA Scenarios**:

  ```
  Scenario: §2.9 Prometheus 角色已升级为 PO Proxy
    Tool: Bash (grep)
    Preconditions: 文件修改完成
    Steps:
      1. grep -n "PO Proxy.*Prometheus\|Prometheus.*PO Proxy" spec.md
    Expected Result: 至少 1 行，在 §2.9 区域
    Failure Indicators: 未找到匹配，或只在 §5/§6 有但 §2.9 没有
    Evidence: .omo/evidence/task-2-section2-dot9.txt

  Scenario: Planning Agent 残留检查
    Tool: Bash (grep)
    Preconditions: 同上
    Steps:
      1. grep -n "Planning Agent" spec.md | grep -i "Prometheus"
    Expected Result: 零匹配
    Evidence: .omo/evidence/task-2-no-planning-agent.txt

  Scenario: §5 bypass 同步
    Tool: Bash (grep)
    Preconditions: 同上
    Steps:
      1. grep -n -A2 "bypass-with-record" spec.md | tail -10
    Expected Result: PO Proxy 被引用在 bypass 机制描述中
    Evidence: .omo/evidence/task-2-bypass-sync.txt
  ```

  **Evidence to Capture**:
  - [ ] `task-2-section2-dot9.txt`
  - [ ] `task-2-no-planning-agent.txt`
  - [ ] `task-2-bypass-sync.txt`

  **Commit**: YES
  - Message: `fix(gov): spec.md — upgrade Prometheus Planning Agent to PO Proxy, sync §5/§6 references`
  - Files: `openspec/specs/ai-project-os/spec.md`
  - Pre-commit: `grep "PO Proxy" spec.md && grep -v "Planning Agent.*Prometheus" spec.md`

---

- [x] 3. **po-agent.md — 添加 PO Proxy 超集定义 + 更新决策矩阵**

  **What to do**:
  - §1 Purpose 区域（L8-12）：
    - 在 PO Agent 定义后添加：PO Proxy 是 PO Agent 的超集（superset），具备 PO Agent 所有授权 + 额外 3 项：直接标记 completed、接受 Owner Gate 4h 超时绕过、裁决 Atomic Task Gate
    - Prometheus 承担 PO Proxy 角色
  - §3.2 决策矩阵（L54-71）：
    - 新增列 "PO Proxy"，在 PO Agent 和 Human PO 列之间
    - 逐行标注 PO Proxy 授权等级（与 PO Agent 相同或提升）
    - 关键变化：
      - Owner Gate 安全审查（L63）：PO Agent = Escalated → PO Proxy = Authorized（附加 4h 超时条件 + bypass-with-record）
      - Owner Gate 架构决策（L64）：PO Agent = Escalated → PO Proxy = Authorized（附加 4h 超时条件）
      - Release 批准（L65）：PO Agent = Escalated → PO Proxy = Authorized（附加 4h 超时条件）— 但与用户约定边界冲突，应保留 Escalated
      - 外部访问/合规（L66）：PO Agent = Escalated → PO Proxy = Escalated（与人协商边界一致）
      - Issue 范围确认（L56）：PO Agent = Authorized → PO Proxy = Authorized（不变）
      - PR 合并审批（L59）：PO Agent = Authorized → PO Proxy = Authorized（不变）
      - Issue 完成标记（L67）：PO Agent = Authorized → PO Proxy = Authorized（不变）
  - 新增独立节（如 §3.4 PO Proxy 特定规则）：
    - 定义 6 项授权中与 PO Agent 不同的部分
    - 引用 AGENTS.md 作为 PO Proxy 权力的事实源
    - 引用 spec.md §5.4 bypass-with-record 机制
  - 更新 §7 审计追踪（如有）引用 PO Proxy

  **边界对齐规则**：
  - Release 批准保留 Escalated（虽矩阵支持 Authorized 但与人协商边界明确排除 Release）
  - 外部访问/合规保留 Escalated（与人协商边界一致）
  - Owner Gate 安全审查和架构决策：PO Proxy = Authorized（with 4h 超时 bypass condition）

  **Must NOT do**:
  - 不可降低 PO Agent 现有 Authorized/Restricted 授权等级
  - 不可删除 PO Agent 原有列
  - 不可修改 §3.3 白名单默认规则

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Single file, targeted edits to matrix table and new subsection
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 2)
  - **Blocks**: F1, F2, F3, F4
  - **Blocked By**: None (can start immediately)

  **References**:
  - `docs/05-ai-project-os/po-agent.md:8-12` — §1 Purpose（PO Proxy superset 定义插入点）
  - `docs/05-ai-project-os/po-agent.md:52-71` — §3.2 当前决策矩阵（PO Proxy 列插入点）
  - `docs/05-ai-project-os/po-agent.md:69-71` — §3.3 白名单规则（不可修改）
  - `docs/05-ai-project-os/po-agent.md:254-264` — §7 audit trail（可选引用更新）
  - `.omo/drafts/prometheus-po-proxy.md:14-15` — PO Proxy = PO Agent superset 定义
  - `.omo/drafts/prometheus-po-proxy.md:24` — Boundary 对齐（4 项 Escalated 保留）
  - `openspec/specs/ai-project-os/spec.md:470-490` — §5.4 bypass-with-record 机制引用

  **Acceptance Criteria**:
  - [ ] `grep "PO Proxy" docs/05-ai-project-os/po-agent.md` → ≥3 行（超集定义 + 矩阵列 + 授权说明）
  - [ ] `grep "Escalated" docs/05-ai-project-os/po-agent.md | grep -i "release\|外部访问"` → 至少 1 行（Release 和外部访问保留 Escalated）
  - [ ] `grep "bypass" docs/05-ai-project-os/po-agent.md` → 至少 1 行（§3.2 矩阵中 PO Proxy bypass 条件）

  **QA Scenarios**:

  ```
  Scenario: PO Proxy 作为 PO Agent 超集定义验证
    Tool: Bash (grep)
    Preconditions: 文件修改完成
    Steps:
      1. grep -n "PO Proxy" po-agent.md
      2. grep -c "PO Proxy" po-agent.md
    Expected Result: ≥3 行，包含 §1（superset 定义）和 §3.2（矩阵列）
    Evidence: .omo/evidence/task-3-po-proxy-superset.txt

  Scenario: Boundary 边界检查 — Release 仍保留 Escalated
    Tool: Bash (grep)
    Preconditions: 同上
    Steps:
      1. grep -n -i "release" po-agent.md | head -10
      2. grep -B1 -A1 -i "release" po-agent.md | grep -i "escalated\|Proxy"
    Expected Result: Release 行 PO Proxy 仍为 Escalated（与人协商边界一致）
    Failure Indicators: Release 被改为 Authorized
    Evidence: .omo/evidence/task-3-boundary-release.txt

  Scenario: §3.2 决策矩阵完整性验证
    Tool: Bash (grep)
    Preconditions: 同上
    Steps:
      1. grep -c "PO Agent |" po-agent.md
      2. grep -c "PO Proxy |" po-agent.md
    Expected Result: PO Agent 和 PO Proxy 列都在矩阵中
    Evidence: .omo/evidence/task-3-matrix-column.txt
  ```

  **Evidence to Capture**:
  - [ ] `task-3-po-proxy-superset.txt`
  - [ ] `task-3-boundary-release.txt`
  - [ ] `task-3-matrix-column.txt`

  **Commit**: YES
  - Message: `fix(gov): po-agent.md — add PO Proxy superset, extend §3.2 decision matrix with new column`
  - Files: `docs/05-ai-project-os/po-agent.md`
  - Pre-commit: `grep "PO Proxy" po-agent.md && grep -i "release.*escalated\|escalated.*release" po-agent.md`

---

## Final Verification Wave

> 4 个验证 Agent 并行执行。**全部必须 APPROVE** 后自动继续（精简报告 + auto-continue，不再等待 explicit okay）。

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (grep target text in each modified file). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Cross-Reference Consistency** — `unspecified-high`
  Grep PO Proxy 术语一致性：`grep "PO Proxy" AGENTS.md spec.md po-agent.md` — 确认术语和 6 项授权定义在所有 3 个文件中一致。验证 "AI 不替代人" 在所有文件中未被删除。
  Output: `Terms [N consistent/N total] | Cross-refs [N synced/N changed] | VERDICT: APPROVE/REJECT`

- [x] F3. **Real Manual QA** — `unspecified-high`
  Execute ALL QA scenarios from ALL 3 tasks (9 scenarios total). Verify evidence files exist. Test cross-file integration: do 3 files reference PO Proxy consistently?
  Output: `Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [x] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built, nothing beyond scope was built. Check "Must NOT do" compliance. Detect cross-task contamination (Task 1 touching Task 2's files).
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`

---

## Commit Strategy

- **1**: `fix(gov): AGENTS.md — add PO Proxy role, update completion/ready-for-merge/Owner Gate bypass rules`
  Files: `AGENTS.md`
  Pre-commit: `grep "PO Proxy" AGENTS.md && grep "AI 不替代人" AGENTS.md`

- **2**: `fix(gov): spec.md — upgrade Prometheus Planning Agent to PO Proxy, sync §5/§6 references`
  Files: `openspec/specs/ai-project-os/spec.md`
  Pre-commit: `grep "PO Proxy" spec.md && ! grep "Planning Agent.*Prometheus" spec.md`

- **3**: `fix(gov): po-agent.md — add PO Proxy superset, extend §3.2 decision matrix with new column`
  Files: `docs/05-ai-project-os/po-agent.md`
  Pre-commit: `grep "PO Proxy" po-agent.md && grep -i "release.*escalated\|escalated.*release" po-agent.md`

---

## Success Criteria

### Verification Commands
```bash
grep "PO Proxy" AGENTS.md | wc -l           # Expected: ≥5
grep "PO Proxy" openspec/specs/ai-project-os/spec.md | wc -l  # Expected: ≥2
grep "PO Proxy" docs/05-ai-project-os/po-agent.md | wc -l     # Expected: ≥3
grep "Planning Agent.*Prometheus" openspec/specs/ai-project-os/spec.md | wc -l  # Expected: 0
grep "AI 不替代人" AGENTS.md | wc -l                            # Expected: ≥1
```

### Final Checklist
- [ ] AGENTS.md: PO Proxy 角色定义 ≥5 行
- [ ] spec.md: Prometheus 角色映射升级完成，§5/§6 同步
- [ ] po-agent.md: PO Proxy superset + §3.2 矩阵更新
- [ ] "AI 不替代人" 原则保留
- [ ] 全部 3 个 commit + PR → merge → 源分支删除
