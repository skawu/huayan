# Huayan V0.2+ 路线图文档化

## TL;DR

> **Quick Summary**: 将 `.omo/drafts/roadmap-v0.2-and-beyond.md` 草稿正式化为 `docs/02-roadmap/` 目录下的 canonical 路线图文档，含 CN/EN 双语版本，并更新 README 入口索引。
>
> **Deliverables**:
> - `docs/02-roadmap/v0.2.0.0-roadmap.md` — 中文路线图
> - `docs/02-roadmap/v0.2.0.0-roadmap_EN.md` — 英文路线图（同任务提交）
> - `docs/02-roadmap/README_CN.md` — 更新推荐阅读入口
> - `docs/02-roadmap/README.md` — 更新推荐阅读入口
>
> **Estimated Effort**: Short (4 files, documentation only)
> **Parallel Execution**: YES — 2 waves + final verification
> **Critical Path**: 初始化 → CN/EN 文档（并行）→ README 更新（并行）→ 验证

---

## Context

### Original Request
将路线图草稿从 `.omo/drafts/` 正式写入项目文档目录 `docs/02-roadmap/`。

### Interview Summary
**Key Discussions**:
- 路线图内容来自 02:03~05:28 会话的愿景/架构讨论，含 V0.2.x 到 V0.3.x 全系列版本规划
- 通过 Question 工具确认了 5 个路线图细化决策
- Metis 审核发现 7 个待决策问题，通过 Question 全部确认

**Confirmed Decisions**（用户已确认）:
- 文件名: `v0.2.0.0-roadmap.md`（小写 v + -roadmap 后缀，与现有约定一致）
- 文档标题: 华颜版本路线图
- 版本格式: X.Y.Z.W
- 英文版: 同任务创建 `v0.2.0.0-roadmap_EN.md`
- v1.0.0.0 引用: 说「上一版本路线图」，不提「已存档」，不动 v1.0.0.0-roadmap.md
- README: 更新 `README_CN.md` 和 `README.md` 的推荐阅读入口
- 状态头: 遵循治理标准格式（Status/Language/Maintainer/Last updated/Pair/Issue）
- 内部路径: `docs/03-architecture/`（不是 `docs/03-arch/`）
- 验证: 文件存在性、状态头格式、内部链接有效性、编码检查、构建不破坏
- 草稿源文件: 保留，顶部加迁移标注

### Metis Review
**Identified Gaps** (addressed):
- ⚠️ 文件命名冲突 → 用户选择了 `v0.2.0.0-roadmap.md`（遵循现有约定）
- ⚠️ 路径 `docs/03-arch/` 不存在 → 确认正确路径为 `docs/03-architecture/`
- ⚠️ 双语对缺失 → 用户要求同任务创建 EN 版
- ⚠️ v1.0.0.0 状态误标 → 用户决定不提「已存档」，不动 v1.0.0.0 文件
- ⚠️ README 更新未纳入 → 用户要求纳入本任务范围
- ⚠️ 状态头格式不标准 → 要求遵循治理标准

---

## Work Objectives

### Core Objective
将路线图草稿正式化为 `docs/02-roadmap/` 下的 canonical 文档，含 CN/EN 双语 + README 入口更新。

### Concrete Deliverables
- `docs/02-roadmap/v0.2.0.0-roadmap.md`
- `docs/02-roadmap/v0.2.0.0-roadmap_EN.md`
- `docs/02-roadmap/README_CN.md`（已更新）
- `docs/02-roadmap/README.md`（已更新）

### Definition of Done
- [x] `test -f docs/02-roadmap/v0.2.0.0-roadmap.md && test -f docs/02-roadmap/v0.2.0.0-roadmap_EN.md` → 退出码 0 ✅
- [x] 状态头包含完整的 Status/Language/Maintainer/Last updated/Pair/Issue 字段 ✅
- [x] 所有 `../xx/yy.md` 内部链接 `test -f` 通过 ✅
- [x] `python tools/ai-governance/check_text_encoding.py` → 无 BOM、无非法编码 ✅
- [x] `cmake --build build` → 41/41 全部通过 ✅
- [x] README_CN.md 和 README.md 的推荐阅读入口包含新文件 ✅

