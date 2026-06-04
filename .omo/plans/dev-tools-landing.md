# 开发基础设施工具落地计划（Dev Tools Landing）

## TL;DR

> **Quick Summary**: 一次性将 OpenSpec、CodeGraph 和 PO Agent/Batch Pipeline 三个开发基础设施工具投入日常生产运转。
>
> **Deliverables**:
> - OpenSpec: 升级 CLI → 配置 config.yaml → 写 10 个 specs
> - CodeGraph: 纳入本地验证流程
> - PO Agent / Batch Pipeline: 建立可操作的手动入口
>
> **Estimated Effort**: Large (~2-3h)
> **Parallel Execution**: YES — 3 waves with heavy parallelism
> **Critical Path**: Wave 1 (foundation) → Wave 2 (specs) → Wave 3 (integration) → F1

---

## Context

### Original Request
用户要求落地三个开发基础设施工具（OpenSpec / CodeGraph / Superpowers）到 Huayan 日常研发流程。

### Interview Summary
**Key Decisions**:
- 一次性全做，不分阶段
- OpenSpec: 8-12 个 specs，从零写起（非从文档转换）
- "Superpowers" 在 Huayan 中未采用（reference-only），实际指 PO Agent + Batch Pipeline 协议
- AGENTS.md 已是正确根入口，无需大量定制

**Research Findings**:
- OpenSpec v1.4.1 CLI 已安装，需升级到最新版；config.yaml 空、specs/ 空、changes/ 空；4 个 opsx 命令 + 4 个 skill 存在
- CodeGraph 5.5MB 索引就绪，4 个治理文档已覆盖，只需纳入日常流程
- PO Agent/Batch Pipeline: 6+ 文档制度完整，均为操作协议非自动化脚本

---

## Work Objectives

### Core Objective
一次性将 OpenSpec、CodeGraph 和 PO Agent/Batch Pipeline 三个开发基础设施工具投入日常生产运转。

### Scope IN
1. **OpenSpec**: 升级 CLI → 配置 config.yaml → 从零写 10 个 specs
2. **CodeGraph**: 纳入日常验证流程
3. **PO Agent / Batch Pipeline**: 建立手动入口工作流
4. 本文档更新

### Scope OUT
- ❌ 不安装或深度集成 Superpowers（Systematic 插件包概念）
- ❌ 不自动化 CI/CD 管线
- ❌ 不修改 AGENTS.md 结构
- ❌ 不修改 docs/05-ai-project-os/ 治理文档内容
- ❌ 不涉及 Qt/QML/CMake 代码修改
- ❌ 不实现完整 CI 自动化

---

## Verification Strategy

### Test Decision
- **Automated tests**: None (documentation/config/process work)
- **Agent QA**: Bash/file existence checks per task
- **Evidence path**: `.omo/evidence/dev-tools-landing/`

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation — parallel):
├── T1: OpenSpec CLI upgrade (v1.4.1 → latest)
├── T2: OpenSpec config.yaml project context + rules
├── T3: CodeGraph health check + daily-use doc
├── T4: PO Agent workflow entry doc
└── T5: Batch Pipeline entry doc + handoff entry

Wave 2 (OpenSpec Specs — Batch A, 6 specs parallel):
├── T6: Spec: Project/Governance (00-project/)
├── T7: Spec: Product Definition (01-product/)
├── T8: Spec: Architecture (03-architecture/)
├── T9: Spec: Roadmap (02-roadmap/)
├── T10: Spec: AI Project OS (05-ai-project-os/)
└── T11: Spec: Release Process (07-release/)

Wave 2B (OpenSpec Specs — Batch B, 4 specs parallel):
├── T12: Spec: Development Process (04-development/)
├── T13: Spec: Design System (06-design/)
├── T14: Spec: Testing & QA
└── T15: Spec: Security & Compliance

Wave 3 (Integration — parallel):
├── T16: CodeGraph validation integration script
├── T17: PO Agent workflow test run
├── T18: Batch Pipeline practice run
└── T19: Handoff manual entry verify

