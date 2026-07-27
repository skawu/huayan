# PO Proxy 覆盖修复计划

## TL;DR

> **Quick Summary**: 恢复被 docs/ai-os-root-entry-align 分支合并覆盖的 PO Proxy 授权内容到 AGENTS.md
>
> **Deliverables**:
> - AGENTS.md: 恢复 PO Proxy 角色定义（6项授权 + 边界 + AI不替代人声明）
> - AGENTS.md: 恢复 Ready-for-Merge 替代路径（含 PO Proxy 核准）
> - AGENTS.md: 恢复 Owner Gate 超时绕过（含 PO Proxy 直接授权）
> - AGENTS.md: 更新 PR 复核规范（含 PO Proxy）
>
> **Estimated Effort**: Quick
> **Parallel Execution**: NO — single file, sequential edits
> **Critical Path**: 4 edits → verify

---

## Context

### 问题描述

在之前的批量分支合并工作中，`docs/ai-os-root-entry-align` 分支（commit `28e8980`）使用 `--strategy-option theirs` 策略合并，其版本不含 PO Proxy 内容，覆盖了之前 `2d0fa52` (fix(gov): PO Proxy) 提交对 AGENTS.md 的所有修改。

### 受影响内容

以下在 PO Proxy 计划中已完成 [x] 的任务被覆盖丢失：

| # | 内容 | 当前状态 |
|---|---|---|
| 1 | PO Proxy 角色定义（6项授权 + 4项边界 + AI不替代人） | ❌ 缺失 |
| 2 | 完成定义 — Ready-for-Merge 替代路径（含 PO Proxy 核准） | ❌ 缺失 |
| 3 | Owner Gate 超时绕过（含 PO Proxy 直接授权） | ❌ 缺失 |
| 4 | PR/复核规范中的 "(含 PO Proxy)" | ❌ 缺失 |

### 原始来源

commit `2d0fa52` 的 `diff --git a/AGENTS.md` 包含完整 PO Proxy 修改。

---

## Work Objectives

### Core Objective
恢复 AGENTS.md 中 4 处 PO Proxy 授权内容

### Concrete Deliverables
- AGENTS.md: PO Proxy 角色定义节 ✓
- AGENTS.md: Ready-for-Merge 替代路径节 ✓
- AGENTS.md: Owner Gate 超时绕过节 ✓
- AGENTS.md: PR 复核规范 PO Proxy 引用 ✓

### Must Have
- 6 项授权 + 4 项边界必须与 po-agent.md 和 spec.md 一致
- "AI 不替代人" 原则必须保留
- PO Proxy 内容插入在当前 AGENTS.md 的适当位置，不破坏现有结构

### Must NOT Have
- 不可修改 po-agent.md 或 spec.md（它们未被覆盖）
- 不可引入超出原始 PO Proxy 定义的新内容

---

## TODOs

- [ ] 1. **AGENTS.md — 恢复 PO Proxy 角色定义节**

  **What to do**:
  - 在当前 AGENTS.md 的 `### 紧凑规则索引 → AI Agent 工作规范` 末尾（line 87）和 `### 完成定义`（line 89）之间插入 PO Proxy 角色定义节
  - 插入内容：
    ```
    ### PO Proxy 角色定义
    
    **Prometheus** 承担 **PO Proxy（Product Owner Proxy）** 角色，是 Human PO 的授权代理，具备以下 6 项授权：
    
    1. **批准计划自动继续** — Metis + Oracle 阶段门通过后，F1-F4 精简报告后自动继续进行下一阶段，无需等待人工确认。
    2. **标记 Issue completed** — 满足完成定义（PR merged-main + 源分支删除 + 结果回写）后直接标记为完成。
    3. **核准 PR 合并** — F1-F4 全通过且满足所有门禁条件后，可直接核准合并。
    4. **接受 Owner Gate 绕过** — Owner Gate pending 超过 4h 后，授权 Agent 执行 bypass-with-record（需记录风险声明）。
    5. **裁决 Atomic Task Gate** — 独立判定 Issue 是否达到 Atomic Task 标准（标签、范围、验收条件、Owner Gate 检查）。
    6. **定义项目优先级** — P2/P3 独立设定；P0/P1 建议后需 Human PO 最终确认。
    
    **边界（须先请示 Human PO）**：
    - 架构决策
    - 安全审查
    - Release 批准
    - 外部访问 / 合规决策
    
    PO Proxy 是 AI 治理体系中的有限授权决策角色，**不替代 Human PO 的最终仲裁权**。
    
    > **AI 不替代人**：Prometheus（PO Proxy）是 Human PO 的授权代理，不替代 Human PO 的最终仲裁权。
    ```

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Sequential — Task 1 must complete before Tasks 2-4 can verify

  **QA Scenarios**:
  ```
  Scenario: PO Proxy 角色定义验证
    Tool: Bash (grep)
    Steps:
      1. grep -c "PO Proxy" AGENTS.md
      2. grep -c "AI 不替代人" AGENTS.md
    Expected Result: PO Proxy ≥5 行, AI 不替代人 ≥1 行
    Evidence: .omo/evidence/po-proxy-fix-1-definition.txt
  ```

