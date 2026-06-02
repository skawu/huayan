# 文档体系全面修正方案

## TL;DR

> **Quick Summary**: 基于全面文档审计结果，对 Huayan 项目 docs/ 目录下的全部文档进行 5 类修正：编码修复、死链删除、Frontmatter 补齐、17 份英文翻译创建、索引验证。
>
> **Deliverables**:
> - 18 个 UTF-8 编码损坏文件修复
> - 9 个文件中的死链引用删除
> - 2 个文件补充 Last updated 字段
> - 17 份 `_EN.md` 英文翻译文件创建（另有 2 个已存在 EN 文件需验证，2 个源文件不存在、2 个源文件已是英文，已从范围中移除）
> - README 索引验证
>
> **Estimated Effort**: XL
> **Parallel Execution**: YES — 4 waves
> **Critical Path**: EN 翻译 (Wave 2) 是最大工作量的并行波次

---

## Context

### Audit Findings

| 类别 | 数量 | 严重度 |
|------|------|--------|
| UTF-8 编码损坏 | 18 文件 | **Critical** — 文件不可正常读取 |
| 死链引用 | 9 文件 × 1 个不存在目标 | **High** — 导航断链 |
| 缺少 Last updated | 2 文件 | **Low** — 元数据不完整 |
| 缺少 EN 配对 | 17 组 CN→EN（2 验证已有、2 源文件不存在、2 已是英文） | **Medium** — 国际受众不可用 |
| README 引用 | 51/54 有效 | **Info** — 需维护 |

### User Decisions
- **死链处理**: 删除引用（不创建目标文档）
- **英文版本**: 全量 CN 源文件需要 EN 翻译（实际 17 份创建 + 2 份验证已有：2 个源文件不存在、2 个已是英文，已排除）
- **修复优先级**: 全部同等重要

### Frontmatter Schema (from governance standard)

```markdown
> Status: canonical / active / draft / archived / superseded
> Language: CN / EN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: <paired CN/EN document path>
> Issue: #<number> (如适用)
```

### Encoding Fix Source Verification
- 17/18 文件: `git checkout HEAD -- path` 可恢复（HEAD 版本干净）
- 1/18 文件 (`documentation-inventory_CN.md`): `git checkout f3844ad -- path` 可恢复

### Metis Guardrails Applied
- 编码修复仅使用 git 检回，不做手动字节编辑
- 不做文档内容改写或重构
- 不做目录结构调整
- 不做编码检查以外的工具性增强

---

## Work Objectives

### Core Objective
全面修正 docs/ 目录文档体系的 5 类合规问题，确保编码正确、引用有效、元数据完整、中英文配对齐全。

### Must Have
- [ ] 18 个编码损坏文件通过 `check_text_encoding.py` 验证
- [ ] 9 个文件中的 `documentation-migration-plan.md` 引用全部删除
- [ ] 2 个文件补充 Last updated 字段
- [ ] 17 个 `_CN.md`/`_EN.md` 文件创建对应的 `_EN.md` 文件
- [ ] 所有 EN 文件通过 Markdown 渲染验证

### Must NOT Have
- [ ] 不修改文档业务内容（仅格式/引用/元数据）
- [ ] 不调整 docs/ 目录结构
- [ ] 不创建 `documentation-migration-plan.md` 目标文档
- [ ] 不引入新的编码工具或脚本（修复仅使用 git）

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — 所有验证由 Agent 执行。

### Test Decision
- **Infrastructure exists**: YES (encoding checker, git, grep)
- **Automated tests**: None needed (纯文档修正无业务测试)
- **Verification tools**:
  - 编码: `python tools/ai-governance/check_text_encoding.py`
  - 死链: `grep -r "documentation-migration-plan" docs/`
  - Frontmatter: `head -20 | grep "Last updated"`
  - EN 文件: `file --mime-encoding` + 渲染检查
  - 范围: `git diff --name-only`

---

## Execution Strategy

### Parallel Waves

