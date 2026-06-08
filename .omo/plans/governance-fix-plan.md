# Huayan Governance Fix Plan

## TL;DR

> **Quick Summary**: 修复 Huayan governance 文档中六个已识别的治理矛盾（P1-P6），修改范围为 AGENTS.md、.agents/rules/、.agents/skills/ 和 openspec/specs/ai-project-os/spec.md，不修改任何产品代码，不创建新 Skill。
>
> **Deliverables**:
> - P1: 完成定义 deadlock → Ready-for-merge 替代路径
> - P2: Chat-only 本地例外条款
> - P3: 合并重叠 Skill（audit/code-review/pr-review/security-buddy/ci-workflow-review → audit + code-review）
> - P4: Owner Gate 4h 超时带记录绕过
> - P5: 验证证据格式标准化模板（分任务类型变体）
> - P6: AGENTS.md 第 8 步加条件限定词
>
> **Estimated Effort**: Small (6 atomic edits, pure document)
> **Parallel Execution**: YES — 3 waves
> **Critical Path**: Batch A (P1+P4) → Batch B (P2+P5) + Batch C (P3+P6, parallel)

---

## Context

### Original Request
用户完成 V0.2→V1.0 roadmap 全量执行后，要求审计任务是否符合项目规范。审计发现 7 项不合规（NEEDS-REWORK）。用户进一步质疑：如果有规范但执行仍然不符合，说明规范本身有问题。于是 Prometheus 分析了 Huayan governance 文档的 7 个问题 P1-P7。

### Metis Review
- **P1 已撤销**："boulder" 在 Huayan governance 中零匹配，来自 OpenCode 运行时
- **P2 和 P5 紧密耦合**（都涉及完成/门禁流程，同一文件范围）
- **P7 已有部分修复**：README.md 第 48 行已有条件规则，AGENTS.md 第 8 步不一致
- **openspec/specs/ai-project-os/spec.md** 必须同步修改

### Oracle Phase-1 确认
- CHECK [5/5] PASS | VERDICT: GO
- 治理自修改 PR 需通过 Owner Gate 审批（用户已确认）
- 治理术语一致性已验证（boulder 零匹配确认）

---

## Work Objectives

### Core Objective
修改 AGENTS.md、.agents/rules/、.agents/skills/ 和 openspec/specs/ai-project-os/spec.md 中六个已识别的治理矛盾，不修改任何产品代码，不创建新 Skill，不重构必读顺序。

### Definition of Done
- [ ] 所有 6 个 P-item 的改动文件都被 PR 包含
- [ ] Cross-reference consistency check（grep 治理术语全库）零矛盾
- [ ] Bilingual sync static check（CN-EN 对齐）通过
- [ ] PR merged → main
- [ ] Source branch deleted

### Must Have
- P1: AGENTS.md/huayan-implementation-profile.md/spec.md 中增加"无人类 PO 可用时的合并替代路径"
- P2: AGENTS.md 中增加本地模式下的 chat-only 例外条款
- P3: 合并 audit/code-review/pr-review/security-buddy/ci-workflow-review 五个 skill 为两个（audit + code-review）
- P4: AGENTS.md 或 spec.md 中增加 Owner Gate 4h 超时绕过机制
- P5: .agents/rules/ 或 .agents/skills/ 中增加标准化证据格式模板（任务类型变体）
- P6: AGENTS.md 第 8 步添加 "when applicable" 条件限定词
- Bilingual pairs: CN/EN 同 PR 更新
- openspec/specs/ai-project-os/spec.md 同步更新（治理规则镜像）

### Must NOT Have (Guardrails)
- 不修改 standard-cpp-backend-architecture.md 本身
- 不新增 Skill，不删除 Skill（仅合并现有 Skill 内容）
- 不重构必读顺序，仅加条件限定词
- P4 timeout 仅适用于 Owner Gate，不泛化到所有 Gate
- 不修改任何 .cpp/.h/.qml 等产品代码
- 不创建新的 governance 概念（不引入新 gate/role/workflow stage）
- 不引入回溯性合规要求（已有完成的 Issue 不受影响）

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** in verification commands — all checks agent-executed.

