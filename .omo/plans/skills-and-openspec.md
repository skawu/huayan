# 计划一：Skills 审计补充 + OpenSpec 安装启用

## TL;DR

> **快速摘要**：对 23 个已有 Skill 做完整审计并补充内容（16 个 STUB + 7 个 PARTIAL → 全部达到可用标准），安装 OpenSpec 并启用 SDD 工作流，解决 PowerShell 执行策略阻塞问题。
>
> **交付物**：
> - 23 个 Skill 全部具备完整 SKILL.md（Purpose + When to Use + Inputs + Outputs + Steps）
> - 新增缺失的 7 个核心 Skill（planning、coding、validation、pr、branch-lifecycle、owner-gate、audit）
> - OpenSpec 全局安装 + 项目初始化
> - `.agents/` 与 OpenSpec 目录的兼容配置
>
> **预计工作量**：Medium
> **并行执行**：YES — 2 个 Wave
> **关键路径**：修复 PS 执行策略 → 安装 OpenSpec → init → Skills 批量补充

---

## Context

### 需求来源
用户要求：
1. 规划项目的 Skills，积累成 AI Agent 核心资产
2. 安装 OpenSpec 并启用 SSD（Spec-Driven Development）

### 当前状态

**Skills 审计结果**（2026-05-28）：

| 评级 | 数量 | Skill 列表 |
|------|------|-----------|
| COMPLETE（5/5 章节） | **0** | （无） |
| PARTIAL（3-4 章节） | **7** | branch-cleanup, context-pruning, docs-migration, issue-triage, local-validation, pr-review, ui-ux-pro-max |
| STUB（1-2 章节） | **16** | ci-workflow-review, code-review, debug-radar, docs-whisperer, git-commit, issue-gardener, issue-splitter, pr-narrator, qt-cmake-qml-debug, release-executor, repo-cartographer, retrospective-bot, screen-recording, screenshot-capture, security-buddy, spec-aligner |

关键发现：
- **0 个 Skill 有 Outputs 章节** — 全部缺失关键的可验证输出定义
- 全部 23 个 Skill 仅含 SKILL.md 单个文件，无辅助模板/示例/脚本
- `docs/05-ai-project-os/README.md` 要求 9 个核心 AI Skill（Project Context / Issue Intake / Planning / Coding / Validation / PR / Branch Lifecycle / Owner Gate / Audit），其中 **7 个在 `.agents/skills/` 中没有对应实现**

**OpenSpec 环境**：
- Node.js v24.14.0 ✅（满足 ≥20.19.0 要求）
- PowerShell 执行策略 **Restricted** ❌ — 阻止 npm/npx 运行
- 项目无 openspec/ 目录或配置
- 项目已有 `.opencode/` 目录（有 opencode.json）+ `.agents/` 规范目录
- OpenSpec 默认为 `.opencode/commands/` 和 `.opencode/skills/` 生成配置，需注意与 `.agents/` 的兼容

---

## Work Objectives

### 核心目标
1. 将 23 个 Skill 从当前的存根/部分状态提升到完整可用状态
2. 补齐 AI Project OS 规范要求的但缺失的核心 Skill
3. 安装 OpenSpec 并在项目中启用 SDD 工作流

### 具体交付物
- [x] 23 个 SKILL.md 全部补充完整（Purpose + When to Use + Inputs + Outputs + Steps）
- [x] 新增 7 个核心 Skill：planning, coding, validation, pr, branch-lifecycle, owner-gate, audit
- [x] OpenSpec 全局安装 + 项目初始化
- [x] `.agents/` 与 OpenSpec 生成目录的兼容配置
- [x] PowerShell 执行策略修复（如选择此法）

### Must Have
- 每个 Skill 必须有可验证的 QA 场景（Outputs 章节 + 证据路径）
- OpenSpec 安装后能运行 `openspec --version` 和 `openspec list`
- Skills 必须保留在 `.agents/skills/` 作为唯一规范源
- 新增 Skill 必须通过 Owner Gate 审批