### Must Have
- 文档内容以草稿为准，不添加草稿中未讨论的版本/功能/时间线
- 状态头严格遵循治理标准格式
- 所有内部链接指向存在的目标文件
- CN/EN 内容一致（同一版本规划的不同语言表述）
- 草稿中的「已存档」表述替换为「上一版本路线图」

### Must NOT Have (Guardrails)
- 不要修改 `v1.0.0.0-roadmap.md` 或 `v1.0.0.0-roadmap_EN.md`
- 不要修改 `v0.1-runtime-release-gate.md`
- 不要修改 `docs/02-roadmap/` 以外的任何文件
- 不要添加草稿中不存在的版本或功能
- 不要做出架构裁决（路线图只陈述版本规划，架构事实源在 `docs/03-architecture/`）

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: YES (CMake/ctest/encoding check)
- **Automated tests**: None (documentation only)
- **Agent QA**: All scenarios executable via bash commands, file existence checks, and grep assertions

### QA Policy
Every task MUST include agent-executed QA scenarios. Documentation QA focuses on:
- File existence (test -f)
- Content structure (head/grep for status header)
- Link validity (test -f for each internal reference)
- Encoding compliance (python check_text_encoding.py)
- Build non-regression (cmake --build build && ctest)

Evidence saved to `.omo/evidence/`.

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — initialization):
├── Task 1: 初始化 — 确认文件路径、约定、草稿内容 [quick]

Wave 2 (After Wave 1 — 文档编写，完全并行):
├── Task 2: 编写中文路线图 v0.2.0.0-roadmap.md [writing]
├── Task 3: 编写英文路线图 v0.2.0.0-roadmap_EN.md [writing]
├── Task 4: 更新 README_CN.md 推荐阅读入口 [writing]
├── Task 5: 更新 README.md 推荐阅读入口 [writing]

Wave FINAL (After ALL tasks — 4 parallel reviews):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Document quality review (writing)
├── Task F3: Real QA execution (quick)
└── Task F4: Scope fidelity check (unspecified-high)
-> Present results -> Get explicit user okay