- [ ] 2. **AGENTS.md — 恢复 Ready-for-Merge 替代路径**

  **What to do**:
  - 在 `### 完成定义` 的 "缺少源分支删除，不得标记 completed。" 之后插入：
    ```
    ### 完成定义 — Ready-for-Merge 替代路径
    
    当人类 PO 不可用且无预先授权时，Agent 可将 PR 标记为 `ready-for-merge` 状态，或 PO Proxy 直接标记 ready-for-merge。
    
    触发条件：
    - PR 已通过 F1-F4 全验证
    - 验证证据已写回 GitHub
    - 已等待 24h 无人类 PO 响应，或 PO Proxy 核准
    
    此路径**不**适用于涉及安全修复或外部依赖的 PR。
    ```

  **Recommended Agent Profile**: `quick`
  **QA Scenarios**:
  ```
  Scenario: Ready-for-Merge 验证
    Tool: Bash (grep)
    Steps:
      1. grep -c "Ready-for-Merge" AGENTS.md
      2. grep "PO Proxy.*ready-for-merge" AGENTS.md
    Expected Result: ≥1 Ready-for-Merge 节, PO Proxy 核准引用存在
    Evidence: .omo/evidence/po-proxy-fix-2-ready-for-merge.txt
  ```

- [ ] 3. **AGENTS.md — 恢复 Owner Gate 超时绕过 + 更新 PR 复核规范**

  **What to do**:
  - 在 `### 安全边界` 之后、`### PR / 复核规范` 之前插入：
    ```
    ### Owner Gate 超时绕过
    
    当 Owner Gate pending 超过 4h 且无 Owner 响应时，Agent 可在 PR comment 中记录风险声明后继续执行（bypass-with-record）。PO Proxy 可直接授权 bypass-with-record，无需等待 4h 超时。
    
    风险声明必须包含：
    - **绕过决策内容**：明确说明哪些 Owner Gate 审批项被绕过
    - **绕过原因**：Owner 不可用且超过 4h 超时（或 PO Proxy 授权）
    - **决策背景**：PR 内容摘要和验证证据链接
    - **风险声明**：AGENTS.md §Owner Gate 超时绕过授权
    - **回写要求**：后续须在 Issue comment 中回写此 bypass-with-record 记录
    
    Agent 记录风险声明后可继续执行，但必须在后续回写中标明 `[bypass-with-record]`。
    ```
  - 修改 `### PR / 复核规范` 中的行：`合并须经 PO 代理或 Owner 裁决` → `合并须经 PO 代理（含 PO Proxy）或 Owner 裁决`

  **Recommended Agent Profile**: `quick`
  **QA Scenarios**:
  ```
  Scenario: Owner Gate 绕过验证
    Tool: Bash (grep)
    Steps:
      1. grep -c "Owner Gate 超时" AGENTS.md
      2. grep "PO Proxy.*bypass-with-record" AGENTS.md
    Expected Result: Owner Gate 节存在，PO Proxy 直接授权行存在
    Evidence: .omo/evidence/po-proxy-fix-3-owner-gate.txt

  Scenario: PR 复核规范验证
    Tool: Bash (grep)
    Steps:
      1. grep "PO Proxy" AGENTS.md | grep "合并\|复核"
    Expected Result: PR 合并规范引用 PO Proxy
    Evidence: .omo/evidence/po-proxy-fix-3-pr-merging.txt
  ```

- [ ] 4. **最终验证 — 三文件一致性检查**

  **What to do**:
  - 运行全部成功标准验证
  - 确认 AGENTS.md、spec.md、po-agent.md 三文件 PO Proxy 术语一致

  **Recommended Agent Profile**: `quick`
  **QA Scenarios**:
  ```
  Scenario: 三文件一致性验证
    Tool: Bash (grep & comparison)
    Steps:
      1. grep "PO Proxy" AGENTS.md | wc -l  # ≥5
      2. grep "PO Proxy" openspec/specs/ai-project-os/spec.md | wc -l  # ≥2
      3. grep "PO Proxy" docs/05-ai-project-os/po-agent.md | wc -l  # ≥3
      4. grep "Planning Agent.*Prometheus" openspec/specs/ai-project-os/spec.md | wc -l  # 0
      5. grep "AI 不替代人" AGENTS.md | wc -l  # ≥1
    Expected Result: all counts meet thresholds
    Evidence: .omo/evidence/po-proxy-fix-4-consistency.txt
  ```

---

## Commit

- **Message**: `fix(gov): restore PO Proxy definitions overwritten by docs/ai-os-root-entry-align merge`
- **Files**: `AGENTS.md`
- **Pre-commit**: `grep "PO Proxy" AGENTS.md | wc -l | xargs test 5 -le && grep "AI 不替代人" AGENTS.md | wc -l | xargs test 1 -le`

---

## Success Criteria

```bash
grep "PO Proxy" AGENTS.md | wc -l              # Expected: ≥5
grep "Ready-for-Merge" AGENTS.md                # Expected: exists
grep "Owner Gate 超时" AGENTS.md                # Expected: exists
grep "AI 不替代人" AGENTS.md                     # Expected: ≥1
grep "bypass-with-record.*PO Proxy\|PO Proxy.*bypass-with-record" AGENTS.md  # Expected: exists
```