### Must NOT Have
- 不删除已有的 `.agents/skills/` 结构去迎合 OpenSpec
- 不在本计划中执行实际的 SDD 规范编写（仅安装启用框架）
- 不将 OpenSpec 生成配置作为 `.agents/` 的覆盖源
- 不改变项目已有的 AGENTS.md 入口规范

---

## Verification Strategy

### 测试决策
- **自动化测试**：无（这是治理/配置工作）
- **Agent-Executed QA**：每个 Task 必须包含可运行的验证场景

### QA 策略
- **CLI 验证**：`openspec --version`、`openspec list`、`openspec validate`
- **文件验证**：检查 openspec/ 目录结构是否正确生成
- **内容验证**：逐文件检查 SKILL.md 是否包含完整 5 章节
- **集成验证**：检查 OpenSpec 生成的命令是否与 `.agents/` 兼容

---

## Execution Strategy

```
Wave 1 (并行 — 环境修复 + OpenSpec 安装 + Skill 框架定义):
├── 1. PowerShell 执行策略修复 [quick]
├── 2. OpenSpec 全局安装 [quick]
├── 3. OpenSpec 项目初始化 [quick]
├── 4. OpenSpec 配置与 .agents/ 兼容适配 [unspecified-high]
├── 5. Skill 质量标准定义 + 模板 [writing]

Wave 2 (并行 — Skills 批量补充，按组并行):
├── 6. 16 个 STUB Skill 补充（批次 A：8 个） [writing]
├── 7. 16 个 STUB Skill 补充（批次 B：8 个） [writing]
├── 8. 7 个 PARTIAL Skill 增强 [writing]
├── 9. 新增 7 个缺失核心 Skill [writing]
├── 10. Skills 索引 + 完整性与集成验证 [unspecified-high]

Wave FINAL:
├── F1. 计划合规审计 (oracle)
├── F2. 质量审查 (unspecified-high)
├── F3. QA 执行 (unspecified-high)
└── F4. 范围忠诚度检查 (deep)

关键路径：1 → 2 → 3 → 4 → 5 → 6-9 → 10 → F1-F4
并行加速：~60% 快于顺序执行
最大并发：Wave 1: 5, Wave 2: 4
```

---

## TODOs

- [x] 1. **修复 PowerShell 执行策略**

  **What to do**：
  - 当前 PS 执行策略为 `Restricted`，阻止 npm/npx 运行脚本
  - 方案 A（推荐）：用 cmd.exe 替代 PowerShell 运行 npm 命令（`cmd /c npm install -g @fission-ai/openspec@latest`）
  - 方案 B：以管理员身份运行 `Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser`
  - 验证 npm 可正常运行：`cmd /c npm --version`

  **Must NOT do**：
  - 不修改系统级执行策略（`-Scope LocalMachine`）
  - 不绕过安全机制（不设置 Unrestricted）

  **Recommended Agent Profile**：
  - **Category**: `quick`
    - 原因：单一环境配置任务，操作标准化
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1（与 Task 2 并行）
  - **Blocks**: Task 2
  - **Blocked By**: None

  **Acceptance Criteria**：
  - [x] `cmd /c npm --version` 输出正常版本号

  **QA Scenarios**：
  ```
  Scenario: npm 正常可执行
    Tool: Bash（cmd /c）
    Preconditions: 无
    Steps:
      1. 执行 cmd /c npm --version
    Expected Result: 输出 npm 版本号（如 10.x.x）
    Evidence: .omo/evidence/task-1-npm-version.txt
  ```

  **Commit**: YES（与 Task 2 合并）
  - Message: `chore(env): fix npm execution policy for OpenSpec install`
  - Files: 无（环境修复，不涉及项目文件）

  **验证结果**：npm v11.9.0 通过 cmd.exe 正常运行 ✅