Critical Path: Task 1 → Task 2 → Task 4/Task 5 → F1-F4 → user okay
Parallel Speedup: ~40% faster than sequential
Max Concurrent: 4 (Wave 2)
```

### Dependency Matrix
- **1**: — 2, 3, 4, 5, 1
- **2**: 1 — 4, 5, 2
- **3**: 1 — 2
- **4**: 1, 2 — 2
- **5**: 1, 2 — 2
- **F1-F4**: 2, 3, 4, 5 —

### Agent Dispatch Summary
- **1**: **1** — T1 → quick
- **2**: **4** — T2 → writing, T3 → writing, T4 → writing, T5 → writing
- **FINAL**: **4** — F1 → oracle, F2 → writing, F3 → quick, F4 → unspecified-high

---

## TODOs

- [x] 2. 编写中文路线图 v0.2.0.0-roadmap.md

  **What to do**:
  - 基于 `.omo/drafts/roadmap-v0.2-and-beyond.md` 创建 `docs/02-roadmap/v0.2.0.0-roadmap.md`
  - 应用治理标准状态头：
    ```markdown
    > Status: active
    > Language: CN
    > Maintainer: Project Owner
    > Last updated: 2026-06-04
    > Pair: docs/02-roadmap/v0.2.0.0-roadmap_EN.md
    > Issue: #<future issue number>
    ```
  - 文档标题：「华颜版本路线图」
  - 内容以草稿为准，但：
    - 将 `（已存档）` 替换为不提存档的表述（只说「上一版本路线图」）
    - 将 `docs/03-arch/` 替换为 `docs/03-architecture/`（如草稿中使用了错误路径）
    - 确保所有内部链接格式为 `../03-architecture/xxx.md`
    - 通信架构表和数据库策略表标注「详见 `../03-architecture/xxx.md`」
  - 保持草稿中的排除范围、微服务归属对照表、现有资产衔接等章节

  **Must NOT do**:
  - 不要添加草稿中没有的版本、功能、时间线
  - 不要修改草稿中的版本定义和边界
  - 不要做出独立的架构裁决（路线图只陈述规划，不定义架构实现细节）

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 技术文档编写，需要准确的中文技术写作能力
  - **Skills**: 无需额外技能

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Task 3, 4, 5)
  - **Blocks**: Task 4, 5
  - **Blocked By**: Task 1

  **References**:
  - `.omo/drafts/roadmap-v0.2-and-beyond.md` — 草稿源文件（242 行，完整版本文档）
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` — 现有路线图结构风格参照（章节组织、表格使用、中文表述）
  - `docs/02-roadmap/README_CN.md` — 治理标准状态头格式参照（Status/Language/Maintainer/Last updated/Pair/Issue）
  - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` — MQTT 通信架构事实源（路线图应引用而非重复定义）
  - `docs/03-architecture/deployment-architecture.md` — 部署架构事实源
  - `docs/03-architecture/technical-architecture.md` — 技术架构事实源

  **Acceptance Criteria**:
  - [ ] `test -f docs/02-roadmap/v0.2.0.0-roadmap.md`
  - [ ] `head -8 docs/02-roadmap/v0.2.0.0-roadmap.md | grep -q 'Status:'` → PASS
  - [ ] `head -8 docs/02-roadmap/v0.2.0.0-roadmap.md | grep -q 'Language: CN'` → PASS
  - [ ] `head -8 docs/02-roadmap/v0.2.0.0-roadmap.md | grep -q 'Pair:'` → PASS
  - [ ] 文件中无 `（已存档）` 表述（替换为不提存档的引用）
  - [ ] 文件中无 `docs/03-arch/` 错误路径
  - [ ] 所有 `../03-architecture/` 引用指向存在文件
  - [ ] 文件行数与草稿大致相当（200-260 行）

  **QA Scenarios**:
  ```
  Scenario: 文件创建成功
    Tool: Bash
    Preconditions: Task 1 完成
    Steps:
      1. test -f docs/02-roadmap/v0.2.0.0-roadmap.md
    Expected Result: 文件存在
    Evidence: .omo/evidence/task-2-cn-exists.txt

  Scenario: 状态头格式合规
    Tool: Bash
    Preconditions: 文件存在
    Steps:
      1. head -8 docs/02-roadmap/v0.2.0.0-roadmap.md
    Expected Result: 包含 Status/Language/Last updated/Pair 字段
    Evidence: .omo/evidence/task-2-cn-header.txt

  Scenario: 无已存档和错误路径
    Tool: Bash
    Preconditions: 文件存在
    Steps:
      1. grep -c '已存档' docs/02-roadmap/v0.2.0.0-roadmap.md || echo "count:0"
      2. grep -c '03-arch/' docs/02-roadmap/v0.2.0.0-roadmap.md || echo "count:0"
    Expected Result: count:0（两个模式均不应出现）
    Evidence: .omo/evidence/task-2-cn-no-archive.txt

  Scenario: 内部链接全部有效
    Tool: Bash
    Preconditions: 文件存在
    Steps:
      1. grep -oE '\.\./[0-9a-z-]+/[a-z0-9-]+\.md' docs/02-roadmap/v0.2.0.0-roadmap.md | sort -u > /tmp/task2_links.txt
      2. while IFS= read -r link; do b=$(basename "$(dirname "$link")")/$(basename "$link"); test -f "$b" && echo "OK: $link" || echo "BROKEN: $link"; done < /tmp/task2_links.txt
    Expected Result: 无 BROKEN 输出
    Evidence: .omo/evidence/task-2-cn-links.txt
  ```

  **Commit**: NO (groups with Task 4)

- [x] 3. 编写英文路线图 v0.2.0.0-roadmap_EN.md

  **What to do**:
  - 基于 Task 2 的中文版本创建 `docs/02-roadmap/v0.2.0.0-roadmap_EN.md`
  - CN/EN 内容完全一致（同一版本规划的不同语言表述）
  - 应用治理标准状态头：
    ```markdown
    > Status: active
    > Language: EN
    > Maintainer: Project Owner
    > Last updated: 2026-06-04
    > Pair: docs/02-roadmap/v0.2.0.0-roadmap.md
    > Issue: #<future issue number>
    ```
  - 注意：EN 版的 Pair 指向 CN 版，CN 版的 Pair 指向 EN 版
  - 英文翻译要求：
    - 技术术语准确（model-driven, function block, tag, protocol gateway 等）
    - 保持中文版的所有表格、标题层级、链接路径不变
    - 微服务名称、技术栈名称保持原文（C++20、Python、Go 等不变）
    - 项目专有名词用拼音/英文统一（"Huayan" 不翻译）

  **Must NOT do**:
  - 不要改变文档结构（章节顺序、标题层级、表格格式）
  - 不要添加中文版没有的内容
  - 不要修改内部链接路径（`../03-architecture/` 等在 EN 版中保持一致）

  **Recommended Agent Profile**:
  - **Category**: `writing`
    - Reason: 技术文档翻译/写作，需要准确的中英技术翻译能力
  - **Skills**: 无需额外技能

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Task 2, 4, 5)
  - **Blocks**: None
  - **Blocked By**: Task 1

  **References**:
  - `docs/02-roadmap/v1.0.0.0-roadmap_EN.md` — 现有 EN 路线图翻译风格参照
  - `docs/02-roadmap/v0.2.0.0-roadmap.md` — 中文版（Task 2 完成后对照翻译）
  - `docs/02-roadmap/README_EN.md` — 治理标准状态头格式参照（EN 版）

  **Acceptance Criteria**:
  - [ ] `test -f docs/02-roadmap/v0.2.0.0-roadmap_EN.md`
  - [ ] `head -8 docs/02-roadmap/v0.2.0.0-roadmap_EN.md | grep -q 'Language: EN'` → PASS
  - [ ] `head -8 docs/02-roadmap/v0.2.0.0-roadmap_EN.md | grep -q 'Pair:.*roadmap\.md'` → Pair 指向 CN 版
  - [ ] 章节数量与中文版一致（diff 比较行数大致相当）
  - [ ] 内部链接路径与中文版一致

  **QA Scenarios**:
  ```
  Scenario: EN 文件创建成功
    Tool: Bash
    Preconditions: Task 2 完成
    Steps:
      1. test -f docs/02-roadmap/v0.2.0.0-roadmap_EN.md
    Expected Result: 文件存在
    Evidence: .omo/evidence/task-3-en-exists.txt

  Scenario: 状态头正确标识 Language: EN
    Tool: Bash
    Preconditions: 文件存在
    Steps:
      1. head -8 docs/02-roadmap/v0.2.0.0-roadmap_EN.md | grep 'Language: EN'
    Expected Result: 包含 Language: EN
    Evidence: .omo/evidence/task-3-en-header.txt

  Scenario: 章节结构与中文版匹配
    Tool: Bash
    Preconditions: 文件存在
    Steps:
      1. grep -c '^## ' docs/02-roadmap/v0.2.0.0-roadmap.md > /tmp/cn_sections.txt
      2. grep -c '^## ' docs/02-roadmap/v0.2.0.0-roadmap_EN.md > /tmp/en_sections.txt
      3. diff /tmp/cn_sections.txt /tmp/en_sections.txt
    Expected Result: 无差异输出
    Evidence: .omo/evidence/task-3-en-section-count.txt
  ```

  **Commit**: NO (groups with Task 5)

- [x] 1. 初始化 — 确认文件路径、约定和草稿内容完整性

  **What to do**:
  - 验证 `docs/02-roadmap/` 目录存在
  - 确认草稿文件 `.omo/drafts/roadmap-v0.2-and-beyond.md` 可读
  - 确认所有草稿中引用的架构文件存在于 `docs/03-architecture/`
  - 建立目标文件列表清单
  - 在草稿顶部添加迁移标注

  **Must NOT do**:
  - 不要修改任何项目文档（只做验证和清单）

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 纯验证性任务，无需编写，适合 quick 快速执行
  - **Skills**: 无需额外技能

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (solo)
  - **Blocks**: Task 2, 3, 4, 5
  - **Blocked By**: None

  **References**:
  - `.omo/drafts/roadmap-v0.2-and-beyond.md` — 草稿源文件
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` — 现有路线图命名约定参照
  - `docs/03-architecture/` (目录) — 确认内部链接指向的架构文件存在
  - `docs/02-roadmap/README_CN.md` — 待更新的 README 参照
  - `docs/02-roadmap/README.md` — 待更新的 README EN 参照

  **Acceptance Criteria**:
  - [ ] `test -f .omo/drafts/roadmap-v0.2-and-beyond.md` → 草稿存在
  - [ ] `test -d docs/02-roadmap/` → 目标目录存在
  - [ ] 从草稿中提取所有 `../03-architecture/xxx.md` 引用，全部 `test -f` 通过
  - [ ] 草稿文件顶部追加了迁移标注行

  **QA Scenarios**:
  ```
  Scenario: 草稿存在且可读
    Tool: Bash
    Preconditions: 无
    Steps:
      1. test -f .omo/drafts/roadmap-v0.2-and-beyond.md
      2. wc -l .omo/drafts/roadmap-v0.2-and-beyond.md
    Expected Result: 文件存在且行数 > 200
    Evidence: .omo/evidence/task-1-draft-exists.txt

  Scenario: 所有架构引用文件存在
    Tool: Bash
    Preconditions: 草稿可读
    Steps:
      1. grep -oE '\.\./03-architecture/[a-z0-9-]+\.md' .omo/drafts/roadmap-v0.2-and-beyond.md > /tmp/refs.txt
      2. for f in $(cat /tmp/refs.txt); do test -f "docs/02-roadmap/$f" || echo "MISSING: $f"; done
    Expected Result: 无 MISSING 输出
    Evidence: .omo/evidence/task-1-links-valid.txt
  ```

  **Commit**: NO (groups with Task 2)

