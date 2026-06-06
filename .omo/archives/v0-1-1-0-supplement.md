# V0.1.1.0 开发基础设施补全

## TL;DR

> **Quick Summary**: 补齐 V0.1.1.0 版本中尚未完成的 4 项开发基础设施（CodeGraph 代码索引、CI/CD 策略文档、Atomic Task Gate 制度、Batch Pipeline / PO Agent），通过 OpenSpec 规范驱动方式完成。
>
> **Deliverables**:
> - OpenSpec 变更构件（proposal → design → 5 个 spec → tasks）
> - 5 篇文档：CodeGraph 索引、CI/CD 策略、Atomic Task Gate、Batch Pipeline、PO Agent
> - 1 个 CodeGraph 技能实现（Skill 文件）
> - CI/CD workflow 微调
>
> **Estimated Effort**: Medium
> **Parallel Execution**: YES - 3 waves
> **Critical Path**: Task 1 → Task 2+3 → Task 4 → Task 5-9

---

## Context

### Original Request
用户要求按照路线图规划任务并进入开发，选择 V0.1.1.0 版本。该版本涵盖 6 项开发基础设施，其中 OpenSpec 规范体系和 Worker Profile & Skill 已基本完成，剩余 4 项需要补齐。

### Interview Summary
**Key Discussions**:
- 范围：全部补齐 V0.1.1.0 的 4 项缺口，不遗漏
- 方式：OpenSpec 规范驱动（proposal → design → specs → tasks）
- 变更名称：`v0-1-1-0-supplement`（kebab-case）
- 已完成的 OpenSpec 体系和 Skill 机制不纳入此次变更

**Research Findings**:
- OpenSpec CLI v1.4.1 可用
- `openspec/changes/` 当前仅有 `archive/`，无活跃变更
- `.agents/skills/` 已有 30 个技能，体系成熟
- `.github/workflows/` 已有 9 个 workflow 文件
- 无 CodeGraph 相关配置存在

---

## Work Objectives

### Core Objective
通过 OpenSpec 规范驱动方式，补齐 V0.1.1.0 开发基础设施中尚未完成的 4 项能力，使该版本达到可交付状态。

### Concrete Deliverables
- `openspec/changes/v0-1-1-0-supplement/proposal.md` — 变更提案
- `openspec/changes/v0-1-1-0-supplement/design.md` — 技术设计
- `openspec/changes/v0-1-1-0-supplement/specs/codegraph-index/spec.md` — CodeGraph 规范
- `openspec/changes/v0-1-1-0-supplement/specs/ci-cd-strategy/spec.md` — CI/CD 策略规范
- `openspec/changes/v0-1-1-0-supplement/specs/atomic-task-gate/spec.md` — Atomic Task Gate 规范
- `openspec/changes/v0-1-1-0-supplement/specs/batch-pipeline/spec.md` — Batch Pipeline 规范
- `openspec/changes/v0-1-1-0-supplement/specs/po-agent/spec.md` — PO Agent 规范
- `openspec/changes/v0-1-1-0-supplement/tasks.md` — 实现任务清单
- `docs/05-ai-project-os/codegraph-index.md` — CodeGraph 索引文档
- `docs/05-ai-project-os/ci-cd-strategy.md` — CI/CD 策略文档
- `docs/05-ai-project-os/atomic-task-gate.md` — Atomic Task Gate 文档
- `docs/05-ai-project-os/batch-pipeline.md` — Batch Pipeline 文档
- `docs/05-ai-project-os/po-agent.md` — PO Agent 角色文档
- `.opencode/skills/codegraph/` — CodeGraph Skill 实现

### Definition of Done
- [ ] `openspec status --change "v0-1-1-0-supplement"` 显示所有构件 done
- [ ] 5 篇文档存在于 `docs/05-ai-project-os/`
- [ ] CodeGraph 技能文件存在于 `.opencode/skills/codegraph/SKILL.md`
- [ ] CI/CD workflow 与策略文档对齐
- [ ] 所有文档通过 `python tools/ai-governance/check_text_encoding.py`