- [x] 2. **全局安装 OpenSpec CLI**

  **What to do**：
  - 运行 `cmd /c npm install -g @fission-ai/openspec@latest`
  - 验证安装：`cmd /c openspec --version`
  - 确认版本号 ≥ 0.15.0

  **Must NOT do**：
  - 不安装到项目局部依赖（`--save-dev`）
  - 不修改项目的 package.json

  **Recommended Agent Profile**：
  - **Category**: `quick`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 Task 1）
  - **Parallel Group**: Wave 1 顺序
  - **Blocks**: Task 3
  - **Blocked By**: Task 1

  **Acceptance Criteria**：
  - [x] `cmd /c openspec --version` 输出语义版本号

  **QA Scenarios**：
  ```
  Scenario: OpenSpec CLI 可执行
    Tool: Bash（cmd /c）
    Preconditions: Task 1 完成
    Steps:
      1. cmd /c openspec --version
    Expected Result: 输出如 v0.15.0 格式的版本号
    Evidence: .omo/evidence/task-2-openspec-version.txt
  ```

  **Commit**: YES（与 Task 1 合并）

- [x] 3. **OpenSpec 项目初始化**

  **What to do**：
  - 在项目根目录运行 `cmd /c openspec init`
  - 确认生成目录结构：
    ```
    openspec/
    ├── specs/
    ├── changes/
    └── config.yaml
    ```
  - 检查 `openspec/config.yaml` 内容是否正确
  - 运行 `cmd /c openspec list` 确认无异常

  **Must NOT do**：
  - 不覆盖或删除 `docs/05-ai-project-os/` 已有规范
  - 不删除 `.agents/` 目录

  **Recommended Agent Profile**：
  - **Category**: `quick`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: NO
  - **Blocks**: Task 4
  - **Blocked By**: Task 2

  **Acceptance Criteria**：
  - [x] `openspec/` 目录存在且包含 specs/、changes/、config.yaml
  - [x] `openspec list` 命令执行成功
  - [x] `openspec validate` 通过

  **QA Scenarios**：
  ```
  Scenario: OpenSpec 项目初始化正常
    Tool: Bash
    Preconditions: OpenSpec 已全局安装
    Steps:
      1. openspec list
    Expected Result: 无错误输出，列出当前 changes（初始为空）
    Evidence: .omo/evidence/task-3-openspec-list.txt
  ```

  **Commit**: YES
  - Message: `chore(openspec): initialize OpenSpec SDD framework`
  - Files: `openspec/` 目录全部

- [x] 4. **OpenSpec 配置适配（与 `.agents/` 兼容）**

  **What to do**：
  - 运行 `cmd /c openspec update` 让 OpenSpec 生成 AI 工具配置
  - 检查 OpenSpec 是否在 `.opencode/commands/` 和 `.opencode/skills/` 中生成了内容
  - 如果 OpenSpec 生成的 commands/skills 与 `.agents/` 冲突，创建适配层：
    - `.opencode/commands/` → 保留为 OpenSpec 生成的兼容层
    - `.agents/skills/` → 保持为唯一规范源，不做覆盖
    - 在 `openspec/config.yaml` 中设置不覆盖 `.agents/` 的选项（如有）
  - 写入文档说明两个目录的关系

  **Must NOT do**：
  - 不删除 `.agents/` 内容
  - 不将 OpenSpec 生成物标记为规范源

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: NO（依赖 Task 3）
  - **Blocks**: Task 5
  - **Blocked By**: Task 3

  **References**：
  - `.agents/README.md` — 规范源定义
  - `.opencode/opencode.json` — 当前工具配置
  - `openspec/config.yaml` — OpenSpec 配置

  **Acceptance Criteria**：
  - [x] OpenSpec 命令可在 `.opencode/` 中正确生成且不破坏现有配置
  - [x] `.agents/skills/` 内容未受影响
  - [x] 兼容策略已写入文档

  **QA Scenarios**：
  ```
  Scenario: OpenSpec 与 .agents/ 兼容
    Tool: Bash
    Preconditions: Task 3 完成
    Steps:
      1. 检查 .agents/skills/ 列表是否完整无变化
      2. 检查 OpenSpec 生成的 .opencode/commands/ 内容
    Expected Result: .agents/skills/ 23 个目录全部存在；OpenSpec 命令在 .opencode/ 中
    Evidence: .omo/evidence/task-4-compatibility-check.txt
  ```

  **Commit**: YES（与 Task 3 合并）