- [x] 4. 更新 README_CN.md 推荐阅读入口

  **What to do**:
  - 在 `docs/02-roadmap/README_CN.md` 的「推荐阅读入口」表格中新增一行：
    ```
    | `v0.2.0.0-roadmap.md` | V0.2+ 系列版本路线图（设备模型系统→Designer→微服务→Runtime 工业能力）。 |
    ```
  - 保持表格的原始顺序和格式不变

  **Must NOT do**:
  - 不要修改 README_CN.md 的其他内容（状态头、服务对象、目录职责等）
  - 不要修改 README_EN.md（本任务不涉及）
  - 不要添加多个入口行（只加一个新文件）

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 简单的表格行添加，无需复杂能力
  - **Skills**: 无需额外技能

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Task 2, 3, 5)
  - **Blocks**: None
  - **Blocked By**: Task 1, Task 2（需要 v0.2.0.0-roadmap.md 已创建）

  **References**:
  - `docs/02-roadmap/README_CN.md:24-28` — 推荐阅读入口表格位置
  - `docs/02-roadmap/v0.2.0.0-roadmap.md` — 新创建的路线图（用于确认文件存在）

  **Acceptance Criteria**:
  - [ ] `grep -q 'v0.2.0.0-roadmap' docs/02-roadmap/README_CN.md` → 包含新条目
  - [ ] `grep -c 'v0.2.0.0-roadmap' docs/02-roadmap/README_CN.md` == 1 → 只加了一条

  **QA Scenarios**:
  ```
  Scenario: README_CN 已更新
    Tool: Bash
    Preconditions: Task 2 完成
    Steps:
      1. grep 'v0.2.0.0-roadmap' docs/02-roadmap/README_CN.md
    Expected Result: 输出包含新条目行
    Evidence: .omo/evidence/task-4-readme-cn-updated.txt
  ```

  **Commit**: YES
  - Message: `docs(roadmap): formalize V0.2+ roadmap and update index`
  - Files: `docs/02-roadmap/v0.2.0.0-roadmap.md`, `docs/02-roadmap/README_CN.md`
  - Pre-commit: 验证内部链接