### Must Have
- CodeGraph 索引能力，支持按符号/文件/依赖关系检索
- CI/CD 策略文档定义构建/测试/发布的职责矩阵和门禁
- Atomic Task Gate checklist 和验证证据要求
- Batch Pipeline 的调度、并行执行和结果归集规范
- PO Agent 的职责边界和审批权限定义

### Must NOT Have (Guardrails)
- 不修改 OpenSpec 规范体系本身（已完成）
- 不修改 Worker Profile & Skill 体系（已完成）
- 不涉及任何运行时功能开发（属于后续 V0.2.x+ 版本）
- 不引入新编程语言或第三方服务
- 不创建新的 GitHub Issues（仅文档化和实现已有 Issue 决议）

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed.

### Test Decision
- **Infrastructure exists**: YES (CMake + CTest + GitHub Actions)
- **Automated tests**: Tests-after (文档质量检查工具)
- **Framework**: `python tools/ai-governance/check_text_encoding.py`
- **Verification method**: Agent-executed QA via bash commands

### QA Policy
- **文档类**: 验证文件存在、结构完整、编码合规
- **Skill 类**: 验证文件存在、SKILL.md 格式正确
- **Workflow 类**: 验证 YAML 语法正确

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — OpenSpec artifacts):
├── Task 1: Create proposal.md
├── Task 2: Create design.md (after T1)
├── Task 3: Create 5 spec files (after T1, parallel with T2)
└── Task 4: Create tasks.md (after T2+T3)

Wave 2 (After Wave 1 — Implementation, MAX PARALLEL):
├── Task 5: CodeGraph index (spec→doc→skill)
├── Task 6: CI/CD strategy (spec→doc→workflow alignment)
├── Task 7: Atomic Task Gate (spec→doc)
├── Task 8: Batch Pipeline (spec→doc)
└── Task 9: PO Agent (spec→doc)

Wave FINAL (After ALL tasks):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Document quality review (unspecified-high)
├── Task F3: Real QA execution (unspecified-high)
└── Task F4: Scope fidelity check (deep)
-> Present results -> Get explicit user okay