- [x] 5. **定义 Skill 质量标准 + 创建模板**

  **What to do**：
  - 定义 Skill 的完整结构模板：
    ```markdown
    ---
    name: <skill-name>
    description: <one-line>
    ---
    
    ## Purpose
    [为什么要用]
    
    ## When to use
    [什么情况下应该加载此 Skill]
    
    ## Inputs
    [需要的输入参数/上下文]
    
    ## Outputs
    [执行后的产出物 + 证据路径]
    
    ## Steps
    [详细步骤]
    ```
  - 定义 Skill 质量门禁：
    - 必须有 Purpose 和 When to use
    - 必须有 Inputs 和 Outputs
    - 必须有 Steps（≥3 步）
    - 必须有 QA 场景（≥1 个）
    - 文件大小 ≥ 1KB（排除存根）
  - 将模板写入 `.agents/skills/TEMPLATE.md`
  - 更新 `.agents/README.md` 引用模板

  **Must NOT do**：
  - 不在此任务中修改已有 Skill（后续任务处理）

  **Recommended Agent Profile**：
  - **Category**: `writing`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1（与 Task 1-4 并行）
  - **Blocks**: Tasks 6-9
  - **Blocked By**: None

  **References**：
  - `docs/05-ai-project-os/README.md` — AI Project OS 中定义的 9 个核心 Skill 要求
  - `.agents/skills/branch-cleanup/SKILL.md` — 参考已有的 PARTIAL Skill 结构

  **Acceptance Criteria**：
  - [x] `.agents/skills/TEMPLATE.md` 存在且包含完整 5 章节
  - [x] 质量门禁定义写入模板或独立文档

  **QA Scenarios**：
  ```
  Scenario: 模板结构完整
    Tool: Bash
    Preconditions: 无
    Steps:
      1. 检查 TEMPLATE.md 是否包含 Purpose/When to use/Inputs/Outputs/Steps
    Expected Result: 5 个章节全部存在
    Evidence: .omo/evidence/task-5-template-check.txt
  ```

  **Commit**: YES
  - Message: `feat(skills): add skill quality standard and template`
  - Files: `.agents/skills/TEMPLATE.md`, `.agents/README.md`

- [x] 6. **补充 16 个 STUB Skill（批次 A：8 个）**

  **What to do**：
  - 基于 TEMPLATE.md（Task 5 产出），为以下 8 个 STUB Skill 补充完整 SKILL.md：
    - `ci-workflow-review`：CI workflow 审查步骤、GitHub Actions 检查项
    - `code-review`：代码审查流程、检查清单、常见问题
    - `debug-radar`：问题定位方法论、日志分析步骤
    - `docs-whisperer`：文档审核、一致性检查步骤
    - `git-commit`：提交规范、commit message 格式、预提交检查
    - `issue-gardener`：Issue 维护、标签管理、状态跟踪
    - `issue-splitter`：Issue 拆分原则、粒度标准
    - `pr-narrator`：PR 描述生成、变更摘要
  - 每个 SKILL.md 必须包含完整的 5 章节 + 至少 1 个 QA 场景示例

  **Must NOT do**：
  - 不改变 Skill 名称或目录结构
  - 不删除已有内容（如 Description）

  **Recommended Agent Profile**：
  - **Category**: `writing`
  - **Skills**: 无特殊需求
  - **Reason**: 8 个 Skill 内容独立，可在一个任务中批量处理

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2（与 Tasks 7、8、9 并行）
  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **References**：
  - `.agents/skills/TEMPLATE.md` — Skill 质量标准
  - `docs/05-ai-project-os/README.md` — AI Project OS 中的 Skill 定义参考
  - 项目现有文档和规则中相关描述

  **Acceptance Criteria**：
  - [x] 8 个 SKILL.md 全部包含 Purpose、When、Inputs、Outputs、Steps
  - [x] 每个文件大小 ≥ 1KB
  - [x] 每个包含至少 1 个 QA 场景

  **QA Scenarios**：
  ```
  Scenario: 8 个 STUB Skill 完整性检查
    Tool: Bash
    Preconditions: 无
    Steps:
      1. 对每个 SKILL.md 检查是否包含 5 个章节标记
    Expected Result: 8 个文件全部通过 5 章节检查
    Evidence: .omo/evidence/task-6-stub-batch-a-check.txt
  ```

  **Commit**: YES
  - Message: `feat(skills): complete 8 STUB skills batch A`
  - Files: 8 个 SKILL.md 文件