- [x] 5. 更新 README.md 推荐阅读入口

  **What to do**:
  - 在 `docs/02-roadmap/README.md` 的 Roadmap（或等效）部分新增 V0.2.x 引用
  - 对应英文表述：`| v0.2.0.0-roadmap.md | V0.2+ series: Device Model System → Designer → Microservices → Runtime Industrial Capabilities. |`

  **Must NOT do**:
  - 不要修改 README.md 的其他内容
  - 不要修改 README_CN.md（Task 4 已处理）

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 简单的表格行添加
  - **Skills**: 无需额外技能

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Task 2, 3, 4)
  - **Blocks**: None
  - **Blocked By**: Task 1, Task 2

  **References**:
  - `docs/02-roadmap/README.md` — EN README
  - `docs/02-roadmap/v0.2.0.0-roadmap_EN.md` — 新创建的 EN 路线图

  **Acceptance Criteria**:
  - [ ] `grep -q 'v0.2.0.0-roadmap' docs/02-roadmap/README.md` → 包含新条目
  - [ ] `grep -c 'v0.2.0.0-roadmap' docs/02-roadmap/README.md` == 1

  **QA Scenarios**:
  ```
  Scenario: README 已更新
    Tool: Bash
    Preconditions: Task 2 和 3 完成
    Steps:
      1. grep 'v0.2.0.0-roadmap' docs/02-roadmap/README.md
    Expected Result: 输出包含新条目行
    Evidence: .omo/evidence/task-5-readme-en-updated.txt
  ```

  **Commit**: YES
  - Message: `docs(roadmap): add EN index entry for V0.2+ roadmap`
  - Files: `docs/02-roadmap/v0.2.0.0-roadmap_EN.md`, `docs/02-roadmap/README.md`
  - Pre-commit: 验证内部链接