Wave FINAL:
└── F1: Comprehensive QA

Critical Path: T2→T6-15→T16-19→F1
```

### Dependency Matrix
- **T1**: → T6-15（spec 任务需要新 CLI）
- **T2**: → T6-15（spec 任务依赖 config.yaml 就绪）
- **T3**: → T16（CodeGraph 验证脚本）
- **T4**: → T17（PO Agent 工作流）
- **T5**: → T18, T19（Batch Pipeline + Handoff）
- **T6-15**: 相互独立（可全并行）
- **T16-19**: 相互独立（可并行）
- **T1-T5**: 相互独立（Wave 1 全并行）

---

## TODOs

- [x] 1. **OpenSpec CLI 升级（v1.4.1 → latest）**

  **What to do**:
  - 检查当前 OpenSpec CLI 版本：`openspec --version`
  - 使用 npm/pip/brew 升级到最新稳定版（v1.8.x）
  - 验证升级后 CLI 可用：`openspec --help`
  - 记录升级后的版本号到 `.omo/notepads/dev-tools-landing/learnings.md`

  **Must NOT do**:
  - 不修改任何现有配置文件或 spec 文件

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 1
  - **Can Run In Parallel**: YES（与 T2-T5 并行）
  - **Blocks**: T6-15（spec 任务需要新 CLI 验证）
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] CLI 升级成功，`openspec --version` 返回 v1.8.x
  - [ ] 版本号记录到 learnings.md

  **QA Scenarios**:
  ```
  Scenario: 验证 OpenSpec CLI 已升级
    Tool: Bash
    Steps:
      1. openspec --version
    Expected: 版本号 v1.8.x（x >= 0）
    Evidence: .omo/evidence/dev-tools-landing/t1-version.txt
  ```

- [x] 2. **OpenSpec config.yaml 项目上下文配置**

  **What to do**:
  - 编辑 `openspec/config.yaml`
  - 取消 `context:` 注释，填入 Huayan 项目上下文：
    ```yaml
    context: |
      技术栈：Qt 6.8.3、QML、C++20、CMake 3.27+、Ninja
      领域：模型驱动工业应用平台
      项目名称：Huayan（华颜）
      构建：cmake -B build -G Ninja
      测试：cmake --build build && ctest --output-on-failure
      规范体系：docs/00-project/、docs/05-ai-project-os/ 等
      AGENTS.md 是唯一 AI agent 根入口
    ```
  - 取消 `rules:` 注释，填入 Huayan 特定规则:
    ```yaml
    rules:
      proposal:
        - 提案必须引用相关的 GitHub Issue
        - 必须包含 scope IN/OUT 章节
        - 聚焦在可交付的原子变更
      tasks:
        - 每个任务实现后必须可构建验证
        - 必须包含 Agent QA 验证步骤
    ```

  **Must NOT do**:
  - 不修改 schema 行
  - 不添加非 Huayan 的技术栈信息

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 1
  - **Can Run In Parallel**: YES（与 T1, T3-T5 并行）
  - **Blocks**: T6-T15（spec 任务依赖配置就绪）
  - **Blocked By**: None（基本配置可独立完成，升级后优化）

  **Acceptance Criteria**:
  - [ ] config.yaml 中 context 已填充 Huayan 实际技术栈
  - [ ] rules 已针对 Huayan 定制
  - [ ] 所有注释掉的示例内容已被替换

  **QA Scenarios**:
  ```
  Scenario: 验证 config.yaml 配置完整
    Tool: Bash
    Steps:
      1. grep -q "Qt 6.8.3" openspec/config.yaml
      2. grep -q "context" openspec/config.yaml
      3. grep -q "rules" openspec/config.yaml
    Expected: 所有关键配置行存在
    Evidence: .omo/evidence/dev-tools-landing/t2-config.txt
  ```

- [x] 3. **CodeGraph 健康检查 + 日常使用文档**

  **What to do**:
  - 运行 `codegraph query "ProjectDocument"` 验证索引可查询
  - 创建一个简化使用文档 `.omo/notepads/dev-tools-landing/codegraph-usage.md`
  - 文档内容：如何运行查询、典型查询模式（类/函数/符号查找）、已知限制（QML 不支持等）
  - 验证 `check_local_ai_tooling.py --strict-codegraph` 通过

  **Must NOT do**:
  - 不修改 .codegraph/ 文件
  - 不重新初始化索引（已就绪）

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 1
  - **Can Run In Parallel**: YES（与 T1, T2, T4, T5 并行）
  - **Blocks**: T16
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] `codegraph query` 返回结果
  - [ ] 使用文档创建成功
  - [ ] 严格检查脚本通过

  **QA Scenarios**:
  ```
  Scenario: CodeGraph 就绪验证
    Tool: Bash
    Steps:
      1. python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
    Expected: 返回成功消息
    Evidence: .omo/evidence/dev-tools-landing/t3-codegraph.txt
  ```

- [x] 4. **PO Agent 工作流入口文档**

  **What to do**:
  - 创建 `.omo/notepads/dev-tools-landing/po-agent-workflow.md`
  - 内容：PO Agent 工作流的 step-by-step 手册
    - 前置条件（从 GitHub Issue 读取任务）
    - 核心流程（Isse → Branch → Implementation → Review → Merge → Cleanup）
    - 关键门禁（Atomic Task Gate、Owner Gate、PR Review）
    - 回写要求（GitHub Issue 状态更新、审计归档）
    - 常用命令速查
  - 引用现有制度文档：`po-agent-profile.md`、`po-worker-coordination-hard-gate.md`、`agent-handoff-index.md`

  **Must NOT do**:
  - 不修改 docs/05-ai-project-os/ 下的治理文档
  - 不创建重复的制度文档

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 1
  - **Can Run In Parallel**: YES（与 T1-T3, T5 并行）
  - **Blocks**: T17
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] 工作流文档包含完整步骤
  - [ ] 引用现有制度文档至少 3 处
  - [ ] 包含常用命令速查

  **QA Scenarios**:
  ```
  Scenario: PO Agent 文档完整性验证
    Tool: Bash
    Steps:
      1. test -f .omo/notepads/dev-tools-landing/po-agent-workflow.md
      2. grep -q "Atomic Task Gate" ...
      3. grep -q "Owner Gate" ...
      4. grep -q "agent-handoff-index" ...
    Expected: 文件存在、关键章节存在
    Evidence: .omo/evidence/dev-tools-landing/t4-po-agent.txt
  ```

- [x] 5. **Batch Pipeline 入口文档 + Handoff 手动入口**

  **What to do**:
  - 创建 `.omo/notepads/dev-tools-landing/batch-pipeline-entry.md`
  - 内容：
    - Batch Pipeline 触发条件（何时需要批量处理）
    - Worker 领取规则（10 个 Batch 状态说明）
    - 自复核要求（7 项检查）
    - PR 真实性和合并规则
  - 创建 `.omo/notepads/dev-tools-landing/handoff-manual-entry.md`
  - 内容：
    - Handoff 命令（`/handoff`）的使用场景
    - 手动触发 handoff 的步骤
    - Handler 接手时需要的上下文信息清单
  - 引用 `agent-handoff-index.md`、`batch-pipeline-self-review-protocol.md`

  **Must NOT do**:
  - 不修改 docs/05-ai-project-os/ 下的原始协议文档

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 1
  - **Can Run In Parallel**: YES（与 T1-T4 并行）
  - **Blocks**: T18, T19
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] Batch Pipeline 入口文档完整
  - [ ] Handoff 手动入口文档完整
  - [ ] 至少引用 2 个现有制度文档

  **QA Scenarios**:
  ```
  Scenario: Batch + Handoff 文档验证
    Tool: Bash
    Steps:
      1. test -f .omo/notepads/dev-tools-landing/batch-pipeline-entry.md
      2. test -f .omo/notepads/dev-tools-landing/handoff-manual-entry.md
      3. grep -q "agent-handoff-index" .omo/notepads/dev-tools-landing/handoff-manual-entry.md
    Expected: 文件存在、引用正确
    Evidence: .omo/evidence/dev-tools-landing/t5-batch-handoff.txt
  ```

---

- [x] 6. **Spec: Project/Governance（00-project/）**

  **What to do**:
  - 在 `openspec/specs/project/spec.md` 创建项目治理 spec
  - 覆盖：项目目标、治理结构、AI 工作制度、仓库结构约定、开源策略
  - 引用 `docs/00-project/` 目录下的现有文档
  - 每个章节包含：目的、规则、示例（如适用）

  **Must NOT do**:
  - 不复制 docs/ 全部内容，而是浓缩为 spec 简洁格式
  - 不引入新的治理规则

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2
  - **Can Run In Parallel**: YES（与 T7-T11 并行）
  - **Blocks**: None
  - **Blocked By**: T2（config.yaml 需就绪）; 与 T7-T11 全并行

  **References**:
  - `docs/00-project/README.md` — 项目治理主体文档
  - `AGENTS.md` — AI 工作制度

  **Acceptance Criteria**:
  - [ ] `openspec/specs/project/spec.md` 文件存在
  - [ ] 内容覆盖项目目标和治理结构

  **QA Scenarios**:
  ```
  Scenario: 验证 Project spec 存在且有效
    Tool: Bash
    Steps:
      1. test -f openspec/specs/project/spec.md
      2. openspec lint openspec/specs/project/spec.md (如存在该命令)
    Expected: spec 文件存在，格式正确
    Evidence: .omo/evidence/dev-tools-landing/t6-project-spec.txt
  ```

- [x] 7. **Spec: Product Definition（01-product/）**

  **What to do**:
  - 在 `openspec/specs/product/spec.md` 创建产品定义 spec
  - 覆盖：产品愿景、目标用户、核心功能、产品定位（模型驱动工业应用平台）
  - 引用 `docs/01-product/` 目录下的现有文档

  **Must NOT do**:
  - 不复制 docs/ 全部内容

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2
  - **Can Run In Parallel**: YES（与 T6, T8-T11 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/01-product/README.md`
  - `docs/01-product/` 下的子文档

  **Acceptance Criteria**:
  - [ ] `openspec/specs/product/spec.md` 文件存在
  - [ ] 覆盖产品定义核心内容

  **QA Scenarios**:
  ```
  Scenario: 验证 Product spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/product/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t7-product-spec.txt
  ```

