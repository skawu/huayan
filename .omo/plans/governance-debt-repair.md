# 治理债务修复工作计划

## TL;DR

> **核心目标**：一次性修复扫描报告 `docs/03-architecture/governance-debt-scan-2026-06-17.md` 中识别的全部 P0+P1 治理债务。
>
> **交付物**：
> - 7× P0 修复：product-strategy.md 术语、design-language.md 术语、document-boundary-rules.md 路径、core-services.md 遗留标注、component-catalog.md 术语、ADR-003 PROJECT_CONSTITUTION.md 创建、ADR-004 .ai-project-os/ 迁移
> - 6× P1 修复：断裂引用修复、AGENTS.md 红线+引用更新、.agents/README.md 引用更新、根/docs README 引用更新、release-v1 文档引用修复、.opencode/skills/ 去重
> - 7× P2 修复：延期至独立 Issue
>
> **预计工作量**：中等（16 个任务，3 个波次 + 最终验证波次）
> **并行执行**：是 — 3 个波次，每波 6-7 个并行任务
> **关键路径**：T1 → T8 → T10/T11 → F1-F4

---

## Context

### Original Request
对已完成的 8 路治理债务扫描的结果进行修复。扫描报告位于 `docs/03-architecture/governance-debt-scan-2026-06-17.md`。

### 用户决策（访谈阶段确定）
| 项目 | 决策 |
|------|------|
| ADR-004 策略 | Full Move（`git mv` 全部 50 个文件，删除旧目录，更新所有交叉引用） |
| PR 分组 | 一批一个 PR（所有 P0+P1 放入一个 PR） |
| product-strategy.md SCADA | 全部清理（文件中所有 SCADA 出现） |
| AGENTS.md 红线规则 | 更新以明确允许 `.ai-project-os/` 目录 |
| Archive 路径统一 | 指向 `docs/archive/` |
| P2 优先级 | 延期至独立 Issue |

---

## Work Objectives

### Core Objective
在一个 PR 中完成 13 项 P0+P1 治理债务修复（术语修正、断裂引用修复、ADR-003/004 根目录治理、交叉引用同步）。

### Concrete Deliverables
- 7× P0 修复文件被正确修改
- 6× P1 修复文件被正确修改
- `.ai-project-os/` 根目录创建，`docs/05-ai-project-os/` 移除
- `PROJECT_CONSTITUTION.md` 根文件创建
- `docs/03-architecture/governance-debt-scan-2026-06-17.md` 中识别的所有断裂引用均已修复

### Must Have
- P0+P1 修复必须完整，不能遗漏扫描报告中识别的任何问题
- ADR-004 迁移后 `docs/05-ai-project-os/` 不得残留文件
- AGENTS.md 红线规则更新必须与 `.ai-project-os/` 创建原子性一致
- 所有交叉引用必须在迁移后正确指向 `.ai-project-os/`

### Must NOT Have
- 不得修改任何 `.cpp`、`.h`、`.qml`、`CMakeLists.txt`、`.py` 等源码文件
- 不得重写或重组文档内容——只做最小术语替换和路径更新
- 不得处理 P2 低优先级问题（延期）
- ADR-004 迁移不改变文件内容（文件逐 byte 一致）
- 不得新增 `.ai-project` 文件（红线禁止之）

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: NO（无代码变更）
- **Automated tests**: NONE（无代码变更）
- **Framework**: N/A
- **Agent QA**: bash diff/grep 验证

### QA Policy
每个任务完成后，通过 bash diff 验证修改内容 + grep 验证断裂引用已全部修复。证据保存至 `.omo/evidence/`。

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation + 术语修复 — 同时启动, MAX PARALLEL):
├── T1: AGENTS.md 红线更新（解除 ADR-004 禁令）
├── T2: ADR-003 — 创建 PROJECT_CONSTITUTION.md
├── T3: product-strategy.md SCADA 全部清理
├── T4: design-language.md 顶部定义修复
├── T5: component-catalog.md 术语修复
├── T6: core-services.md 遗留范式标注
└── T7: business-architecture.md 措辞修复