- [x] 7. **补充 16 个 STUB Skill（批次 B：8 个）**

  **What to do**：
  - 为以下 8 个 STUB Skill 补充完整 SKILL.md：
    - `qt-cmake-qml-debug`：Qt 项目构建、QML 调试、CMake 配置步骤
    - `release-executor`：发布流程、版本号更新、打包步骤
    - `repo-cartographer`：代码库结构分析、模块映射步骤
    - `retrospective-bot`：回顾会议、改进项跟踪步骤
    - `screen-recording`：录屏操作、FFmpeg 参数、证据采集步骤
    - `screenshot-capture`：截图操作、Playwright 截图、对比步骤
    - `security-buddy`：安全审查步骤、OWASP 检查项、密钥扫描
    - `spec-aligner`：规范对齐、一致性检查步骤
  - 与 Task 6 相同的质量标准

  **Must NOT do**：
  - 不与其他 Skill 内容重叠（避免重复维护）

  **Recommended Agent Profile**：
  - **Category**: `writing`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2（与 Tasks 6、8、9 并行）
  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **Acceptance Criteria**：
  - 同 Task 6

  **QA Scenarios**：
  - 同 Task 6（覆盖 8 个文件）

  **Commit**: YES
  - Message: `feat(skills): complete 8 STUB skills batch B`

- [x] 8. **增强 7 个 PARTIAL Skill**

  **What to do**：
  - 为以下 7 个 PARTIAL Skill 补充缺失章节（重点是 Outputs 和 Steps）：
    - `branch-cleanup`：补充 Outputs（已清理的分支列表）和 Steps 细化
    - `context-pruning`：补充 Outputs（压缩后的摘要内容示例）和 Steps 细化
    - `docs-migration`：补充 Outputs（迁移后的文件映射）和 Steps 细化
    - `issue-triage`：补充 Outputs（分类结果、标签建议）和 Steps 细化
    - `local-validation`：补充 Outputs（验证报告格式、证据路径）
    - `pr-review`：补充 Outputs（审查报告模板、Verdict 输出格式）
    - `ui-ux-pro-max`：补充 Outputs（设计产出物列表）和 Steps 细化
  - 确保每个文件 ≥ 2KB（PARTIAL 应有更多实质性内容）

  **Must NOT do**：
  - 不重写已有内容，只增量补充

  **Recommended Agent Profile**：
  - **Category**: `writing`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **References**：
  - 各个 Skill 现有的 SKILL.md — 保留已有内容
  - `.agents/skills/TEMPLATE.md` — Outputs 和 Steps 的格式规范

  **Acceptance Criteria**：
  - [x] 7 个文件全部包含完整 5 章节
  - [x] 每个文件 ≥ 2KB

  **QA Scenarios**：
  ```
  Scenario: PARTIAL Skill 增强检查
    Tool: Bash
    Preconditions: 无
    Steps:
      1. 对每个 SKILL.md 检查文件大小和章节完整性
    Expected Result: 7 个文件全部 ≥ 2KB 且包含 5 章节
    Evidence: .omo/evidence/task-8-partial-enhanced-check.txt
  ```

  **Commit**: YES（与 Task 6 合并）
  - Message: `feat(skills): enhance 7 PARTIAL skills with Outputs and Steps`