- [x] 8. **Spec: Architecture（03-architecture/）**

  **What to do**:
  - 在 `openspec/specs/architecture/spec.md` 创建架构 spec
  - 覆盖：整体架构分层、C++ 后端架构（领域层/应用层/基础设施层）、Qt/QML 前端架构、模块边界、数据流
  - 引用 `docs/03-architecture/` 和 `standard-cpp-backend-architecture.md`

  **Must NOT do**:
  - 不引入未经确认的新架构设计

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2
  - **Can Run In Parallel**: YES（与 T6, T7, T9-T11 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/03-architecture/README.md`
  - `docs/05-ai-project-os/standard-cpp-backend-architecture.md`
  - `docs/03-architecture/standard-layer-architecture.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/architecture/spec.md` 文件存在
  - [ ] 覆盖架构分层和后端架构

  **QA Scenarios**:
  ```
  Scenario: 验证 Architecture spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/architecture/spec.md
      2. grep -q "领域层" openspec/specs/architecture/spec.md
    Expected: 文件存在，关键术语存在
    Evidence: .omo/evidence/dev-tools-landing/t8-arch-spec.txt
  ```

- [x] 9. **Spec: Roadmap（02-roadmap/）**

  **What to do**:
  - 在 `openspec/specs/roadmap/spec.md` 创建路线图 spec
  - 覆盖：版本规划、里程碑、当前阶段目标、开发优先级
  - 引用 `docs/02-roadmap/` 目录下的现有文档

  **Must NOT do**:
  - 不创建新的路线图承诺

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2
  - **Can Run In Parallel**: YES（与 T6-T8, T10, T11 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/02-roadmap/README.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/roadmap/spec.md` 文件存在
  - [ ] 覆盖版本规划和里程碑

  **QA Scenarios**:
  ```
  Scenario: 验证 Roadmap spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/roadmap/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t9-roadmap-spec.txt
  ```