```
Wave 1 (Foundation — parallel):
├── Task 1: 编码修复 — 18 个 UTF-8 损坏文件 git 检回
├── Task 2: 死链删除 — 从 9 个文件中移除 documentation-migration-plan.md 引用
└── Task 3: Frontmatter 补齐 — 2 个文件补充 Last updated 字段

Wave 2 (EN Translations — MAX PARALLEL, 6 sub-tasks):
├── Task 4: 顶层目录 EN 翻译 — docs/ 根 + 00-project (6 对)
├── Task 5: 01-product EN 翻译 — product 目录 (2 对)
├── Task 6: 02-roadmap + 04-development EN 翻译 (4 对)
├── Task 7: 03-architecture EN 翻译 (2 对)
├── Task 8: 05-ai-project-os EN 翻译 (3 对)
└── Task 9: 06-design + 07-release EN 翻译 (2 对)

Wave 3 (Verification — parallel):
├── Task 10: 编码验证 — check_text_encoding.py 全量扫描
├── Task 11: 死链验证 — grep 确认零残留
├── Task 12: Frontmatter 验证 — 抽查 10 文件确认格式一致
└── Task 13: EN 文件验证 — 渲染 + 编码检查

Wave FINAL (Review — parallel):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Scope fidelity + evidence review (deep)
├── Task F3: QA scenario execution (unspecified-high)
└── Task F4: Git diff review + commit strategy (git-master)
```

---

## TODOs

> **FORMAT**: Task labels use bare numbers (1., 2., 3.). Final Wave uses F1., F2., etc.
> **Agent Profile** required per task with category + skills. QA scenarios mandatory for ALL tasks.

- [x] 1. **编码修复 — 18 个 UTF-8 损坏文件**

  **What to do**:
  - 17 个文件: `git checkout HEAD -- <path>` 恢复每个文件
    - `docs/01-product/industry-plans/` 下 14 个 `*_CN.md` 文件
    - `docs/03-architecture/page-schema.md`
    - `docs/03-architecture/project-schema.md`
    - `docs/00-project/documentation-information-architecture_CN.md`
  - 1 个文件: `git checkout f3844ad -- docs/00-project/documentation-inventory_CN.md`
  - 验证每个文件 `file --mime-encoding` 回 UTF-8
  - 执行 `python tools/ai-governance/check_text_encoding.py` 确认通过

  **Must NOT do**:
  - 不手动编辑文件内容
  - 不修改文件业务文本

  **Recommended Agent Profile**:
  - Category: `quick`
  - Skills: `[]`

  **Parallelization**: YES | Wave 1 (with Tasks 2, 3) | Blocks: 10 | Blocked By: None

  **References**:
  - `docs/00-project/documentation-information-architecture_CN.md` — 编码损坏文件
  - `docs/03-architecture/page-schema.md` — 编码损坏文件
  - `docs/01-product/industry-plans/*_CN.md` — 14 个编码损坏行业文档
  - `tools/ai-governance/check_text_encoding.py` — 编码验证脚本

  **Acceptance Criteria**:
  - [ ] 18 个文件全部 `file --mime-encoding` 返回 `UTF-8`
  - [ ] `python tools/ai-governance/check_text_encoding.py` 退出码 0
  - [ ] `git diff --name-only` 仅列出预期修复文件

  **QA Scenarios**:
  ```
  Scenario: 验证编码修复
    Tool: Bash
    Steps:
      1. 对每个修复文件: file --mime-encoding <path>
      2. 运行 python tools/ai-governance/check_text_encoding.py
    Expected Result: 所有文件返回 UTF-8, 编码检查退出码 0
    Evidence: .omo/evidence/docfix-1-encoding-check.txt

  Scenario: 无预期外修改
    Tool: Bash
    Steps:
      1. git diff --name-only
      2. grep 确认仅包含预期路径
    Expected Result: 无额外修改
    Evidence: .omo/evidence/docfix-1-diff.txt
  ```

  **Evidence to Capture**:
  - [ ] 编码检查日志
  - [ ] git diff 文件列表

  **Commit**: YES (groups with 2, 3)
  - Message: `fix(docs): 修复 18 个 UTF-8 编码损坏文件 + 删除 9 处死链 + 补齐 2 个 frontmatter`
  - Files: docs/ path