---

## Final Verification Wave

> 4 review agents run in PARALLEL. ALL must APPROVE. Present consolidated results to user and get explicit "okay" before completing.

- [x] F1. **Plan Compliance Audit** — `oracle` ✅
  Read the plan end-to-end. For each "Must Have": verify implementation exists (test -f file, grep header). For each "Must NOT Have": search codebase for forbidden patterns. Check evidence files exist in .omo/evidence/. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Document Quality Review** — `writing` ✅
  Read both CN and EN versions. Check: governance status header complete, technical terminology consistent, CN/EN content aligned, no broken links, no scope creep, no factual differences from draft.
  Output: `CN [PASS/FAIL] | EN [PASS/FAIL] | Alignment [PASS/FAIL] | VERDICT`

- [x] F3. **Real QA Execution** — `quick` ✅
  Execute ALL QA scenarios from ALL tasks — follow exact steps, capture evidence. Check integration: README links point to existing files. Save to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [x] F4. **Scope Fidelity Check** — `unspecified-high` ✅
  For each task: read "What to do", read actual diff. Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Detect cross-task contamination: Task N touching Task M's files.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

- **Group 1** (after Task 4): `docs(roadmap): formalize V0.2+ roadmap and update index` — `docs/02-roadmap/v0.2.0.0-roadmap.md docs/02-roadmap/README_CN.md`
- **Group 2** (after Task 5): `docs(roadmap): add EN index entry for V0.2+ roadmap` — `docs/02-roadmap/v0.2.0.0-roadmap_EN.md docs/02-roadmap/README.md`

---

## Success Criteria

### Verification Commands
```bash
test -f docs/02-roadmap/v0.2.0.0-roadmap.md          # Expected: exit 0
test -f docs/02-roadmap/v0.2.0.0-roadmap_EN.md       # Expected: exit 0
grep -q 'v0.2.0.0-roadmap' docs/02-roadmap/README_CN.md  # Expected: exit 0
grep -q 'v0.2.0.0-roadmap' docs/02-roadmap/README.md     # Expected: exit 0
python tools/ai-governance/check_text_encoding.py docs/02-roadmap/v0.2.0.0-roadmap.md  # Expected: no errors
cmake --build build && ctest --test-dir build --output-on-failure  # Expected: all pass
```

### Final Checklist
- [x] `docs/02-roadmap/v0.2.0.0-roadmap.md` created and status header complete ✅
- [x] `docs/02-roadmap/v0.2.0.0-roadmap_EN.md` created and aligned with CN ✅
- [x] Both READMEs updated with index entries ✅
- [x] All internal links valid (grep + test -f) ✅
- [x] Encoding check passes ✅
- [x] Build not broken (41/41 targets) ✅