- [x] 10. **Spec: AI Project OS（05-ai-project-os/）**

  **What to do**:
  - 在 `openspec/specs/ai-project-os/spec.md` 创建 AI Project OS spec
  - 覆盖：AI 制度核心、Huayan Implementation Profile、工具适配策略、Agent Handoff、PO Agent、Batch Pipeline 需要包含的基础协议
  - 引用 `docs/05-ai-project-os/` 目录下的核心文档

  **Must NOT do**:
  - 不覆盖非核心的 AI Project OS 文档（只提取关键制度）

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2
  - **Can Run In Parallel**: YES（与 T6-T9, T11 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/05-ai-project-os/ai-project-os-core.md`
  - `docs/05-ai-project-os/huayan-implementation-profile.md`
  - `docs/05-ai-project-os/tool-adapter-policy.md`
  - `docs/05-ai-project-os/agent-handoff-index.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/ai-project-os/spec.md` 文件存在
  - [ ] 覆盖 AI 制度核心和 Huayan 实现

  **QA Scenarios**:
  ```
  Scenario: 验证 AI Project OS spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/ai-project-os/spec.md
      2. grep -q "Huayan Implementation Profile" ...
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t10-aipos-spec.txt
  ```

- [x] 11. **Spec: Release Process（07-release/）**

  **What to do**:
  - 在 `openspec/specs/release/spec.md` 创建发布流程 spec
  - 覆盖：版本号管理、发布流程、CHANGELOG 规范、门禁检查、发布证据收集
  - 引用 `docs/07-release/` 目录下的现有文档

  **Must NOT do**:
  - 不简化或修改现有发布流程

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2
  - **Can Run In Parallel**: YES（与 T6-T10 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/07-release/README.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/release/spec.md` 文件存在
  - [ ] 覆盖发布流程核心步骤

  **QA Scenarios**:
  ```
  Scenario: 验证 Release spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/release/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t11-release-spec.txt
  ```