- [x] 2. **死链删除 — 从 9 个文件中移除 documentation-migration-plan.md 引用**

  **What to do**:
  - 在以下 9 个文件中查找 `documentation-migration-plan.md` 引用并移除：
    1. `docs/README.md`
    2. `docs/README_CN.md`
    3. `docs/00-project/README.md`
    4. `docs/00-project/README_CN.md`
    5. `docs/00-project/documentation-target-tree.md`
    6. `docs/00-project/documentation-inventory_EN.md`
    7. `docs/00-project/documentation-inventory_CN.md`
    8. `docs/00-project/documentation-index.md`
    9. `docs/00-project/documentation-governance-standard.md`
  - 移除方式：删除行或替换为文字说明（取决于上下文）
  - 移除后 grep 确认零残留

  **Must NOT do**:
  - 不创建 `documentation-migration-plan.md` 目标文件
  - 不删除整段文字（仅移除特定引用）

  **Recommended Agent Profile**:
  - Category: `quick`
  - Skills: `[]`

  **Parallelization**: YES | Wave 1 (with Tasks 1, 3) | Blocks: 11 | Blocked By: None

  **References**:
  - `docs/README.md` — 死链在第 58 行
  - `docs/00-project/README.md` — 死链在第 32 行
  - `docs/00-project/documentation-target-tree.md` — 死链在第 81 行
  - 其余 6 个文件均含该引用

  **Acceptance Criteria**:
  - [ ] `grep -r "documentation-migration-plan" docs/` 无匹配
  - [ ] 9 个文件均已修改

  **QA Scenarios**:
  ```
  Scenario: 验证死链全部清理
    Tool: Bash
    Steps:
      1. grep -r "documentation-migration-plan" docs/ | Measure-Object -Line
    Expected Result: 0 匹配
    Evidence: .omo/evidence/docfix-2-deadlink-clean.txt
  ```

  **Commit**: YES (groups with 1, 3)

- [x] 3. **Frontmatter 补齐 — 2 个文件补充 Last updated 字段**

  **What to do**:
  - 检查以下 2 个文件是否已有 blockquote 风格的 frontmatter：
    - `docs/04-development/developer-quickstart.md`
    - `docs/02-roadmap/v1.0.0.0-roadmap.md`
  - 如果已有 Status/Language 等字段，追加 `> Last updated: 2026-05-30`
  - 如果没有 frontmatter，按 schema 添加完整块

  **Must NOT do**:
  - 不修改日期格式（使用 YYYY-MM-DD）
  - 不修改其他已有字段

  **Recommended Agent Profile**:
  - Category: `quick`
  - Skills: `[]`

  **Parallelization**: YES | Wave 1 (with Tasks 1, 2) | Blocks: 12 | Blocked By: None

  **References**:
  - `docs/00-project/documentation-governance-standard.md:74-82` — Frontmatter schema 定义
  - `docs/00-project/README.md` — Frontmatter 参考示例

  **Acceptance Criteria**:
  - [ ] 2 个文件均包含 `> Last updated: 20...` 行
  - [ ] 日期格式为 YYYY-MM-DD

  **QA Scenarios**:
  ```
  Scenario: 验证 Last updated 字段存在
    Tool: Bash
    Steps:
      1. head -20 docs/04-development/developer-quickstart.md | Select-String "Last updated"
      2. head -20 docs/02-roadmap/v1.0.0.0-roadmap.md | Select-String "Last updated"
    Expected Result: 两个文件均匹配
    Evidence: .omo/evidence/docfix-3-frontmatter.txt
  ```

  **Commit**: YES (groups with 1, 2)