Wave 2 (Structural + 独立引用修复 — 依赖 T1 红线更新):
├── T8: ADR-004 — git mv 50 文件 → .ai-project-os/
├── T9: document-boundary-rules.md 目录路径修复
├── T14: release-*.md 断裂引用修复
├── T15: ai-executor-rules.md 断裂引用修复
└── T16: .opencode/skills/ui-ux-pro-max 去重

Wave 3 (Post-migration — 依赖 T8 ADR-004 完成):
├── T10: ai-engineering-automation.md 断裂引用修复（文件已移至 .ai-project-os/）
├── T11: AGENTS.md 交叉引用更新
├── T12: .agents/README.md 交叉引用更新
└── T13: README.md + docs/README.md + docs/README_CN.md 交叉引用更新

Wave FINAL (ALL 完成后 — 4 路并行验证):
├── F1: 计划合规审计 (oracle)
├── F2: 质量审查 (unspecified-high)
├── F3: 实际手动 QA (unspecified-high)
└── F4: 范围忠实度检查 (deep)
```

---

## TODOs

- [ ] 1. AGENTS.md 红线规则更新

  **What to do**:
  - 修改第 53 行 `不得新增 ".ai-project" 等第二入口文件` → 明确区分 `.ai-project` 文件（禁止）和 `.ai-project-os/` 目录（ADR-004 指定的合法目录）
  - 例如: `不得新增 ".ai-project" 第二入口文件或混淆目录；".ai-project-os/" 是 ADR-004 指定的 AI Project OS 根目录，不受此限。`

  **Must NOT do**:
  - 不得修改 AGENTS.md 中除第 53 行外的其他内容
  - 不得减少行宽（保持与原行号一致）

  **Recommended Agent Profile**:
  - **File**: `AGENTS.md`
  - **Skills**: none needed (simple text edit)
  - **Parallelization**: Wave 1, can start immediately
  - **Blocks**: T8 (必须先在红线允许后创建 .ai-project-os/)

  **References**:
  - `docs/03-architecture/governance-debt-scan-2026-06-17.md` — 扫描报告中 ADR-004 部分（第 16-24 行）
  - `AGENTS.md:53` — 当前红线规则文本

  **QA Scenarios**:
  ```
  Scenario: 红线规则已更新
    Tool: Bash (grep)
    Steps:
      1. grep "不得新增.*ai-project" AGENTS.md
      2. 检查输出是否包含"第二入口文件"且同时允许 .ai-project-os/
    Expected Result: grep 输出显示更新后的规则，不再一刀切禁止
    Evidence: .omo/evidence/task-1-redline.txt
  ```

- [ ] 2. ADR-003 — 创建根目录 PROJECT_CONSTITUTION.md

  **What to do**:
  - 从 `docs/00-project/project-constitution.md` 或 `docs/archive/project-brain/project-constitution.md` 中选择 canonical 版本
  - 复制或提升到根目录 `PROJECT_CONSTITUTION.md`
  - 确保内容与 AGENTS.md 第 10 行的项目定义一致（模型驱动工业应用平台）
  - 不保留 SCADA 作为项目顶层定义

  **Must NOT do**:
  - 不要重写内容——只选择权威版本并提升/合并
  - 不要创建全新的宪法文件

  **Recommended Agent Profile**:
  - **File(s)**: `PROJECT_CONSTITUTION.md`
  - **Skills**: none needed
  - **Parallelization**: Wave 1, independent
  - **Blocks**: None

  **References**:
  - `AGENTS.md:10` — 项目定义
  - `docs/00-project/project-constitution.md` — 候选源文件
  - `docs/archive/project-brain/project-constitution.md` — 候选源文件

  **QA Scenarios**:
  ```
  Scenario: 根目录宪法文件创建
    Tool: Bash (file check + grep)
    Steps:
      1. test -f PROJECT_CONSTITUTION.md
      2. grep "模型驱动工业应用平台" PROJECT_CONSTITUTION.md
      3. 检查是否包含 SCADA 作为顶层定义（如果有则 FAIL）
    Expected Result: 文件存在，引用"模型驱动工业应用平台"，不引用 SCADA 作为顶层定义
    Evidence: .omo/evidence/task-2-constitution-check.txt
  ```

- [ ] 3. product-strategy.md SCADA 术语全部清理

  **What to do**:
  - 扫描 `docs/01-product/product-strategy.md` 中所有 SCADA 出现
  - 根据上下文分类修复：
    - 定义性语句（第 5 行）："开源 SCADA 基础框架" → "模型驱动工业应用平台的基础框架"
    - 演进路径（第 25 行）："从'单应用 SCADA'" → 保留或调整为 "从'单应用工业监控'"
    - 边界声明（第 130 行）："完整现场 SCADA" → 保留（此处 SCADA 指传统 SCADA 系统，准确描述不做的范围）
    - 演进路径（第 148 行）："HMI/SCADA 基础框架" → 统一调整为平台术语
    - 其他文件中所有 SCADA/HMI 作为 Huayan 顶层定义的用法
  - 确保第 7 行已有的正确定义（"模型驱动的分布式工业应用平台"）不被修改

  **Must NOT do**:
  - 不重写段落——只做术语替换
  - 不改传统 SCADA 作为行业对比的上下文（如"不包装成完整现场 SCADA"）

  **Recommended Agent Profile**:
  - **File**: `docs/01-product/product-strategy.md`
  - **Skills**: none
  - **Parallelization**: Wave 1, independent

  **References**:
  - `AGENTS.md:10` — "模型驱动工业应用平台"
  - `docs/03-architecture/governance-debt-scan-2026-06-17.md` — SCADA 模式 6 的详细行号

  **QA Scenarios**:
  ```
  Scenario: SCADA 已从定义中清除
    Tool: Bash (grep -n)
    Steps:
      1. grep -ni "scada" docs/01-product/product-strategy.md
      2. 分类检查：定义位置的 SCADA 应已替换，行业对比的 SCADA 可保留
    Expected Result: 文件第 5 行不再有"SCADA"作为定义，第 25/148 行已更新
    Evidence: .omo/evidence/task-3-scada-cleanup.txt
  ```

- [ ] 4. design-language.md 顶层定义修复

  **What to do**:
  - 修改第 7 行："Qt 风格的现代工业 HMI/SCADA 设计系统" → "Qt 风格的现代工业应用交互设计系统" 或类似
  - 若文件中其他位置也以 HMI/SCADA 作为顶层描述，一并修改

  **Must NOT do**:
  - 不改动设计语言的具体视觉描述（颜色、排版、组件规则等）

  **Recommended Agent Profile**:
  - **File**: `docs/01-product/design-language.md`
  - **Parallelization**: Wave 1, independent

  **QA Scenarios**:
  ```
  Scenario: 顶层定义已修复
    Tool: Bash (grep)
    Steps:
      1. grep -n "HMI\|SCADA" docs/01-product/design-language.md
      2. 检查第 7 行已替换
    Expected Result: 第 7 行不再以 HMI/SCADA 作为顶层定义
    Evidence: .omo/evidence/task-4-design-language.txt
  ```

- [ ] 5. component-catalog.md 术语修复

  **What to do**:
  - 修改第 9 行："Provide a stable inventory for future commercial SCADA page work." → "Provide a stable inventory for future commercial platform page work."
  - 检查文件中其他 SCADA 出现

  **Must Not do**:
  - 不修改组件目录的技术描述

  **Recommended Agent Profile**:
  - **File**: `docs/03-architecture/component-catalog.md`
  - **Parallelization**: Wave 1, independent

  **QA Scenarios**:
  ```
  Scenario: SCADA 术语已修复
    Tool: Bash (grep)
    Steps:
      1. grep -n "SCADA\|scada" docs/03-architecture/component-catalog.md
    Expected Result: 无 SCADA 遗留引用
    Evidence: .omo/evidence/task-5-component-catalog.txt
  ```

- [ ] 6. core-services.md 遗留范式标注

  **What to do**:
  - 在 `docs/03-architecture/core-services.md` 文件顶部添加标题注释
  - 注释内容：声明本文件属于遗留范式时期，`shared/core/services/` 是历史混合目录
  - 指向 `backend-service-catalog.md` 获得修正后的服务架构
  - 不修改文件原有内容

  **Must Not do**:
  - 不要重写或修改 core-services.md 中任何现有文字
  - 只添加注释标注

  **Recommended Agent Profile**:
  - **File**: `docs/03-architecture/core-services.md`
  - **Parallelization**: Wave 1, independent

  **References**:
  - `docs/03-architecture/backend-service-catalog.md` — 修正后的服务架构

  **QA Scenarios**:
  ```
  Scenario: 遗留标注已添加
    Tool: Bash (read)
    Steps:
      1. head -20 docs/03-architecture/core-services.md
      2. 验证顶部有"遗留范式"或"superseded"标注
    Expected Result: 文件顶部有标注指向 backend-service-catalog.md
    Evidence: .omo/evidence/task-6-core-services.txt
  ```

- [ ] 7. business-architecture.md 措辞修复

  **What to do**:
  - 第 35 行：`Designer should eventually support backend configuration and application deployment` 改为 `Designer should eventually support backend service configuration through controlled channels and application deployment`
  - 检查 EN 和 CN 版本（`business-architecture_EN.md`）

  **Must Not do**:
  - 不改动业务流程或架构描述

  **Recommended Agent Profile**:
  - **Files**: `docs/01-product/business-architecture.md`, `docs/01-product/business-architecture_EN.md`
  - **Parallelization**: Wave 1, independent

  **QA Scenarios**:
  ```
  Scenario: 措辞已调整
    Tool: Bash (grep)
    Steps:
      1. grep -n "Designer.*backend" docs/01-product/business-architecture.md
    Expected Result: 对应的行已包含"controlled channels"
    Evidence: .omo/evidence/task-7-business-arch.txt
  ```

- [ ] 8. ADR-004 — git mv 全部 50 文件至 .ai-project-os/ 根目录（以 git mv 实际结果数为准）

  **What to do**:
  - `mkdir -p .ai-project-os/`
  - `git mv docs/05-ai-project-os/* .ai-project-os/`
  - 使用 `git mv` 确保提交历史保留
  - 处理子目录：`docs/05-ai-project-os/skills/*` → `.ai-project-os/skills/`，`docs/05-ai-project-os/worker-profiles/*` → `.ai-project-os/worker-profiles/`
  - 迁移后删除空目录 `docs/05-ai-project-os/`（如果 git mv 未自动清理）
  - 检查没有遗漏文件

  **Must Not do**:
  - 不修改迁移中任何一个文件的内容
  - 不使用 `cp` + `git rm` 替代 `git mv`（保留历史）

  **Recommended Agent Profile**:
  - **Skills**: `git-master`（git mv 操作）
  - **Parallelization**: Wave 2（依赖 T1 AGENTS.md 红线更新）
  - **Blocks**: T10, T11, T12, T13

  **References**:
  - `docs/03-architecture/governance-debt-scan-2026-06-17.md` — ADR-004 部分列出全部 50 个文件
  - AGENTS.md 第 4, 22-23, 35-37, 45-47, 66-70, 89 行 — 需要后续更新的引用

  **QA Scenarios**:
  ```
  Scenario: 所有文件已迁移
    Tool: Bash
    Steps:
      1. test -d .ai-project-os/ && echo "PASS" || echo "FAIL"
      2. find .ai-project-os/ -type f | wc -l  # 应与原 docs/05-ai-project-os/ 文件数一致（50）
      3. test -f docs/05-ai-project-os/ai-project-os-core.md && echo "FAIL (file still in old path)" || echo "PASS"
    Expected Result: .ai-project-os/ 存在，50 个文件在正确位置，原目录无残留
    Evidence: .omo/evidence/task-8-file-count.txt
  ```

- [ ] 9. document-boundary-rules.md 目录路径修复

  **What to do**:
  - 逐行修复 5 处断裂目录引用：
    - 第 54 行：`docs/user/` → `docs/archive/user/`（用户文档已归档）
    - 第 105 行：`docs/product/` → `docs/01-product/`
    - 第 127 行：`docs/design/` → `docs/06-design/`
    - 第 147 行：`docs/project-brain/` → `docs/00-project/` + `docs/archive/project-brain/`
    - 第 165 行：`docs/epics/` → `docs/archive/epics/`
  - 同时修复该文档其他可能存在的旧路径引用

  **Must Not do**:
  - 不重写整个文档的目录结构描述
  - 只在现有路径基础上替换为目标路径

  **Recommended Agent Profile**:
  - **File**: `docs/04-development/document-boundary-rules.md`
  - **Parallelization**: Wave 2, independent

  **QA Scenarios**:
  ```
  Scenario: 所有 5 处断裂路径已修复
    Tool: Bash (grep + test)
    Steps:
      1. grep -oP 'docs/[a-zA-Z0-9_/-]+' docs/04-development/document-boundary-rules.md | sort -u > /tmp/paths_after.txt
      2. 逐一检查每个路径在仓库中是否存在
    Expected Result: 没有指向已删除目录的路径引用
    Evidence: .omo/evidence/task-9-paths-fixed.txt
  ```

- [ ] 10. ai-engineering-automation.md 断裂引用修复

  **What to do**:
  - 文件已迁移到 `.ai-project-os/ai-engineering-automation.md`（由 T8 ADR-004 完成）
  - 第 13 行：`docs/project-brain/current-state.md` → `docs/00-project/current-state.md`（或其他合适入口）
  - 检查该文件其他可能引用旧路径的位置

  **Must Not do**:
  - 不改动文件中的非引用内容

  **Recommended Agent Profile**:
  - **File**: `.ai-project-os/ai-engineering-automation.md`
  - **Parallelization**: Wave 3（依赖 T8 ADR-004 迁移完成）
  - **Blocked By**: T8

  **QA Scenarios**:
  ```
  Scenario: 断裂引用已修复
    Tool: Bash (grep)
    Steps:
      1. grep "project-brain" .ai-project-os/ai-engineering-automation.md
    Expected Result: 无 project-brain 引用
    Evidence: .omo/evidence/task-10-ai-eng-automation.txt
  ```

- [ ] 11. AGENTS.md 交叉引用更新

  **What to do**:
  - 更新所有 `docs/05-ai-project-os/` 引用为 `.ai-project-os/`：
    - 第 4 行：属性行（下沉到 `.ai-project-os/`）
    - 第 22-23 行：规则入口（`.ai-project-os/README.md`）
    - 第 35-37 行：必读顺序步骤 5-8
    - 第 45-47 行：可选读取
    - 第 66-70 行：详细制度入口
    - 第 89 行：AI 本地工具入口

  **Must Not do**:
  - 不该动 AGENTS.md 的结构或红线规则（T1 separate）
  - 不改第 10 行的项目定义

  **Recommended Agent Profile**:
  - **File**: `AGENTS.md`
  - **Parallelization**: Wave 3（依赖 T8 ADR-004 迁移完成）
  - **Blocked By**: T8

  **QA Scenarios**:
  ```
  Scenario: 全部交叉引用已更新
    Tool: Bash (grep)
    Steps:
      1. grep -n "docs/05-ai-project-os" AGENTS.md
      2. grep -n ".ai-project-os" AGENTS.md
    Expected Result: 无 "docs/05-ai-project-os" 残留，" .ai-project-os" 存在
    Evidence: .omo/evidence/task-11-agents-refs.txt
  ```

- [ ] 12. .agents/README.md 交叉引用更新

  **What to do**:
  - 找到 `.agents/README.md` 中全部约 6 处 `docs/05-ai-project-os/` 引用
  - 更新为 `.ai-project-os/`
  - 注意路径关系：`.agents/` 与 `.ai-project-os/` 在同一个根目录下，所以 `docs/` 前缀需要改为 `../`

  **Must Not do**:
  - 不改动文件的其他内容

  **Recommended Agent Profile**:
  - **File**: `.agents/README.md`
  - **Parallelization**: Wave 3（依赖 T8）

  **QA Scenarios**:
  ```
  Scenario: 全部引用已更新
    Tool: Bash (grep)
    Steps:
      1. grep -n "docs/05-ai-project-os" .agents/README.md
    Expected Result: 无 "docs/05-ai-project-os" 残留
    Evidence: .omo/evidence/task-12-agents-readme.txt
  ```

- [ ] 13. README.md + docs/README.md + docs/README_CN.md 交叉引用更新

  **What to do**:
  - 更新根目录 `README.md` 中所有 `05-ai-project-os/` 引用为 `.ai-project-os/`
  - 更新 `docs/README.md` 和 `docs/README_CN.md` 中所有 `05-ai-project-os/` 引用（注意：这些从 docs/ 中引用，相对路径为 `../.ai-project-os/` 或 `.ai-project-os/`）
  - 检查是否还需要更新 `docs/README_EN.md`

  **Must Not do**:
  - 不改动 README 的内容结构

  **Recommended Agent Profile**:
  - **Files**: `README.md`, `docs/README.md`, `docs/README_CN.md`
  - **Parallelization**: Wave 3（依赖 T8）

  **QA Scenarios**:
  ```
  Scenario: 全部引用已更新
    Tool: Bash (grep)
    Steps:
      1. grep -n "05-ai-project-os" docs/README.md docs/README_CN.md README.md 2>/dev/null
    Expected Result: 无 "05-ai-project-os" 残留
    Evidence: .omo/evidence/task-13-readme-refs.txt
  ```

- [ ] 14. release-*.md 断裂引用修复

  **What to do**:
  - 修改以下文件中 `docs/user/sample-projects-v1.md` → `docs/archive/user/sample-projects-v1.md`：
    - `docs/07-release/release-gates-v1.md:33,36-37`
    - `docs/07-release/release-assets-v1.md:9,12,19-20`
    - `docs/07-release/v1.0-owner-gate-release-decision.md:49-50`
  - 同理修改 `docs/user/quick-start-from-package-v1.md`

  > ⚠️ `docs/archive/user/` 目录可能尚不存在，需要在执行前 `mkdir -p docs/archive/user/` 以确保引用有效

  **Must Not do**:
  - 不改动文件中的非路径内容
  - 知道这些文件是 Legacy，但仍需要可导航的引用

  **Recommended Agent Profile**:
  - **Files**: `docs/07-release/release-gates-v1.md`, `docs/07-release/release-assets-v1.md`, `docs/07-release/v1.0-owner-gate-release-decision.md`
  - **Parallelization**: Wave 2, independent

  **QA Scenarios**:
  ```
  Scenario: 断裂引用已修复
    Tool: Bash (grep + test)
    Steps:
      1. grep "docs/user/" docs/07-release/release-gates-v1.md docs/07-release/release-assets-v1.md docs/07-release/v1.0-owner-gate-release-decision.md
    Expected Result: 无 "docs/user/" 引用；只有 "docs/archive/user/"
    Evidence: .omo/evidence/task-14-release-refs.txt
  ```

- [ ] 15. ai-executor-rules.md 断裂引用修复

  **What to do**:
  - 第 73 行：删除或更新对 `docs/developer/executor-workflow-standard.md` 的引用
  - 由于 `docs/developer/` 已被删除且未在 `docs/archive/` 中找到对应的 `executor-workflow-standard.md`，该引用已无有效目标
  - 选项 A：删除该引用行
  - 选项 B：替换为对 `docs/04-development/` 中合适文件的引用

  **Must Not do**:
  - 不改动整份文件——该文件本身在 `docs/archive/` 下，是历史归档内容

  **Recommended Agent Profile**:
  - **File**: `docs/archive/ai-executor-rules.md`
  - **Parallelization**: Wave 2, independent

  **QA Scenarios**:
  ```
  Scenario: 断裂引用已移除
    Tool: Bash (grep)
    Steps:
      1. grep "executor-workflow-standard" docs/archive/ai-executor-rules.md
    Expected Result: 无匹配
    Evidence: .omo/evidence/task-15-executor-rules.txt
  ```

- [ ] 16. .opencode/skills/ui-ux-pro-max 去重

  **What to do**:
  - 确认 `.agents/skills/ui-ux-pro-max` 已存在（即主技能完整）
  - 删除 `.opencode/skills/ui-ux-pro-max`（SKILL.md 文件）
  - 检查 `.opencode/skills/` 中其他 OpenSpec 技能是否需要同步到 `.agents/skills/`——不需要，这些是 OpenCode 集成技能

  **Must Not do**:
  - 不删除 `.opencode/skills/` 中的 OpenSpec 技能（codegraph、openspec-* 等有独立的 OpenCode 集成用途）
  - 不删除 `.agents/skills/ui-ux-pro-max`（主技能目录保留）

  **Recommended Agent Profile**:
  - **Files**: `.opencode/skills/ui-ux-pro-max/SKILL.md`
  - **Parallelization**: Wave 2, independent

  **QA Scenarios**:
  ```
  Scenario: 重复已移除
    Tool: Bash (file check)
    Steps:
      1. ls .opencode/skills/ui-ux-pro-max/SKILL.md 2>/dev/null && echo "FAIL (still exists)" || echo "PASS (removed)"
      2. ls .agents/skills/ui-ux-pro-max/SKILL.md 2>/dev/null && echo "PASS (main skill intact)" || echo "FAIL (main skill missing)"
    Expected Result: .opencode/ 下已删除，.agents/ 下仍然存在
    Evidence: .omo/evidence/task-16-dedup.txt
  ```

---

## Final Verification Wave

> 4 路并行验证。全部通过后，呈现合并结果，等待用户显式确认后完成。

- [ ] F1. **Plan Compliance Audit** — `oracle`
  读取计划并与扫描报告交叉核对。对于每个"Must Have"：通过文件读取、grep 确认验证实现。对于每个"Must NOT Have"：搜索代码库中的禁止模式。
  检查证据文件存在于 `.omo/evidence/`。
  输出：`Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-high`
  运行构建检查（如果可用）+ 查看所有变更文件的 diff。检查：grep 意外变更、过度替换、语义变更。
  输出：`Files [N clean/N issues] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high`
  从干净状态开始。执行每个任务的 QA 场景——跟踪精确步骤，捕获证据。测试交叉任务集成（T1+T8+T11 连续工作）。
  保存到 `.omo/evidence/final-qa/`。
  输出：`Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  对于每个任务：读取"What to do"，读取实际 diff（git diff）。验证 1:1——所有规定内容已构建（未遗漏），且未超出规定内容（无范围蔓延）。检查"Must NOT do"合规性。标记意外变更。
  输出：`Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

- **单一 commit**: `governance(docs): fix P0+P1 debt — terminology, refs, ADR-003/004`

## Success Criteria

### Verification Commands
```bash
# ADR-004 完成性验证
test -d .ai-project-os/ && echo "PASS" || echo "FAIL"
find .ai-project-os/ -type f | wc -l
test -d docs/05-ai-project-os/ && echo "FAIL (old dir still exists)" || echo "PASS (old dir removed)"

# AGENTS.md 红线验证
grep -c "不得新增.*ai-project" AGENTS.md   # 应更新为允许 .ai-project-os/

# 断裂引用验证
grep -rn "docs/project-brain/" docs/ --include="*.md" | grep -v archive | wc -l   # 0 = clean

# 断裂引用验证（在最新文档中无 project-brain 遗留引用）
grep -rn "docs/developer/" docs/ --include="*.md" | grep -v archive | wc -l   # 0 = clean

# 编码检查（确保无编码回归）
python tools/ai-governance/check_text_encoding.py
```

### Final Checklist
- [ ] `.ai-project-os/` 已创建，`docs/05-ai-project-os/` 已删除
- [ ] `PROJECT_CONSTITUTION.md` 已存在根目录
- [ ] AGENTS.md 红线已更新允许 `.ai-project-os/`
- [ ] product-strategy.md 无 SCADA 作为项目定义
- [ ] design-language.md 无 HMI/SCADA 顶层定义
- [ ] document-boundary-rules.md 所有 5 个目录路径正确
- [ ] core-services.md 已添加遗留范式注释
- [ ] 所有交叉引用从 `docs/05-ai-project-os/` 更新到 `.ai-project-os/`
- [ ] .opencode/skills/ 无重复技能
- [ ] 断裂引用全部修复