---

- [x] 12. **Spec: Development Process（04-development/）**

  **What to do**:
  - 在 `openspec/specs/development/spec.md` 创建开发流程 spec
  - 覆盖：Git 分支策略、PR 规范、代码规范、测试要求、验证流程
  - 引用 `docs/04-development/` 目录下的现有文档

  **Must NOT do**:
  - 不改变现有开发流程约定

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2B
  - **Can Run In Parallel**: YES（与 T13-T15 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/04-development/README.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/development/spec.md` 文件存在
  - [ ] 覆盖分支策略和 PR 规范

  **QA Scenarios**:
  ```
  Scenario: 验证 Development spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/development/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t12-dev-spec.txt
  ```

- [x] 13. **Spec: Design System（06-design/）**

  **What to do**:
  - 在 `openspec/specs/design/spec.md` 创建设计系统 spec
  - 覆盖：UI/UX 设计原则、组件规范、主题系统、设计工具链
  - 引用 `docs/06-design/` 目录下的现有文档

  **Must NOT do**:
  - 不引入新的设计约束

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2B
  - **Can Run In Parallel**: YES（与 T12, T14, T15 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `docs/06-design/README.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/design/spec.md` 文件存在

  **QA Scenarios**:
  ```
  Scenario: 验证 Design spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/design/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t13-design-spec.txt
  ```

- [x] 14. **Spec: Testing & QA**

  **What to do**:
  - 在 `openspec/specs/testing/spec.md` 创建测试与 QA spec
  - 覆盖：测试框架（ctest）、测试层级（单元/集成/端到端）、覆盖率要求、CI 集成、本地验证规范
  - 引用 `docs/04-development/`、`AGENTS.md` 构建测试部分、`tools/ai-governance/` 下的验证脚本

  **Must NOT do**:
  - 不规定具体的覆盖率百分比数值

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2B
  - **Can Run In Parallel**: YES（与 T12, T13, T15 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `AGENTS.md` 构建与测试章节
  - `tools/ai-governance/check_text_encoding.py`
  - `tools/ai-governance/check_local_ai_tooling.py`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/testing/spec.md` 文件存在
  - [ ] 覆盖测试层级和验证规范

  **QA Scenarios**:
  ```
  Scenario: 验证 Testing spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/testing/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t14-testing-spec.txt
  ```