Critical Path: T1 → T2+T3 → T4 → T5-T9 → F1-F4 → user okay
Max Concurrent: 5 (Wave 2)
```

---

## TODOs

- [x] 1. **OpenSpec 变更 — 创建提案 (proposal.md)**

  **What to do**:
  - 使用 `openspec instructions proposal --change "v0-1-1-0-supplement" --json` 获取模板
  - 将提案写入 `openspec/changes/v0-1-1-0-supplement/proposal.md`
  - 内容覆盖：Why（V0.1.1.0 缺口补齐）、What Changes（5 个新能力 + workflow 微调）、Capabilities（5 个新能力）、Impact

  **Must NOT do**:
  - 不包含已完成的 OpenSpec 体系和 Skill 体系
  - 不超出版本 V0.1.1.0 的范围

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 需要中文技术写作和规范遵循
  - **Skills**: [`openspec-propose`]
    - `openspec-propose`: 需要 OpenSpec 提案流程指导

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (sequential, T1 first)
  - **Blocks**: Task 2, Task 3
  - **Blocked By**: None

  **References**:
  - `openspec/changes/archive/*/proposal.md` — 历史提案格式参考
  - `openspec/specs/roadmap/spec.md:21-38` — V0.1.1.0 场景定义
  - `openspec/config.yaml` — OpenSpec 配置
  - `.omo/drafts/v0-1-1-0-supplement.md` — 本计划访谈记录中的 scope 决策

  **Acceptance Criteria**:
  - [ ] `ls openspec/changes/v0-1-1-0-supplement/proposal.md` 文件存在
  - [ ] 包含 Why/What Changes/Capabilities/Impact 四个章节
  - [ ] 5 个新能力正确列出：codegraph-index, ci-cd-strategy, atomic-task-gate, batch-pipeline, po-agent

  **QA Scenarios**:
  ```
  Scenario: 验证提案文件存在且结构完整
    Tool: Bash
    Steps:
      1. ls -la openspec/changes/v0-1-1-0-supplement/proposal.md
      2. grep "## Why" proposal.md && grep "## What Changes" proposal.md && grep "## Capabilities" proposal.md && grep "## Impact" proposal.md
    Expected Result: 文件存在，4 个章节标题均存在
    Evidence: .omo/evidence/task-1-proposal-exists.txt

  Scenario: 验证能力清单正确
    Tool: Bash
    Steps:
      1. grep "codegraph-index\|ci-cd-strategy\|atomic-task-gate\|batch-pipeline\|po-agent" proposal.md
    Expected Result: 5 个能力名称全部出现在提案中
    Evidence: .omo/evidence/task-1-capabilities.txt
  ```

  **Commit**: YES
  - Message: `spec(v0.1.1.0): add proposal for dev infrastructure supplement`
  - Files: `openspec/changes/v0-1-1-0-supplement/proposal.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 2. **OpenSpec 变更 — 创建设计文档 (design.md)**

  **What to do**:
  - 使用 `openspec instructions design --change "v0-1-1-0-supplement" --json` 获取模板
  - 读取已完成的 proposal.md 作为上下文
  - 将设计文档写入 `openspec/changes/v0-1-1-0-supplement/design.md`
  - 内容覆盖：CodeGraph 索引架构、CI/CD 管线设计、Atomic Task Gate 流程、Batch Pipeline 调度结构、PO Agent 角色设计

  **Must NOT do**:
  - 不包含具体实现细节（属于 tasks.md）
  - 不偏离 proposal 中定义的 scope

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 需要技术设计文档写作
  - **Skills**: [`openspec-propose`]
    - `openspec-propose`: 需要 OpenSpec 设计文档流程指导

  **Parallelization**:
  - **Can Run In Parallel**: NO (depends on T1)
  - **Parallel Group**: Wave 1
  - **Blocks**: Task 4
  - **Blocked By**: Task 1

  **References**:
  - `openspec/changes/v0-1-1-0-supplement/proposal.md` — 需要提案内容作为设计输入
  - `docs/05-ai-project-os/ai-project-os-core.md` — AI Project OS 制度核心
  - `docs/05-ai-project-os/huayan-implementation-profile.md` — Huayan 实现配置
  - `docs/05-ai-project-os/tool-adapter-policy.md` — 工具适配策略

  **Acceptance Criteria**:
  - [ ] `ls openspec/changes/v0-1-1-0-supplement/design.md` 文件存在
  - [ ] 覆盖 5 个能力的架构/流程设计

  **QA Scenarios**:
  ```
  Scenario: 验证设计文件存在
    Tool: Bash
    Steps:
      1. ls -la openspec/changes/v0-1-1-0-supplement/design.md
    Expected Result: 文件存在且非空
    Evidence: .omo/evidence/task-2-design-exists.txt
  ```

  **Commit**: YES (groups with T3)
  - Message: `spec(v0.1.1.0): add design and specs for dev infrastructure`
  - Files: `openspec/changes/v0-1-1-0-supplement/design.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 3. **OpenSpec 变更 — 创建 5 个能力规范 (specs)**

  **What to do**:
  - 使用 `openspec instructions specs --change "v0-1-1-0-supplement" --json` 获取模板
  - 读取 proposal.md 作为上下文
  - 创建 5 个 spec 文件于 `openspec/changes/v0-1-1-0-supplement/specs/`:
    - `codegraph-index/spec.md` — CodeGraph 代码索引规范
    - `ci-cd-strategy/spec.md` — CI/CD 策略规范
    - `atomic-task-gate/spec.md` — Atomic Task Gate 规范
    - `batch-pipeline/spec.md` — Batch Pipeline 规范
    - `po-agent/spec.md` — PO Agent 角色规范

  **Must NOT do**:
  - 不偏离 proposal 中定义的 scope
  - 不包含实现细节

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: 需要创建 5 个规范文件，工作量较大但仍可控
  - **Skills**: [`openspec-propose`]
    - `openspec-propose`: 需要 OpenSpec spec 创建流程指导

  **Parallelization**:
  - **Can Run In Parallel**: YES (with T2)
  - **Parallel Group**: Wave 1 (parallel with T2)
  - **Blocks**: Task 4
  - **Blocked By**: Task 1

  **References**:
  - `openspec/specs/roadmap/spec.md:28-38` — V0.1.1.0 场景定义
  - `docs/05-ai-project-os/ai-project-os-core.md` — 制度核心
  - `docs/05-ai-project-os/huayan-implementation-profile.md` — 项目配置

  **Acceptance Criteria**:
  - [ ] 5 个 spec 目录各包含 spec.md 文件
  - [ ] 每个 spec 包含 scenario 定义

  **QA Scenarios**:
  ```
  Scenario: 验证 5 个 spec 文件全部存在
    Tool: Bash
    Steps:
      1. ls openspec/changes/v0-1-1-0-supplement/specs/codegraph-index/spec.md
      2. ls openspec/changes/v0-1-1-0-supplement/specs/ci-cd-strategy/spec.md
      3. ls openspec/changes/v0-1-1-0-supplement/specs/atomic-task-gate/spec.md
      4. ls openspec/changes/v0-1-1-0-supplement/specs/batch-pipeline/spec.md
      5. ls openspec/changes/v0-1-1-0-supplement/specs/po-agent/spec.md
    Expected Result: 5 个文件全部存在
    Evidence: .omo/evidence/task-3-specs-exist.txt
  ```

  **Commit**: YES (groups with T2)
  - Message: `spec(v0.1.1.0): add design and specs for dev infrastructure`
  - Files: `openspec/changes/v0-1-1-0-supplement/specs/codegraph-index/spec.md`, `openspec/changes/v0-1-1-0-supplement/specs/ci-cd-strategy/spec.md`, `openspec/changes/v0-1-1-0-supplement/specs/atomic-task-gate/spec.md`, `openspec/changes/v0-1-1-0-supplement/specs/batch-pipeline/spec.md`, `openspec/changes/v0-1-1-0-supplement/specs/po-agent/spec.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 4. **OpenSpec 变更 — 创建任务清单 (tasks.md)**

  **What to do**:
  - 使用 `openspec instructions tasks --change "v0-1-1-0-supplement" --json` 获取模板
  - 读取 design.md 和 5 个 spec 文件作为上下文
  - 将任务清单写入 `openspec/changes/v0-1-1-0-supplement/tasks.md`
  - 每个任务包含：标题、描述、依赖关系、验收标准
  - 确保任务覆盖 5 个能力的实现步骤

  **Must NOT do**:
  - 不添加超出 spec 范围的任务

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 需要结构化任务分解和编写
  - **Skills**: [`openspec-propose`]
    - `openspec-propose`: 需要 OpenSpec tasks 创建流程

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (sequential, last)
  - **Blocks**: Task 5, Task 6, Task 7, Task 8, Task 9
  - **Blocked By**: Task 2, Task 3

  **References**:
  - `openspec/changes/v0-1-1-0-supplement/design.md` — 设计文档作为任务基线
  - `openspec/changes/v0-1-1-0-supplement/specs/*/spec.md` — 5 个规范
  - `docs/05-ai-project-os/ai-project-os-core.md` — 制度核心

  **Acceptance Criteria**:
  - [ ] `ls openspec/changes/v0-1-1-0-supplement/tasks.md` 文件存在
  - [ ] `openspec status --change "v0-1-1-0-supplement" --json` 中 `applyRequires` 所有构件状态为 `done`
  - [ ] 任务覆盖 5 个能力的实现

  **QA Scenarios**:
  ```
  Scenario: 验证 tasks.md 存在且 OpenSpec 状态为 apply-ready
    Tool: Bash
    Steps:
      1. ls -la openspec/changes/v0-1-1-0-supplement/tasks.md
      2. openspec status --change "v0-1-1-0-supplement"
    Expected Result: tasks.md 存在，状态显示 apply-ready
    Evidence: .omo/evidence/task-4-tasks-status.txt
  ```

  **Commit**: YES
  - Message: `spec(v0.1.1.0): add tasks for dev infrastructure supplement`
  - Files: `openspec/changes/v0-1-1-0-supplement/tasks.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 5. **实现 CodeGraph 代码索引**

  **What to do**:
  - 创建 `.opencode/skills/codegraph/SKILL.md` — CodeGraph 技能文件，定义如何通过 AST 解析（ast_grep_search）、符号检索（lsp_symbols）和引用查找（lsp_find_references）实现代码索引查询
  - 创建 `docs/05-ai-project-os/codegraph-index.md` — 文档化 CodeGraph 索引架构、查询 API、使用场景和维护指南
  - 参考现有 `.agents/skills/coding/SKILL.md` 的格式和结构

  **Must NOT do**:
  - 不引入外部搜索服务或数据库
  - 不修改任何编译系统或构建流程

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: 需要创建 Skill 文件和文档，涉及工具使用指导
  - **Skills**: [`writing-skills`]
    - `writing-skills`: 需要遵循 Skill 文件创建规范

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T6, T7, T8, T9)
  - **Blocks**: None
  - **Blocked By**: Task 4

  **References**:
  - `.agents/skills/coding/SKILL.md` — 现有 Skill 文件格式参考
  - `.agents/skills/context-pruning/SKILL.md` — 另一个实用 Skill 参考
  - `docs/05-ai-project-os/ai-project-os-core.md` — AI Project OS 核心制度
  - 工具：`ast_grep_search`, `lsp_symbols`, `lsp_find_references` — CodeGraph 依赖的核心分析工具

  **Acceptance Criteria**:
  - [ ] `.opencode/skills/codegraph/SKILL.md` 文件存在，格式正确
  - [ ] `docs/05-ai-project-os/codegraph-index.md` 文件存在
  - [ ] Skill 包含如何使用 AST/符号/引用工具进行代码索引查询的具体指导
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过

  **QA Scenarios**:
  ```
  Scenario: 验证 CodeGraph 技能文件格式
    Tool: Bash
    Steps:
      1. ls -la .opencode/skills/codegraph/SKILL.md
      2. grep -c "## " .opencode/skills/codegraph/SKILL.md
    Expected Result: 文件存在，至少包含 3 个章节标题
    Evidence: .omo/evidence/task-5-codegraph-skill.txt

  Scenario: 验证 CodeGraph 文档存在
    Tool: Bash
    Steps:
      1. ls -la docs/05-ai-project-os/codegraph-index.md
      2. wc -l docs/05-ai-project-os/codegraph-index.md
    Expected Result: 文档存在且非空（>50 行）
    Evidence: .omo/evidence/task-5-codegraph-doc.txt

  Scenario: 验证编码合规
    Tool: Bash
    Steps:
      1. python tools/ai-governance/check_text_encoding.py
    Expected Result: PASS
    Evidence: .omo/evidence/task-5-encoding.txt
  ```

  **Commit**: YES
  - Message: `feat(codegraph): add codegraph index skill and docs`
  - Files: `.opencode/skills/codegraph/SKILL.md`, `docs/05-ai-project-os/codegraph-index.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 6. **实现 CI/CD 策略文档**

  **What to do**:
  - 创建 `docs/05-ai-project-os/ci-cd-strategy.md` — 文档化 CI/CD 管线策略：
    - 构建/测试/发布的职责矩阵
    - 门禁条件（哪些检查必须通过才能合并）
    - 分支策略与 workflow 对应关系
    - 回滚策略
    - workflow 命名规范
  - 审查 `.github/workflows/` 下的 9 个 workflow 文件，确保与策略文档一致
  - 如有必要，微调 workflow YAML 文件的命名、触发条件或步骤

  **Must NOT do**:
  - 不改变现有的 CI 行为（仅文档化和命名对齐）
  - 不引入新的 CI 步骤或服务

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: 需要文档编写和 workflow 审查
  - **Skills**: [`ci-workflow-review`]
    - `ci-workflow-review`: 需要审查 CI/CD workflow 正确性

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T5, T7, T8, T9)
  - **Blocks**: None
  - **Blocked By**: Task 4

  **References**:
  - `.github/workflows/` — 所有 9 个现有 workflow 文件需审查
  - `docs/05-ai-project-os/ai-project-os-core.md` — 制度核心
  - `docs/05-ai-project-os/huayan-implementation-profile.md` — 项目配置
  - `AGENTS.md` — 构建与测试规则（cmake/ctest/encoding check）

  **Acceptance Criteria**:
  - [ ] `docs/05-ai-project-os/ci-cd-strategy.md` 文件存在
  - [ ] 文档覆盖职责矩阵、门禁条件、分支策略、回滚策略
  - [ ] 所有 workflow 文件命名与策略文档一致
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过

  **QA Scenarios**:
  ```
  Scenario: 验证 CI/CD 策略文档存在
    Tool: Bash
    Steps:
      1. ls -la docs/05-ai-project-os/ci-cd-strategy.md
      2. grep -c "职责矩阵\|门禁\|分支策略\|回滚" docs/05-ai-project-os/ci-cd-strategy.md
    Expected Result: 文件存在，覆盖 4 个核心章节
    Evidence: .omo/evidence/task-6-cicd-doc.txt

  Scenario: 验证 workflow 文件完整性
    Tool: Bash
    Steps:
      1. ls .github/workflows/*.yml | wc -l
    Expected Result: 至少 9 个 workflow 文件存在
    Evidence: .omo/evidence/task-6-workflows.txt
  ```

  **Commit**: YES
  - Message: `docs(ci-cd): add CI/CD strategy documentation`
  - Files: `docs/05-ai-project-os/ci-cd-strategy.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 7. **实现 Atomic Task Gate 文档**

  **What to do**:
  - 创建 `docs/05-ai-project-os/atomic-task-gate.md` — 文档化原子任务门禁规范：
    - Atomic Task 定义标准（粒度、独立性、可验证性）
    - Atomic Task Gate checklist
    - 验证证据要求（构建、测试、编码检查）
    - Issue 拆分规则（何时需要拆分、拆分标准）
    - 门禁审批流程
  - 参考现有 issue-triage 和 issue-splitter 技能的实践

  **Must NOT do**:
  - 不创建新的 Issue 管理流程（仅文档化已有的实践）
  - 不修改现有 Issue

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 需要制度文档编写
  - **Skills**: [`issue-triage`, `issue-splitter`]
    - `issue-triage`: 需要 Issue 分类规则参考
    - `issue-splitter`: 需要 Issue 拆分规则参考

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T5, T6, T8, T9)
  - **Blocks**: None
  - **Blocked By**: Task 4

  **References**:
  - `.agents/skills/issue-triage/SKILL.md` — Issue 分类技能
  - `.agents/skills/issue-splitter/SKILL.md` — Issue 拆分技能
  - `docs/05-ai-project-os/ai-project-os-core.md` — 制度核心
  - `AGENTS.md` — 紧凑规则索引中的完成定义

  **Acceptance Criteria**:
  - [ ] `docs/05-ai-project-os/atomic-task-gate.md` 文件存在
  - [ ] 包含 Atomic Task 定义、checklist、证据要求
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过

  **QA Scenarios**:
  ```
  Scenario: 验证 Atomic Task Gate 文档存在
    Tool: Bash
    Steps:
      1. ls -la docs/05-ai-project-os/atomic-task-gate.md
      2. grep -c "Atomic Task\|checklist\|证据\|门禁" docs/05-ai-project-os/atomic-task-gate.md
    Expected Result: 文件存在，覆盖核心概念
    Evidence: .omo/evidence/task-7-atg-doc.txt
  ```

  **Commit**: YES
  - Message: `docs(gate): add Atomic Task Gate documentation`
  - Files: `docs/05-ai-project-os/atomic-task-gate.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 8. **实现 Batch Pipeline 文档**

  **What to do**:
  - 创建 `docs/05-ai-project-os/batch-pipeline.md` — 文档化 AI Agent 批量执行管线：
    - 批量任务的调度模型
    - 并行执行规范（任务分组、依赖管理）
    - 结果归集和验证流程
    - 错误处理和重试策略
    - 与 CodeGraph 索引和 Skill 机制的集成方式
  - 参考现有 `.opencode/skills/` 中的 OpenSpec 技能使用模式

  **Must NOT do**:
  - 不实现具体的批量调度服务
  - 不引入新的运行时依赖

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 需要管线架构文档编写
  - **Skills**: [`openspec-apply-change`]
    - `openspec-apply-change`: 需要了解 AI Agent 任务执行模式

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T5, T6, T7, T9)
  - **Blocks**: None
  - **Blocked By**: Task 4

  **References**:
  - `.opencode/skills/openspec-apply-change/SKILL.md` — 任务执行 Skill 参考
  - `docs/05-ai-project-os/tool-adapter-policy.md` — 工具适配策略
  - `docs/05-ai-project-os/tool-adapter-registry.md` — 工具适配器注册表
  - `docs/05-ai-project-os/tool-adapter-operation-playbook.md` — 执行手册

  **Acceptance Criteria**:
  - [ ] `docs/05-ai-project-os/batch-pipeline.md` 文件存在
  - [ ] 覆盖调度模型、并行执行、结果归集、错误处理
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过

  **QA Scenarios**:
  ```
  Scenario: 验证 Batch Pipeline 文档存在
    Tool: Bash
    Steps:
      1. ls -la docs/05-ai-project-os/batch-pipeline.md
      2. grep -c "调度\|并行\|归集\|错误\|重试" docs/05-ai-project-os/batch-pipeline.md
    Expected Result: 文件存在，覆盖核心管线概念
    Evidence: .omo/evidence/task-8-pipeline-doc.txt
  ```

  **Commit**: YES
  - Message: `docs(pipeline): add Batch Pipeline documentation`
  - Files: `docs/05-ai-project-os/batch-pipeline.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

- [x] 9. **实现 PO Agent 角色文档**

  **What to do**:
  - 创建 `docs/05-ai-project-os/po-agent.md` — 文档化 Product Owner Agent 角色：
    - PO Agent 的职责边界（能做/不能做什么）
    - PO Agent 的审批权限（哪些决策需要 PO 代理）
    - 工作流节点（Issue 评审、PR 审批、Owner Gate）
    - 与人工 PO 的协作模式
    - 工具适配：MCP、Webhook 等外部能力的审批流程
  - 参考现有 owner-gate 技能和角色定义

  **Must NOT do**:
  - 不创建新的审批流程（仅文档化已有规则）
  - 不修改现有 owner-gate 技能

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 需要角色定义文档编写
  - **Skills**: [`owner-gate`]
    - `owner-gate`: 需要了解 Owner Gate 审批流程

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T5, T6, T7, T8)
  - **Blocks**: None
  - **Blocked By**: Task 4

  **References**:
  - `.agents/skills/owner-gate/SKILL.md` — Owner Gate 技能
  - `docs/05-ai-project-os/tool-adapter-policy.md` — 工具适配策略
  - `docs/05-ai-project-os/huayan-implementation-profile.md` — 项目配置
  - `AGENTS.md` — 安全边界规则

  **Acceptance Criteria**:
  - [ ] `docs/05-ai-project-os/po-agent.md` 文件存在
  - [ ] 覆盖职责边界、审批权限、工作流节点
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过

  **QA Scenarios**:
  ```
  Scenario: 验证 PO Agent 文档存在
    Tool: Bash
    Steps:
      1. ls -la docs/05-ai-project-os/po-agent.md
      2. grep -c "职责\|审批\|权限\|工作流" docs/05-ai-project-os/po-agent.md
    Expected Result: 文件存在，覆盖角色定义核心内容
    Evidence: .omo/evidence/task-9-po-doc.txt
  ```

  **Commit**: YES
  - Message: `docs(po): add PO Agent role documentation`
  - Files: `docs/05-ai-project-os/po-agent.md`
  - Pre-commit: `python tools/ai-governance/check_text_encoding.py`

---

## Final Verification Wave

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file). For each "Must NOT Have": search codebase for forbidden patterns. Check evidence files exist in .omo/evidence/.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Document Quality Review** — `unspecified-high`
  Read all 5 docs in `docs/05-ai-project-os/`. Check: structural completeness, encoding compliance (`check_text_encoding.py`), Chinese language quality, cross-reference consistency.
  Output: `Docs [N/N pass] | Encoding [PASS/FAIL] | VERDICT`

- [x] F3. **Real Manual QA** — `unspecified-high`
  Execute EVERY QA scenario from EVERY task. Follow exact steps, capture evidence. Test cross-task integration.
  Output: `Scenarios [N/N pass] | VERDICT`

- [x] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff. Verify 1:1 — everything in spec was built, nothing beyond spec was built. Check "Must NOT do" compliance.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

| Task | Commit Message | Files |
|------|----------------|-------|
| 1 | `spec(v0.1.1.0): add proposal for dev infrastructure supplement` | `openspec/changes/v0-1-1-0-supplement/proposal.md` |
| 2+3 | `spec(v0.1.1.0): add design and specs for dev infrastructure` | design.md + 5 spec files |
| 4 | `spec(v0.1.1.0): add tasks for dev infrastructure supplement` | tasks.md |
| 5 | `feat(codegraph): add codegraph index skill and docs` | skill + doc files |
| 6 | `docs(ci-cd): add CI/CD strategy documentation` | doc + workflow files |
| 7 | `docs(gate): add Atomic Task Gate documentation` | doc files |
| 8 | `docs(pipeline): add Batch Pipeline documentation` | doc files |
| 9 | `docs(po): add PO Agent role documentation` | doc files |

---

## Success Criteria

### Verification Commands
```bash
openspec status --change "v0-1-1-0-supplement"  # Expected: all artifacts done
python tools/ai-governance/check_text_encoding.py  # Expected: PASS
ls docs/05-ai-project-os/codegraph-index.md  # Expected: file exists
ls docs/05-ai-project-os/ci-cd-strategy.md  # Expected: file exists
ls docs/05-ai-project-os/atomic-task-gate.md  # Expected: file exists
ls docs/05-ai-project-os/batch-pipeline.md  # Expected: file exists
ls docs/05-ai-project-os/po-agent.md  # Expected: file exists
ls .opencode/skills/codegraph/SKILL.md  # Expected: file exists
```

### Final Checklist
- [x] OpenSpec 变更所有构件完成
- [x] 5 篇文档存在于 `docs/05-ai-project-os/`
- [x] CodeGraph 技能实现完成
- [x] CI/CD workflow 与策略文档对齐
- [x] 所有文档通过编码检查
- [x] Oracle 审计通过
- [x] 用户确认完成