- [x] 4. **EN 翻译 — docs/ 根目录 + 00-project 目录 (6 对，2 对验证已有 EN)**

  **What to do**:
  - 以下 4 个源文件需翻译并创建新 `_EN.md`：
    1. `docs/README_CN.md` → 创建 `docs/README_EN.md`
    2. `docs/00-project/README_CN.md` → 创建 `_EN.md`
    3. `docs/00-project/documentation-governance-standard.md` → 创建 `_EN.md`（源文件无 `_CN.md` 后缀）
    4. `docs/00-project/chinese-first-policy.md` → 创建 `_EN.md`（源文件无 `_CN.md` 后缀）
  - 以下 2 个 `_EN.md` 已存在，仅验证 frontmatter 完整：
    5. `docs/00-project/documentation-information-architecture_EN.md` — 验证
    6. `docs/00-project/documentation-inventory_EN.md` — 验证
  - 翻译 CN 内容为英文
  - 添加标准 frontmatter (Status: scoped-reference / Language: EN / Last updated / Pair)
  - 保持 Markdown 结构、列表、代码块完整

  **Must NOT do**: 不修改原始 _CN.md 文件 | 不重写目录结构

  **Recommended Agent Profile**: Category: `writing` | Skills: `[]`

  **Parallelization**: YES | Wave 2 (with 5, 6, 7, 8, 9) | Blocked By: None

  **Acceptance Criteria**:
  - [ ] 4 个新建 `_EN.md` 文件已创建
  - [ ] 2 个已有 `_EN.md` 文件 frontmatter 完整
  - [ ] 每个文件有完整 frontmatter
  - [ ] CN 源文件未修改
  - [ ] 内容为英文，结构完整

  **QA Scenarios**:
  ```
  Scenario: 新建 EN 文件存在性检查
    Tool: Bash
    Steps:
      1. Test-Path docs/README_EN.md
      2. Test-Path docs/00-project/README_EN.md
      3. Test-Path docs/00-project/documentation-governance-standard_EN.md
      4. Test-Path docs/00-project/chinese-first-policy_EN.md
    Expected Result: 4 个新建文件全部存在
    Evidence: .omo/evidence/docfix-4-en-exist.txt

  Scenario: 已有 EN 文件 frontmatter 验证
    Tool: Bash
    Steps:
      1. head -10 docs/00-project/documentation-information-architecture_EN.md | Select-String "Status:|Language:|Last updated:|Pair:"
      2. head -10 docs/00-project/documentation-inventory_EN.md | Select-String "Status:|Language:|Last updated:|Pair:"
    Expected Result: 各含有 Status/Language/Last updated/Pair 字段
    Evidence: .omo/evidence/docfix-4-en-verify.txt
  ```

  **Evidence to Capture**:
  - [ ] 4 个新建 EN 文件存在
  - [ ] 2 个已有 EN 文件 frontmatter 验证
  - [ ] Frontmatter 格式检查

  **Commit**: YES (groups with 5, 6, 7, 8, 9) | Message: `docs(i18n): add EN translations`

- [x] 5. **EN 翻译 — 01-product 目录 (2 对)**

  **What to do**: 基于以下 2 个 CN 源文件创建对应的 `_EN.md`：
  - `docs/01-product/product-definition.md` → `docs/01-product/product-definition_EN.md`（源文件无 `_CN.md` 后缀）
  - `docs/01-product/business-architecture.md` → `docs/01-product/business-architecture_EN.md`（源文件无 `_CN.md` 后缀）
  - **注意**：`docs/01-product/industry-plans/` 目录无 README 文件，该项已移除
  - 翻译 CN 内容为英文，添加标准 frontmatter (Status: scoped-reference / Language: EN / Last updated / Pair)
  - 保持 Markdown 结构完整

  **Must NOT do**: 不修改原始 CN 文件 | 不重写目录结构

  **Recommended Agent Profile**: Category: `writing` | Skills: `[]`

  **Parallelization**: YES | Wave 2 (with 4, 6, 7, 8, 9) | Blocked By: None

  **Acceptance Criteria**:
  - [ ] 2 个 `_EN.md` 文件已创建
  - [ ] 每个文件有完整 frontmatter
  - [ ] CN 源文件未修改
  - [ ] 内容为英文，结构完整

  **QA Scenarios**:
  ```
  Scenario: EN 文件存在性检查
    Tool: Bash
    Steps:
      1. Test-Path docs/01-product/product-definition_EN.md
      2. Test-Path docs/01-product/business-architecture_EN.md
    Expected Result: 2 个文件全部存在
    Evidence: .omo/evidence/docfix-5-en-exist.txt
  ```

  **Evidence to Capture**: [ ] 2 个 EN 文件存在 | [ ] frontmatter 完整

  **Commit**: YES (groups with 4, 6, 7, 8, 9) | Message: `docs(i18n): add 01-product EN translations`