- [x] 15. **Spec: Security & Compliance**

  **What to do**:
  - 在 `openspec/specs/security/spec.md` 创建安全与合规 spec
  - 覆盖：安全边界（API 密钥、凭据、外部依赖）、OWASP 指南、代码安全审查流程、依赖许可策略
  - 引用 `AGENTS.md` 安全边界章节和 `.agents/skills/security-buddy/SKILL.md`

  **Must NOT do**:
  - 不引入未经验证的安全策略

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 2B
  - **Can Run In Parallel**: YES（与 T12-T14 并行）
  - **Blocks**: None
  - **Blocked By**: T2

  **References**:
  - `AGENTS.md` 安全边界章节
  - `.agents/skills/security-buddy/SKILL.md`

  **Acceptance Criteria**:
  - [ ] `openspec/specs/security/spec.md` 文件存在

  **QA Scenarios**:
  ```
  Scenario: 验证 Security spec 存在
    Tool: Bash
    Steps:
      1. test -f openspec/specs/security/spec.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t15-security-spec.txt
  ```

---

- [x] 16. **CodeGraph 验证集成脚本**

  **What to do**:
  - 创建 `.omo/notepads/dev-tools-landing/codegraph-validation.sh`
  - 脚本内容：运行 CodeGraph 查询验证索引可工作
    ```bash
    #!/bin/bash
    # CodeGraph 日常验证脚本
    QUERIES=("ProjectDocument" "DataFlow" "MQTT" "ProtocolAdapter")
    for q in "${QUERIES[@]}"; do
      echo "Querying: $q"
      codegraph query "$q" --limit 3 || exit 1
    done
    echo "All CodeGraph queries passed."
    ```
  - 将脚本链接到验证流程中（可选：在 `.omo/notepads/dev-tools-landing/` 下添加 README 说明如何运行）
  - 文档说明：开发者 daily check 时可以运行此脚本确认 CodeGraph 还活着

  **Must NOT do**:
  - 不修改现有 CI 配置文件
  - 不添加 git hooks

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 3
  - **Can Run In Parallel**: YES（与 T17-T19 并行）
  - **Blocks**: None
  - **Blocked By**: T3

  **References**:
  - T3 创建的 CodeGraph 使用文档

  **Acceptance Criteria**:
  - [ ] 验证脚本创建成功
  - [ ] 脚本可执行并返回成功

  **QA Scenarios**:
  ```
  Scenario: 验证 CodeGraph 脚本可执行
    Tool: Bash
    Steps:
      1. chmod +x .omo/notepads/dev-tools-landing/codegraph-validation.sh
      2. .omo/notepads/dev-tools-landing/codegraph-validation.sh
    Expected: 所有查询返回成功（exit 0）
    Evidence: .omo/evidence/dev-tools-landing/t16-codegraph-script.txt
  ```