### Test Decision
- **文档类变更**：无构建/测试需求
- **验证方式**：cross-reference consistency check（grep 全库治理术语） + bilingual sync audit + grep 旧规则文本确认已迁移
- **审批**：PR review → Owner Gate（治理自修改需 Owner 批准）

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Batch A — P1+P4, tightly coupled, same files):
├── Task 1: P1 — 完成定义 deadlock → Ready-for-merge 路径
└── Task 2: P4 — Owner Gate 4h 超时绕过

Wave 2 (Batch B + C, MAX PARALLEL):
├── Task 3: P2 — Chat-only 本地例外条款
├── Task 4: P5 — 证据格式标准化模板
├── Task 5: P3 — 合并重叠 Skill(core)
└── Task 6: P6 — AGENTS.md 第 8 步条件限定词

Wave FINAL:
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Cross-reference consistency check + bilingual sync
├── Task F3: Scope fidelity check
└── Task F4: OpenSpec spec.md final sync check
→ Present results → Get explicit user okay

Critical Path: Task 1 → Task 3 | 2 → F1-F4 → user okay
Parallel Speedup: ~50% faster than sequential
Max Concurrent: 2 (Wave 2)
```

### Dependency Matrix
- **1**: None — 2, 4, 5
- **2**: 1 — F1-F4
- **3**: None — F1-F4
- **4**: 1 — F1-F4
- **5**: None — F1-F4
- **6**: None — F1-F4

---

## TODOs

- [x] 1. **P1 — 完成定义 deadlock → Ready-for-merge 替代路径**

  **What to do**:
  - 编辑 `docs/05-ai-project-os/huayan-implementation-profile.md`，在"完成定义"段落增加：
    - 当人类 PO 不可用且无预先授权时，Agent 可将 PR 标记为 `ready-for-merge` 状态
    - `ready-for-merge` 的触发条件：PR 通过 F1-F4 全验证 + 验证证据已写回 GitHub + 已等待 24h 无人类 PO 响应
    - 明确写清此路径不适用于涉及安全修复/外部依赖的 PR
  - 编辑 `AGENTS.md`，在完成定义小节增加 `ready-for-merge` 引用
  - 同步更新 `openspec/specs/ai-project-os/spec.md` 中对应规则

  **Must NOT do**:
  - 不修改 GitHub repo 设置（branch protection / merge queue 等）
  - 不新增 gate/role/workflow stage 概念

  **Recommended Agent Profile**:
  - Category: `unspecified-high`
  - Skills: 无（纯文档编辑）

  **Parallelization**:
  - **Can Run In Parallel**: NO (must precede tasks depending on completion definition)
  - **Wave**: Wave 1 (with Task 2)
  - **Blocks**: Tasks 2, 4, 5
  - **Blocked By**: None

  **References**:
  - `AGENTS.md:124-130` — 现行完成定义
  - `docs/05-ai-project-os/huayan-implementation-profile.md:95-110` — 完成定义段落
  - `openspec/specs/ai-project-os/spec.md:370-390` — Owner Gate / 完成规则镜像

  **Acceptance Criteria**:

  ```
  Scenario: 验证完成定义新增 ready-for-merge 路径
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep "ready-for-merge" AGENTS.md → match found
      2. grep "ready-for-merge" docs/05-ai-project-os/huayan-implementation-profile.md → match found
      3. grep "ready-for-merge" openspec/specs/ai-project-os/spec.md → match found
    Expected Result: 3 个文件均包含 ready-for-merge 概念
    Failure Indicators: 任一文件缺少该模式
    Evidence: .omo/evidence/gov-p1-ready-for-merge.txt

  Scenario: 验证不新增 gate 概念
    Tool: Bash (grep)
    Preconditions: 修改后
    Steps:
      1. grep -c "new_gate\|new_role\|new_stage" AGENTS.md docs/05-ai-project-os/huayan-implementation-profile.md → 0 matches
    Expected Result: 无新概念引入
    Evidence: .omo/evidence/gov-p1-no-new-concepts.txt
  ```

  **Evidence to Capture**:
  - [ ] `.omo/evidence/gov-p1-ready-for-merge.txt` — 三文件 grep 确认
  - [ ] `.omo/evidence/gov-p1-no-new-concepts.txt` — 无新概念确认

  **Commit**: YES
  - Message: `fix(gov): P1 — add ready-for-merge bypass path for completion deadlock`
  - Files: `AGENTS.md`, `docs/05-ai-project-os/huayan-implementation-profile.md`, `openspec/specs/ai-project-os/spec.md`

- [x] 2. **P4 — Owner Gate 4h 超时带记录绕过机制**

  **What to do**：
  - 在 `AGENTS.md` 或 `openspec/specs/ai-project-os/spec.md` 中增加 Owner Gate 超时规则：
    - 当 Owner Gate pending 超过 4h，Agent 在 PR comment 中记录风险声明
    - 风险声明包括：绕过的决策内容、风险等级评估、建议等待/立即执行的结论
    - Agent 记录风险后可继续执行（bypass-with-record）
    - 明确此机制仅适用于 Owner Gate，不适用于 Security Gate / Architecture Gate
  - 同步更新 `huayan-implementation-profile.md` 中对应引用

  **Must NOT do**:
  - 不泛化到所有 Gate（明确限定 Owner Gate 范围）
  - 不涉及 GitHub repo 设置变更

  **Recommended Agent Profile**:
  - Category: `unspecified-high`
  - Skills: 无

  **Parallelization**:
  - **Can Run In Parallel**: NO (must follow P1's completion flow changes)
  - **Wave**: Wave 1 (with Task 1)
  - **Blocks**: None
  - **Blocked By**: Task 1 (P1)

  **References**:
  - `openspec/specs/ai-project-os/spec.md:370-390` — 现行 Owner Gate 规则
  - `.agents/skills/owner-gate/SKILL.md` — Owner Gate 详细规则

  **Acceptance Criteria**:

  ```
  Scenario: 验证 Owner Gate 超时规则存在
    Tool: Bash (grep)
    Steps:
      1. grep "4h\|bypass-with-record\|记录风险" openspec/specs/ai-project-os/spec.md → match found
      2. grep "仅适用于 Owner Gate\|不适用于" openspec/specs/ai-project-os/spec.md → match found
    Expected Result: 超时机制包含 4h 阈值、记录绕过、适用范围限定
    Evidence: .omo/evidence/gov-p4-timeout.txt

  Scenario: 验证不泛化到其他 Gate
    Tool: Bash (grep)
    Steps:
      1. grep -c "Architecture Gate.*timeout\|Security Gate.*timeout" openspec/specs/ai-project-os/spec.md
    Expected Result: 0 matches（仅 Owner Gate 有时间机制）
    Evidence: .omo/evidence/gov-p4-no-sprawl.txt
  ```

  **Evidence to Capture**:
  - [ ] `.omo/evidence/gov-p4-timeout.txt`
  - [ ] `.omo/evidence/gov-p4-no-sprawl.txt`

  **Commit**: YES
  - Message: `fix(gov): P4 — add Owner Gate 4h timeout bypass-with-record mechanism`
  - Files: `AGENTS.md`, `openspec/specs/ai-project-os/spec.md`, `docs/05-ai-project-os/huayan-implementation-profile.md`

- [x] 3. **P2 — Chat-only 本地例外条款**

  **What to do**:
  - 在 `AGENTS.md` 中"聊天仅承载 GitHub 指针"规则下方增加本地模式例外段：
    - 当会话无有效 GitHub Issue/PR 关联时（如本地计划、原型验证、调研），Agent 可直接在 chat 中承载任务正文
    - 例外范围限定：仅限 `.omo/` 目录内的计划和证据
    - 本地例外结束后如果创建 PR/Issue，必须将 chat 中内容回写至 GitHub
  - 同步更新 `openspec/specs/ai-project-os/spec.md` 中对应规则

  **Must NOT do**:
  - 不修改 `.agents/rules/` 中的其他规则
  - 不扩大例外范围到有 GitHub Issue 关联的会话

  **Recommended Agent Profile**:
  - Category: `quick`
  - Skills: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Wave**: Wave 2 (with Tasks 4, 5, 6)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `AGENTS.md:80-90` — 现行 chat-only 规则
  - `docs/05-ai-project-os/local-ai-tooling-quickstart.md` — 本地模式上下文

  **Acceptance Criteria**:

  ```
  Scenario: 验证本地例外条款存在
    Tool: Bash (grep)
    Steps:
      1. grep "本地例外\|local exception\|local mode" AGENTS.md → match found
      2. grep "例外范围\|exception scope" AGENTS.md → 明确标注范围
      3. grep "本地模式\|local mode" openspec/specs/ai-project-os/spec.md → 同步更新
    Expected Result: AGENTS.md + spec.md 均包含本地例外规则
    Evidence: .omo/evidence/gov-p2-local-exception.txt
  ```

  **Evidence to Capture**:
  - [ ] `.omo/evidence/gov-p2-local-exception.txt`

  **Commit**: YES
  - Message: `fix(gov): P2 — add local-mode exception clause for chat-only rule`
  - Files: `AGENTS.md`, `openspec/specs/ai-project-os/spec.md`

- [x] 4. **P5 — 证据格式标准化模板**

  **What to do**:
  - 在 `.agents/rules/` 下创建 `evidence-format.md`，定义标准化证据格式模板
  - 模板必须包含四种任务类型的变体：
    - **代码类**: 编译输出、测试结果、lint 报告
    - **文档类**: diff 摘要、术语一致性检查结果
    - **治理类**: 规则变更对比、cross-reference grep 输出
    - **调研类**: 发现摘要、来源引用
  - 每个证据条目必须包含：`路径`, `任务类型`, `验证工具`, `预期结果`, `实际结果`, `通过/失败`
  - 在 `.agents/skills/planning/SKILL.md` 中增加对证据格式的引用

  **Must NOT do**:
  - 不构建证据存储或保留机制（仅定义格式）
  - 不修改 `.omo/` 目录结构

  **Recommended Agent Profile**:
  - Category: `writing`
  - Skills: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES (after P1)
  - **Wave**: Wave 2 (with Tasks 3, 5, 6)
  - **Blocks**: None
  - **Blocked By**: Task 1 (P1)

  **References**:
  - `.agents/skills/audit/SKILL.md:45-55` — 现有证据检查要求
  - `.agents/skills/validation/SKILL.md:30-40` — 验证证据要求
  - `.agents/skills/planning/SKILL.md` — 需添加引用

  **Acceptance Criteria**:

  ```
  Scenario: 证据格式模板完整
    Tool: Bash (read + grep)
    Steps:
      1. ls .agents/rules/evidence-format.md → 文件存在
      2. grep "代码类\|文档类\|治理类\|调研类" .agents/rules/evidence-format.md → 4 种变体
      3. grep "路径\|验证工具\|预期结果\|实际结果\|通过/失败" .agents/rules/evidence-format.md → 6 个字段
    Expected Result: 模板包含所有 4 种变体和 6 个必填字段
    Evidence: .omo/evidence/gov-p5-evidence-template.txt
  ```

  **Evidence to Capture**:
  - [ ] `.omo/evidence/gov-p5-evidence-template.txt`

  **Commit**: YES
  - Message: `fix(gov): P5 — add standardized evidence format template with task-type variants`
  - Files: `.agents/rules/evidence-format.md`, `.agents/skills/planning/SKILL.md`

- [x] 5. **P3 — 合并重叠 Skill（audit/code-review/pr-review/security-buddy/ci-workflow-review 合并为两个）**

  **What to do**:
  - 分析 audit / code-review / pr-review / security-buddy / ci-workflow-review 五个 skill 的职责交叠
  - 合并策略：
    - **audit**（保留）：扩展为覆盖 AI Agent 输出审计 + 治理合规审计（吸收 pr-review 的合规检查 + security-buddy 的代码级别检查 + ci-workflow-review 的 CI/CD 检查）
    - **code-review**（保留）：扩展为覆盖产品代码审查 + PR PR scope compliance + 安全漏洞 + CI 工作流（吸收 pr-review 的 scope checking + security-buddy 的 OWASP + ci-workflow-review 的 workflow correctness）
    - 删除 pr-review.skill.md, security-buddy.skill.md, ci-workflow-review.skill.md 的独立文件，但其内容合并到 audit 和 code-review 的 SKILL.md 中
  - 更新 `.agents/skills/audit/SKILL.md`：增加「治理合规审计」章节、PR 合规检查、安全审查、CI 工作流审计
  - 更新 `.agents/skills/code-review/SKILL.md`：增加 PR scope、安全漏洞、CI workflow 审查章节
  - 在 AGENTS.md 的 skill 列表中移除被合并的三个 skill 引用

  **Must NOT do**:
  - 不删除任何已有 skill 的 SKILL.md 目录（只清空内容并加 redirected 标注）
  - 不修改其他不相关的 skill

  **Recommended Agent Profile**:
  - Category: `unspecified-high`
  - Skills: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Wave**: Wave 2 (with Tasks 3, 4, 6)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `.agents/skills/audit/SKILL.md` — 保留，需扩展
  - `.agents/skills/code-review/SKILL.md` — 保留，需扩展
  - `.agents/skills/pr-review/SKILL.md` — 内容被吸收，标记 redirected
  - `.agents/skills/security-buddy/SKILL.md` — 内容被吸收，标记 redirected
  - `.agents/skills/ci-workflow-review/SKILL.md` — 内容被吸收，标记 redirected
  - `AGENTS.md` — Skill 列表

  **Acceptance Criteria**:

  ```
  Scenario: 验证 skill 合并完成
    Tool: Bash (ls + grep)
    Steps:
      1. ls .agents/skills/audit/SKILL.md → 文件存在，包含"治理合规"关键词
      2. ls .agents/skills/code-review/SKILL.md → 文件存在，包含"安全漏洞\|CI 工作流"关键词
      3. grep "redirected\|已合并" .agents/skills/pr-review/SKILL.md → 含重定向标注
      4. grep "redirected\|已合并" .agents/skills/security-buddy/SKILL.md → 含重定向标注
      5. grep "redirected\|已合并" .agents/skills/ci-workflow-review/SKILL.md → 含重定向标注
    Expected Result: 2 个活跃 skill 扩展内容，3 个标记 redirected
    Evidence: .omo/evidence/gov-p3-skill-merge.txt
  ```

  **Evidence to Capture**:
  - [ ] `.omo/evidence/gov-p3-skill-merge.txt`

  **Commit**: YES
  - Message: `fix(gov): P3 — merge overlapping skills (pr-review + security-buddy + ci-workflow-review into audit + code-review)`
  - Files: `.agents/skills/audit/SKILL.md`, `.agents/skills/code-review/SKILL.md`, `.agents/skills/pr-review/SKILL.md`, `.agents/skills/security-buddy/SKILL.md`, `.agents/skills/ci-workflow-review/SKILL.md`, `AGENTS.md`

- [x] 6. **P6 — AGENTS.md 第 8 步加条件限定词**

  **What to do**:
  - 在 `AGENTS.md` 第 8 步（`docs/05-ai-project-os/standard-cpp-backend-architecture.md`）后增加条件限定词：
    - 附加 "（涉及标准 C++ 后台业务、领域模型、Runtime 核心、协议适配、数据源或 ProjectDocument 深层模型时必读）"
    - 保持其在必读列表中的位置不变，改为 conditionally mandatory
  - 修改 `AGENTS.md` 中的 "所有 AI Agent 首次接手 Huayan 时，必须按以下顺序读取" 为带条件表述
  - 同步更新 `openspec/specs/ai-project-os/spec.md` 中对应镜像

  **Must NOT do**:
  - 不重新排序必读步骤
  - 不删除任何必读步骤

  **Recommended Agent Profile**:
  - Category: `quick`
  - Skills: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Wave**: Wave 2 (with Tasks 3, 4, 5)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `AGENTS.md:55-64` — 必读顺序第 8 步
  - `docs/05-ai-project-os/README.md:48` — 已有条件规则（参考基准）
  - `docs/05-ai-project-os/README_CN.md:47` — CN 条件规则（参考基准）

  **Acceptance Criteria**:

  ```
  Scenario: 验证第 8 步条件限定词
    Tool: Bash (grep)
    Steps:
      1. grep "standard-cpp-backend-architecture" AGENTS.md → 行尾包含条件限定词
      2. grep "涉及标准 C++.*必读\|when applicable" AGENTS.md → 条件表述存在
      3. grep "standard-cpp-backend-architecture" openspec/specs/ai-project-os/spec.md → 同步更新
    Expected Result: AGENTS.md + spec.md 第 8 步均带条件限定
    Evidence: .omo/evidence/gov-p6-conditional-step8.txt
  ```

  **Evidence to Capture**:
  - [ ] `.omo/evidence/gov-p6-conditional-step8.txt`

  **Commit**: YES
  - Message: `fix(gov): P6 — add conditional qualifier to AGENTS.md step 8`
  - Files: `AGENTS.md`, `openspec/specs/ai-project-os/spec.md`

---

## Final Verification Wave

> 4 review agents run in PARALLEL. ALL must APPROVE. Present consolidated results to user and get explicit "okay" before completing.

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read each modified file, grep for new text). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Cross-Reference Consistency + Bilingual Sync** — `unspecified-high`
  Grep each governance term (完成定义, Owner Gate, chat-only, 证据格式, standard-cpp-backend, 必读顺序) across ALL .md files. Confirm single definition file per term. For each CN file changed, check EN pair exists and is updated in same PR.
  Output: `Terms [N consistent/N total] | CN/EN pairs [N synced/N changed] | VERDICT: APPROVE/REJECT`

- [x] F3. **Real Manual QA** — `unspecified-high`
  Execute QA scenarios from ALL tasks. Verify cross-task integration (P1-P4 files overlap correctly). Test no-forbidden patterns.
  Output: `Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [x] F4. **OpenSpec spec.md Final Sync** — `oracle`
  Read spec.md end-to-end. For each P item that changed AGENTS.md or Profile, confirm spec.md has the mirror change. If any mirror is missing, reject.
  Output: `Rules [N synced/N changed] | VERDICT`