- [x] 9. **新增 7 个缺失的核心 Skill**

  **What to do**：
  - 依据 `docs/05-ai-project-os/README.md` §4 定义的 9 个核心 AI Skill，当前缺少以下 7 个：
    1. `planning`：执行计划生成、scope 定义、风险判断
    2. `coding`：代码修改规范、一致性要求、Qt/QML/C++ 专项
    3. `validation`：本地验证流程、构建/测试/smoke 执行
    4. `pr`：PR 创建流程、关联 Issue、变更范围描述
    5. `branch-lifecycle`：分支生命周期管理、合并后清理
    6. `owner-gate`：Owner Gate 触发条件、审批流程
    7. `audit`：审计回写、执行结果格式化、GitHub 回写
  - 在 `.agents/skills/` 下创建对应目录和 SKILL.md
  - 每个必须满足 Task 5 定义的质量标准

  **Must NOT do**：
  - 不与已有 Skill 职责重叠（如 branch-cleanup 与 branch-lifecycle 的边界）
  - 不替代 AGENTS.md 中的规则定义（Skill 是操作指南，非规则源）

  **Recommended Agent Profile**：
  - **Category**: `writing`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **References**：
  - `docs/05-ai-project-os/README.md` §4 — 9 个核心 Skill 定义
  - `AGENTS.md` — 现有规则定义（Skill 不重复规则，只提供操作步骤）
  - `.agents/rules/` — 各领域详细规则

  **Acceptance Criteria**：
  - [x] 7 个新目录和 SKILL.md 全部创建
  - [x] 每个 ≥ 1KB 且包含完整 5 章节
  - [x] 职责不与已有 Skill 重叠

  **QA Scenarios**：
  ```
  Scenario: 新增 Skill 检查
    Tool: Bash
    Preconditions: 无
    Steps:
      1. 检查 7 个目录是否存在于 .agents/skills/
      2. 对每个 SKILL.md 检查章节完整性
      3. 对比已有 Skill 检查职责重叠
    Expected Result: 7 个新 Skill 创建成功，无职责重叠
    Evidence: .omo/evidence/task-9-new-skills-check.txt
  ```

  **Commit**: YES
  - Message: `feat(skills): add 7 missing core skills per AI Project OS`
  - Files: 7 个新目录和 SKILL.md

- [x] 10. **Skills 索引更新 + 完整性验证**

  **What to do**：
  - 更新 `.agents/README.md` 中的 Skills 目录索引（当前 23 → 30 个）
  - 运行完整性验证脚本（或手动检查）：
    - 所有 30 个 SKILL.md 必须包含 5 章节
    - 所有文件 ≥ 1KB（新增的 7 个 ≥ 1KB，增强的 7 个 ≥ 2KB）
    - Outputs 章节必须存在（之前 0 个 Skill 有 Outputs）
  - 对未能达标的 Skill 创建补丁 Issue 或标记 TODO

  **Must NOT do**：
  - 不在此任务中修改内容（只验证和索引）

  **Recommended Agent Profile**：
  - **Category**: `unspecified-high`
  - **Skills**: 无特殊需求

  **Parallelization**：
  - **Can Run In Parallel**: NO
  - **Blocks**: F1-F4
  - **Blocked By**: Tasks 6, 7, 8, 9

  **Acceptance Criteria**：
  - [x] `.agents/README.md` 索引包含全部 30 个 Skill
  - [x] 100% 的 SKILL.md 包含 5 个章节
  - [x] 100% 的 SKILL.md 文件 ≥ 1KB
  - [x] 100% 的 SKILL.md 包含 Outputs 章节

  **QA Scenarios**：
  ```
  Scenario: Skills 完整性验证
    Tool: Bash
    Preconditions: Tasks 5-9 完成
    Steps:
      1. 遍历 .agents/skills/*/SKILL.md
      2. 对每个文件检查：文件大小、章节标记
    Expected Result: 所有 30 个通过检查
    Evidence: .omo/evidence/task-10-skills-full-audit.txt
  
  Scenario: OpenSpec 集成检查
    Tool: Bash
    Preconditions: Tasks 1-4 完成
    Steps:
      1. openspec list
      2. openspec validate
    Expected Result: 命令正常执行
    Evidence: .omo/evidence/task-10-openspec-check.txt
  ```

  **Commit**: YES
  - Message: `chore(skills): update index and verify all 30 skills`
  - Files: `.agents/README.md`