- [x] 17. **PO Agent 工作流试运行**

  **What to do**:
  - 按照 T4 创建的入口文档，实际执行一次 PO Agent 完整工作流（dry-run）
  - 步骤：选择一个微小任务（比如：更新 CHANGELOG 的一个条目）→ 走通分支创建 → 实现 → 本地验证 → 准备 PR
  - 记录试运行过程中发现的问题和缺失步骤到 `.omo/notepads/dev-tools-landing/po-agent-feedback.md`
  - 更新 T4 的入口文档修正任何发现的缺失

  **Must NOT do**:
  - 不实际提交 PR（dry-run 到 PR 创建前即可）

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 3
  - **Can Run In Parallel**: YES（与 T16, T18, T19 并行）
  - **Blocks**: None
  - **Blocked By**: T4

  **Acceptance Criteria**:
  - [ ] 试运行记录文件存在
  - [ ] 入口文档根据反馈更新

  **QA Scenarios**:
  ```
  Scenario: 验证 PO Agent 试运行记录存在
    Tool: Bash
    Steps:
      1. test -f .omo/notepads/dev-tools-landing/po-agent-feedback.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t17-po-agent-run.txt
  ```

- [x] 18. **Batch Pipeline 实践运行**

  **What to do**:
  - 按照 T5 创建的入口文档，走通一次 Batch Pipeline 的自复核流程
  - 选择一个已有的微小改动（或模拟一个改动），执行自复核 7 项检查
  - 记录到 `.omo/notepads/dev-tools-landing/batch-pipeline-feedback.md`
  - 更新 T5 的入口文档修正任何发现的缺失

  **Must NOT do**:
  - 不修改原始协议文档

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 3
  - **Can Run In Parallel**: YES（与 T16, T17, T19 并行）
  - **Blocks**: None
  - **Blocked By**: T5

  **Acceptance Criteria**:
  - [ ] 实践运行记录文件存在
  - [ ] 入口文档根据反馈更新

  **QA Scenarios**:
  ```
  Scenario: 验证 Batch Pipeline 实践记录存在
    Tool: Bash
    Steps:
      1. test -f .omo/notepads/dev-tools-landing/batch-pipeline-feedback.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t18-batch-run.txt
  ```

- [x] 19. **Handoff 手动入口验证**

  **What to do**:
  - 按照 T5 创建的 Handoff 手动入口文档，生成一次 handoff 上下文
  - 验证 `/handoff` 命令可用
  - 验证生成的上下文中包含：已完成的任务、待处理的项目、代码库状态快照
  - 记录到 `.omo/notepads/dev-tools-landing/handoff-feedback.md`

  **Must NOT do**:
  - 不修改 handoff 相关代码

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none

  **Parallelization**:
  - **Wave**: 3
  - **Can Run In Parallel**: YES（与 T16-T18 并行）
  - **Blocks**: None
  - **Blocked By**: T5

  **Acceptance Criteria**:
  - [ ] Handoff 命令可执行
  - [ ] 验证反馈记录存在

  **QA Scenarios**:
  ```
  Scenario: 验证 Handoff 入口可用
    Tool: Bash
    Steps:
      1. test -f .omo/notepads/dev-tools-landing/handoff-feedback.md
    Expected: 文件存在
    Evidence: .omo/evidence/dev-tools-landing/t19-handoff-verify.txt
  ```

---

## Final Verification Wave

- [x] F1. **Comprehensive QA** — `unspecified-low`
  Verify:
  - OpenSpec: CLI upgraded, config.yaml configured, 10 specs exist
  - CodeGraph: validation script exists and passes
  - PO Agent / Batch Pipeline: workflow docs exist, entry points verified
  - Evidence: files in `.omo/evidence/dev-tools-landing/`
  Output: `Specs [10/10] | CodeGraph [PASS] | PO-BP [READY] | Handoff [VERIFIED] | VERDICT`

---

## Commit Strategy

- **Groups**: T1-5 → commit 1, T6-15 → commit 2, T16-19 → commit 3, F1 → commit 4
  - Message: `infra(dev-tools): [scope description]`

---

## Success Criteria
- [x] OpenSpec CLI upgraded and working
- [x] 10 specs exist in `openspec/specs/<domain>/spec.md`
- [x] CodeGraph validation script passes
- [x] PO Agent workflow doc available and executable
- [x] Batch Pipeline entry point documented
- [x] Handoff manual trigger documented