---

## Commit Strategy

- **1**: `fix(gov): P1 — add ready-for-merge bypass path for completion deadlock`
  Files: `AGENTS.md`, `docs/05-ai-project-os/huayan-implementation-profile.md`, `openspec/specs/ai-project-os/spec.md`
- **2**: `fix(gov): P4 — add Owner Gate 4h timeout bypass-with-record mechanism`
  Files: `AGENTS.md`, `openspec/specs/ai-project-os/spec.md`, `docs/05-ai-project-os/huayan-implementation-profile.md`
- **3**: `fix(gov): P2 — add local-mode exception clause for chat-only rule`
  Files: `AGENTS.md`, `openspec/specs/ai-project-os/spec.md`
- **4**: `fix(gov): P5 — add standardized evidence format template with task-type variants`
  Files: `.agents/rules/evidence-format.md` (new), `.agents/skills/planning/SKILL.md`
- **5**: `fix(gov): P3 — merge overlapping skills (pr-review + security-buddy + ci-workflow-review into audit + code-review)`
  Files: `.agents/skills/audit/SKILL.md`, `.agents/skills/code-review/SKILL.md`, `.agents/skills/pr-review/SKILL.md`, `.agents/skills/security-buddy/SKILL.md`, `.agents/skills/ci-workflow-review/SKILL.md`, `AGENTS.md`
- **6**: `fix(gov): P6 — add conditional qualifier to AGENTS.md step 8`
  Files: `AGENTS.md`, `openspec/specs/ai-project-os/spec.md`

---

## Success Criteria

### Verification Commands
```bash
# Cross-reference: grep each governance term across all .md files
grep -rn "完成定义\|Owner Gate\|chat-only\|证据格式\|standard-cpp-backend\|必读顺序" docs/ .agents/ openspec/ AGENTS.md --include="*.md" | grep -v ".omo/" | wc -l
# Expected: each term appears exactly once as definition in canonical file

# Check no forbidden new skills
ls -d .agents/skills/*/ | wc -l
# Expected: count unchanged (no new skills added)

# Check no product code modified
git diff --name-only --diff-filter=M | grep -E '\.(cpp|h|qml|py|go|json|yaml|yml)$'
# Expected: empty
```

### Final Checklist
- [ ] All "Must Have" present in PR
- [ ] All "Must NOT Have" absent from PR
- [ ] Cross-reference grep: zero contradictions across all .md files
- [ ] CN/EN bilingual pairs: synced in same PR
- [ ] PR merged → main
- [ ] Source branch deleted