- [x] 6. **EN 翻译 — 02-roadmap + 04-development 目录 (4 对)**

  **What to do**: 基于以下 4 个 CN 源文件创建对应的 `_EN.md`：
  - `docs/02-roadmap/README_CN.md`
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` → `v1.0.0.0-roadmap_EN.md`（源文件无 `_CN.md` 后缀）
  - `docs/04-development/README_CN.md`
  - `docs/04-development/developer-quickstart.md` → `developer-quickstart_EN.md`（源文件无 `_CN.md` 后缀）
  - 翻译 CN 内容为英文，添加标准 frontmatter

  **Must NOT do**: 不修改原始 CN 文件 | 不重写目录结构

  **Recommended Agent Profile**: Category: `writing` | Skills: `[]`

  **Parallelization**: YES | Wave 2 (with 4, 5, 7, 8, 9) | Blocked By: None

  **Acceptance Criteria**:
  - [ ] 4 个 `_EN.md` 文件已创建
  - [ ] 每个文件有完整 frontmatter
  - [ ] CN 源文件未修改
  - [ ] 内容为英文，结构完整

  **QA Scenarios**:
  ```
  Scenario: EN 文件存在性检查
    Tool: Bash
    Steps:
      1. Test-Path docs/02-roadmap/README_EN.md
      2. Test-Path docs/02-roadmap/v1.0.0.0-roadmap_EN.md
      3. Test-Path docs/04-development/README_EN.md
      4. Test-Path docs/04-development/developer-quickstart_EN.md
    Expected Result: 4 个文件全部存在
    Evidence: .omo/evidence/docfix-6-en-exist.txt
  ```

  **Evidence to Capture**: [ ] 4 个 EN 文件存在 | [ ] frontmatter 完整

  **Commit**: YES (groups with 4, 5, 7, 8, 9) | Message: `docs(i18n): add 02-roadmap + 04-development EN translations`

- [x] 7. **EN 翻译 — 03-architecture 目录 (2 对)**

  **What to do**: 基于以下 2 个 CN 源文件创建对应的 `_EN.md`：
  - `docs/03-architecture/README_CN.md`
  - `docs/03-architecture/project-document-model.md` → `project-document-model_EN.md`（源文件无 `_CN.md` 后缀）
  - **注意**：`docs/03-architecture/technical-architecture.md` 已为英文，不需要翻译
  - 翻译 CN 内容为英文，添加标准 frontmatter

  **Must NOT do**: 不修改原始 CN 文件 | 不重写目录结构

  **Recommended Agent Profile**: Category: `writing` | Skills: `[]`

  **Parallelization**: YES | Wave 2 (with 4, 5, 6, 8, 9) | Blocked By: None

  **Acceptance Criteria**:
  - [ ] 2 个 `_EN.md` 文件已创建
  - [ ] 每个文件有完整 frontmatter
  - [ ] CN 源文件未修改

  **QA Scenarios**:
  ```
  Scenario: EN 文件存在性检查
    Tool: Bash
    Steps:
      1. Test-Path docs/03-architecture/README_EN.md
      2. Test-Path docs/03-architecture/project-document-model_EN.md
    Expected Result: 2 个文件全部存在
    Evidence: .omo/evidence/docfix-7-en-exist.txt
  ```

  **Evidence to Capture**: [ ] 2 个 EN 文件存在 | [ ] frontmatter 完整

  **Commit**: YES (groups with 4, 5, 6, 8, 9) | Message: `docs(i18n): add 03-architecture EN translations`

- [x] 8. **EN 翻译 — 05-ai-project-os 目录 (3 对)**

  **What to do**: 基于以下 3 个 CN 源文件创建对应的 `_EN.md`：
  - `docs/05-ai-project-os/README_CN.md`
  - `docs/05-ai-project-os/ai-project-os-core.md` → `ai-project-os-core_EN.md`（源文件无 `_CN.md` 后缀，Status 含 Language: CN）
  - `docs/05-ai-project-os/huayan-implementation-profile.md` → `huayan-implementation-profile_EN.md`（源文件无 `_CN.md` 后缀，Status 含 Language: CN）
  - 翻译 CN 内容为英文，添加标准 frontmatter

  **Must NOT do**: 不修改原始 CN 文件 | 不重写目录结构

  **Recommended Agent Profile**: Category: `writing` | Skills: `[]`

  **Parallelization**: YES | Wave 2 (with 4, 5, 6, 7, 9) | Blocked By: None

  **Acceptance Criteria**:
  - [ ] 3 个 `_EN.md` 文件已创建
  - [ ] 每个文件有完整 frontmatter
  - [ ] CN 源文件未修改

  **QA Scenarios**:
  ```
  Scenario: EN 文件存在性检查
    Tool: Bash
    Steps:
      1. Test-Path docs/05-ai-project-os/README_EN.md
      2. Test-Path docs/05-ai-project-os/ai-project-os-core_EN.md
      3. Test-Path docs/05-ai-project-os/huayan-implementation-profile_EN.md
    Expected Result: 3 个文件全部存在
    Evidence: .omo/evidence/docfix-8-en-exist.txt
  ```

  **Evidence to Capture**: [ ] 3 个 EN 文件存在 | [ ] frontmatter 完整

  **Commit**: YES (groups with 4, 5, 6, 7, 9) | Message: `docs(i18n): add 05-ai-project-os EN translations`

- [x] 9. **EN 翻译 — 06-design + 07-release 目录 (2 对)**

  **What to do**: 基于以下 2 个 CN 源文件创建对应的 `_EN.md`：
  - `docs/06-design/README_CN.md`
  - `docs/07-release/README_CN.md`
  - **注意**：`docs/06-design/design-system-overview.md` 不存在（已从计划中移除）
  - **注意**：`docs/07-release/v0.1-release-readiness-checklist.md` 已为英文，不需要翻译
  - 翻译 CN 内容为英文，添加标准 frontmatter

  **Must NOT do**: 不修改原始 CN 文件 | 不重写目录结构

  **Recommended Agent Profile**: Category: `writing` | Skills: `[]`

  **Parallelization**: YES | Wave 2 (with 4, 5, 6, 7, 8) | Blocked By: None

  **Acceptance Criteria**:
  - [ ] 2 个 `_EN.md` 文件已创建
  - [ ] 每个文件有完整 frontmatter
  - [ ] CN 源文件未修改

  **QA Scenarios**:
  ```
  Scenario: EN 文件存在性检查
    Tool: Bash
    Steps:
      1. Test-Path docs/06-design/README_EN.md
      2. Test-Path docs/07-release/README_EN.md
    Expected Result: 2 个文件全部存在
    Evidence: .omo/evidence/docfix-9-en-exist.txt
  ```

  **Evidence to Capture**: [ ] 2 个 EN 文件存在 | [ ] frontmatter 完整

  **Commit**: YES (groups with 4, 5, 6, 7, 8) | Message: `docs(i18n): add 06-design + 07-release EN translations`

- [x] 10. **编码验证 — check_text_encoding.py 全量扫描**

  **What to do**: 运行 `python tools/ai-governance/check_text_encoding.py`，确认退出码 0

  **Must NOT do**: 不修改任何文件内容（只读验证）

  **Recommended Agent Profile**: Category: `quick` | Skills: `[]`

  **Parallelization**: YES | Wave 3 (with 11, 12, 13) | Blocked By: Task 1

  **Acceptance Criteria**:
  - [ ] `python tools/ai-governance/check_text_encoding.py` 退出码 0
  - [ ] 输出无报错行

  **QA Scenarios**:
  ```
  Scenario: 全量编码检查
    Tool: Bash
    Steps: python tools/ai-governance/check_text_encoding.py
    Expected Result: exit 0
    Evidence: .omo/evidence/docfix-10-encoding.txt
  ```

  **Evidence to Capture**: [ ] 编码检查日志

- [x] 11. **死链验证 — grep 确认零残留**

  **What to do**: `grep -r "documentation-migration-plan" docs/` → 0 匹配

  **Must NOT do**: 不修改任何文件内容（只读验证）

  **Recommended Agent Profile**: Category: `quick` | Skills: `[]`

  **Parallelization**: YES | Wave 3 (with 10, 12, 13) | Blocked By: Task 2

  **Acceptance Criteria**:
  - [ ] `grep -r "documentation-migration-plan" docs/` 输出为空

  **QA Scenarios**:
  ```
  Scenario: 死链验证
    Tool: Bash
    Steps: grep -r "documentation-migration-plan" docs/ | Measure-Object -Line
    Expected Result: 0 匹配
    Evidence: .omo/evidence/docfix-11-deadlink.txt
  ```

  **Evidence to Capture**: [ ] grep 输出截图

- [x] 12. **Frontmatter 验证 — 抽查 10 文件确认格式一致**

  **What to do**: 从各目录抽查 10 个文件（含 Task 3 修改的 2 个文件），验证 frontmatter 格式一致
  - 确认 Status 字段值符合治理标准（scoped-reference / maintain / archive）
  - 确认 Language 字段正确（CN / EN）
  - 确认 Last updated 格式 YYYY-MM-DD
  - 确认 Pair 字段指向正确配对文件

  **Must NOT do**: 不修改任何文件内容（只读验证）

  **Recommended Agent Profile**: Category: `quick` | Skills: `[]`

  **Parallelization**: YES | Wave 3 (with 10, 11, 13) | Blocked By: Task 3

  **Acceptance Criteria**:
  - [ ] 10 个文件 frontmatter 格式一致
  - [ ] 所有 Last updated 为 YYYY-MM-DD
  - [ ] Status/Language 字段均在允许范围内

  **QA Scenarios**:
  ```
  Scenario: Frontmatter 格式抽查
    Tool: Bash + Read
    Steps:
      1. head -15 <10 个文件各> | Select-String "Status:|Language:|Last updated:|Pair:"
      2. 检查日期格式正则: \d{4}-\d{2}-\d{2}
    Expected Result: 所有字段符合 schema
    Evidence: .omo/evidence/docfix-12-frontmatter.txt
  ```

  **Evidence to Capture**: [ ] 抽查结果表

- [x] 13. **EN 文件验证 — 存在性 + 渲染 + 编码检查**

  **What to do**: 确认 17 个 `_EN.md` 文件全部存在（按 Tasks 4-9 实际创建数），逐一验证：
  - 文件存在性（`Test-Path`）
  - 编码检查（`file --mime-encoding` → UTF-8）
  - Frontmatter 完整（Status / Language: EN / Last updated / Pair）
  - 原始 CN 文件未被修改（`git diff --name-only` 不包含 `_CN.md`）

  **Must NOT do**: 不修改任何文件内容（只读验证）

  **Recommended Agent Profile**: Category: `quick` | Skills: `[]`

  **Parallelization**: YES | Wave 3 (with 10, 11, 12) | Blocked By: Tasks 4, 5, 6, 7, 8, 9

  **Acceptance Criteria**:
  - [ ] 全部 17 个 `_EN.md` 文件存在
  - [ ] 全部为 UTF-8 编码
  - [ ] 每个文件含完整 frontmatter
  - [ ] `git diff --name-only` 不含 `_CN.md` 文件

  **QA Scenarios**:
  ```
  Scenario: EN 文件全面验证
    Tool: Bash
    Steps:
      1. 17 个文件分别 Test-Path
      2. 17 个文件分别 file --mime-encoding
      3. git diff --name-only | Select-String "_CN.md"
    Expected Result: 全部存在 / UTF-8 / 无 CN 修改
    Evidence: .omo/evidence/docfix-13-en-verify.txt
  ```

  **Evidence to Capture**: [ ] 17 文件存在列表 | [ ] 编码检查日志 | [ ] git diff 确认

---

## Final Verification Wave

- [x] F1. **Plan Compliance Audit** — `oracle`
  Verify Must Have / Must NOT Have compliance. Check evidence files exist. VERDICT: ✅ APPROVE

- [x] F2. **Scope Fidelity Check** — `deep`
  Verify only 5 fix categories addressed; no unintended content changes; dead link fully removed; EN files conform to schema. VERDICT: ✅ APPROVE

- [x] F3. **QA Scenario Execution** — `unspecified-high`
  Execute ALL QA scenarios from ALL tasks. Capture evidence. VERDICT: ✅ APPROVE

- [x] F4. **Git Diff Review + Commit Strategy** — `quick` (+ git-master skill)
  Review git diff for scope creep. Verify commit messages. VERDICT: ✅ APPROVE

---

## Commit Strategy

**Commit 1** (Tasks 1, 2, 3): Encoding fix + Dead link removal + Frontmatter
- Message: `fix(docs): 修复 18 个 UTF-8 编码损坏 + 删除 9 处死链引用 + 补齐 2 个 frontmatter`
- Pre-commit: `python tools/ai-governance/check_text_encoding.py`

**Commit 2** (Tasks 4, 5, 6, 7, 8, 9): EN translations (17 files)
- Message: `docs(i18n): add EN translations — 17 files across 7 directories`
- Pre-commit: Verify all 17 _EN.md files exist

**Commit 3** (Tasks 10, 11, 12, 13): Final verification
- Message: `chore(docs): post-fix verification — encoding, links, frontmatter, EN files`

---

## Success Criteria

- [ ] `python tools/ai-governance/check_text_encoding.py` → exit 0
- [ ] `grep -r "documentation-migration-plan" docs/` → 0 matches
- [ ] 17 个新增 `_EN.md` 文件全部存在
- [ ] 2 个文件含 `> Last updated` 字段
- [ ] `git diff --name-only` 只包含预期修改文件