---

## Final Verification Wave

- [x] F1. **计划合规审计** — `oracle`
  逐条核对计划中的 Must Have / Must NOT Have。检查：OpenSpec 是否已安装（`openspec --version`），所有 30 个 SKILL.md 是否完整，`.agents/` 是否未被覆盖。
  输出：`Must Have [N/N] | Must NOT Have [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **质量审查** — `unspecified-high`
  抽查 10 个 SKILL.md（随机选择），逐条验证 Steps 的可操作性、Inputs 的完整性、Outputs 的可验证性。检查 AI 套话（过于泛泛的描述）。
  输出：`Sampled [N/N pass] | Quality Issues [N] | VERDICT: APPROVE/REJECT`

- [x] F3. **QA 执行** — `unspecified-high`
  从 Task 1 到 Task 10，执行所有 QA 场景。验证 OpenSpec CLI 可用、SKILL.md 完整性、`.agents/` 兼容性。证据保存到 `.omo/evidence/`。
  输出：`Scenarios [N/N pass] | Evidence [N files] | VERDICT: APPROVE/REJECT`

- [x] F4. **范围忠诚度检查** — `deep`
  逐任务检查 diff：Task 1-4 只涉及 OpenSpec 安装和 PS 策略，不破坏 `.agents/`；Task 5-10 只补充/新增 Skill，不修改其他代码。检测跨任务污染。
  输出：`Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT: APPROVE/REJECT`

---

## Commit Strategy

| 合并组 | Task | Message | 范围 |
|--------|------|---------|------|
| 1 | 1, 2 | `chore(env): fix npm execution policy for OpenSpec install` | 环境修复 |
| 2 | 3, 4 | `chore(openspec): initialize and configure OpenSpec SDD` | openspec/ + .opencode/ |
| 3 | 5 | `feat(skills): add skill quality standard and template` | TEMPLATE.md |
| 4 | 6 | `feat(skills): complete 8 STUB skills batch A` | 8 个 SKILL.md |
| 5 | 7 | `feat(skills): complete 8 STUB skills batch B` | 8 个 SKILL.md |
| 6 | 8 | `feat(skills): enhance 7 PARTIAL skills with Outputs and Steps` | 7 个 SKILL.md |
| 7 | 9 | `feat(skills): add 7 missing core skills per AI Project OS` | 7 个新 SKILL.md |
| 8 | 10 | `chore(skills): update index and verify all 30 skills` | .agents/README.md |

---

## Success Criteria

### 验证命令
```bash
cmd /c openspec --version        # 预期: v0.15.0+
cmd /c openspec list             # 预期: 空 changes 列表，无错误
openspec validate                # 预期: 通过

# Skills 完整性检查（PowerShell）
$skills = Get-ChildItem .agents/skills/*/SKILL.md
$skills | ForEach-Object {
    $c = Get-Content $_.FullName -Raw
    $pass = ($c -match "Purpose") -and ($c -match "When to use") -and ($c -match "Inputs") -and ($c -match "Outputs") -and ($c -match "Steps") -and ($_.Length -ge 1KB)
    Write-Output "$($_.Directory.Name): $(if($pass){'PASS'}else{'FAIL'})"
}
```

### 最终检查清单
- [x] OpenSpec CLI 已安装且可运行
- [x] `openspec/` 项目目录已初始化
- [x] `.agents/` 未被 OpenSpec 覆盖
- [x] 30 个 SKILL.md 全部包含完整 5 章节
- [x] 30 个 SKILL.md 全部 ≥ 1KB
- [x] 30 个 SKILL.md 全部包含 Outputs 章节
- [x] 0 个 Skill 处于 STUB 状态
- [x] `.agents/README.md` 索引包含全部 30 个 Skill
- [x] `.agents/skills/TEMPLATE.md` 作为质量标准已定义
