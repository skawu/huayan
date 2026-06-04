# 路线图版本结构重构（Roadmap V2 Restructure）

## TL;DR

> **Quick Summary**: 基于 2026-06-04 确认的新版本结构（V0.1.1.0 + 8 大路线 × 28 子版本 + V1.0.x），重构全部 4 份路线图文档：`v0.2.0.0-roadmap.md`（CN/EN）和 `v1.0.0.0-roadmap.md`（CN/EN）。
>
> **Deliverables**:
> - `docs/02-roadmap/v0.2.0.0-roadmap.md` — CN 版重构（从旧 2 路线 → 新 8 路线）
> - `docs/02-roadmap/v0.2.0.0-roadmap_EN.md` — EN 翻译对偶
> - `docs/02-roadmap/v1.0.0.0-roadmap.md` — CN 重写（V1.0.x + V1.x.x.x+）
> - `docs/02-roadmap/v1.0.0.0-roadmap_EN.md` — EN 翻译对偶
>
> **Estimated Effort**: Short (~20min)
> **Parallel Execution**: YES — Wave 1 CN 并行起草（v0.2.x + v1.0.x 互不依赖）
> **Critical Path**: CN 先 → EN 翻译 → F1 QA

---

## Context

### Original Request

用户要求为 V1.0.0.0 及其后续版本制定路线图规划。讨论过程中扩展为对整个版本结构（从 V0.1.0.0 到 V1.0.x+）的重新评估和重构。

### Key Decisions (2026-06-04)

| 决策 | 内容 |
|------|------|
| 版本路线数 | **8 大路线**（V0.1.1.0 + V0.2.x~V0.8.x + V1.0.x）|
| 子版本总数 | **29 个**（V0.1.1.0 开发基建 + 8×28 个子版本 + V1.0.x × 3）|
| 命名方案 | 标准 x.y.z.w 递增（V1.0.0.0 → V1.0.1.0 → V1.0.2.0）|
| V0.2.3.0 原问题 | 拆为 V0.4.0.0~0.4.3.0（4 版），各版本 2-4 项 |
| V0.3.2.0 原问题 | AI 和模型市场拆为 V0.7.0.0~0.7.2.0（3 版）|
| 开发基建 | 新增 V0.1.1.0 — OpenSpec/CodeGraph/Superpowers |
| 双语策略 | CN 先行起草 → EN 从 CN 翻译（保证语义一致）|

### Content Source

全部内容已在 `.omo/drafts/v1-roadmap-redesign.md` 中规划完成（80+ 行详细笔记，含完整能力项清单和版本拆分方案）。

---

## Work Objectives

### Core Objective
将 4 份路线图文档从旧的 2 路线体系升级为新的 8 路线体系，反映 V0.1.1.0 开发基建 + V0.2.x~V0.8.x 逐层构建 + V1.0.x 生产发布的完整演化路径。

### Concrete Deliverables
1. `docs/02-roadmap/v0.2.0.0-roadmap.md` — 重构为 V0.1.1.0 + V0.2.x~V0.8.x
2. `docs/02-roadmap/v0.2.0.0-roadmap_EN.md` — 对偶更新
3. `docs/02-roadmap/v1.0.0.0-roadmap.md` — 重写为 V1.0.x + V1.x.x.x+ + V2.0.0.0+ 草案
4. `docs/02-roadmap/v1.0.0.0-roadmap_EN.md` — 对偶更新

### Must Have
- 版本树图更新为 V0.1.1.0 + V0.2.x→V0.8.x→V1.0.x 结构
- 每个大路线包含子版本拆分表格
- 保留通信架构前提和数据库策略章节（仍然有效）
- 保留微服务归属对照表（更新版本列）
- 保留排除范围章节（更新内容）
- 保留与现有资产衔接章节
- Frontmatter 遵循 governance-standard §4（6 字段）
- CN 和 EN 版本章节结构一一对应

### Must NOT Have
- 不锁定具体时间线
- 不包含具体 Sprint/Issue 编号
- 不修改 `docs/02-roadmap/README.md` / `README_CN.md`
- 不修改 `docs/07-release/` 下的任何文件
- 不修改根目录 `README.md` / `README_CN.md`

---

## Verification Strategy

### QA Policy
F1 统一验证以下维度：
1. **文件存在性**: 4 个文件全部写入
2. **Frontmatter 完整性**: 每个文件 Status/Language/Maintainer/Last updated/Pair/Issue
3. **版本树同步**: CN/EN 版本树结构一致
4. **必须章节存在**: 排除范围、入口条件、通信架构、数据库策略
5. **内部链接有效性**: 引用的同目录/跨目录文件存在
6. **编码合规**: `check_text_encoding.py` 通过

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Parallel — CN versions):
├── T1: 重构 v0.2.0.0-roadmap.md CN [writing] — 大路线 V0.1.1.0~V0.8.x
└── T3: 重写 v1.0.0.0-roadmap.md CN [writing] — V1.0.x~V1.x.x.x+

Wave 2 (Parallel — EN translations):
├── T2: 翻译 v0.2.0.0-roadmap_EN.md [writing] — 从 T1 翻译
└── T4: 翻译 v1.0.0.0-roadmap_EN.md [writing] — 从 T3 翻译

Wave FINAL:
└── F1: 综合 QA 验证
```

### Dependency Matrix
- **T1**: blocks T2
- **T3**: blocks T4
- **T1 ↔ T3**: 相互独立（可并行）
- **T2 ↔ T4**: 相互独立（可并行）
- **T1/T2**: 保留 v0.2.0.0-roadmap.md 的原有结构模式（定位/版本总览/V0.2.x...微服务/通信/数据库/排除范围），更新内容
- **T3/T4**: 全新写作，遵循同样结构模式，定位 V1.0.x+

---

## TODOs

- [x] 1. 重构中文版 `docs/02-roadmap/v0.2.0.0-roadmap.md`

  **What to do**:
  - 基于现有 `v0.2.0.0-roadmap.md` 框架，更新版本结构
  - 改动范围：
    1. 版本总览树状图：替换为 V0.1.1.0 + V0.2.x~V0.8.x → V1.0.x+
    2. 新增 V0.1.1.0 开发基础设施章节（OpenSpec/CodeGraph/Superpowers）
    3. 重构 V0.2.x 系列：从 6 版→3 版（工程核心）
    4. 原 V0.3.x 系列 → 拆分重建为 V0.3.x~V0.4.x（Designer + 微服务）
    5. 新增 V0.5.x~V0.8.x 四个大路线（运行时/安全/AI/平台就绪）
    6. 更新微服务归属对照表（版本列更新）
    7. 更新排除范围章节
    8. 版本总览末尾添加桥接说明：V0.2.x~V0.8.x → V1.0.x
  - 保留原有：定位原则、通信架构前提、数据库策略、现有资产衔接

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES（与 T3 并行）
  - **Blocks**: T2
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] 文件写入成功
  - [ ] Frontmatter 6 字段完整
  - [ ] 版本树含 V0.1.1.0 + V0.2.x~V0.8.x
  - [ ] 通信架构/数据库/排除章节保留
  - [ ] 总行数 250+ 行

  **QA Scenarios**:
  ```
  Scenario: 验证 v0.2.0.0-roadmap.md 重构完整
    Tool: Bash
    Steps:
      1. test -f docs/02-roadmap/v0.2.0.0-roadmap.md
      2. head -8 ... | grep "Status: active"
      3. grep -q "V0.1.1.0" docs/02-roadmap/v0.2.0.0-roadmap.md
      4. grep -q "V0.8.x" docs/02-roadmap/v0.2.0.0-roadmap.md
      5. grep -q "通信架构前提" docs/02-roadmap/v0.2.0.0-roadmap.md
      6. grep -q "排除范围" docs/02-roadmap/v0.2.0.0-roadmap.md
      7. wc -l ... | awk '$1 >= 250'
    Expected: 文件存在、frontmatter 完整、新版本树包含、旧章节保留
    Evidence: .omo/evidence/v0.2-roadmap-restructured.txt
  ```

- [x] 2. 翻译英文版 `docs/02-roadmap/v0.2.0.0-roadmap_EN.md`

  **What to do**:
  - 从 T1 完成的 CN 版翻译
  - 章节结构一一对应
  - Frontmatter: Status: active, Language: EN, Pair: docs/02-roadmap/v0.2.0.0-roadmap.md

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES（与 T4 并行）
  - **Blocks**: F1
  - **Blocked By**: T1

  **Acceptance Criteria**:
  - [ ] 文件写入成功
  - [ ] Frontmatter 完整
  - [ ] 章节数与 CN 版一致

  **QA Scenarios**:
  ```
  Scenario: 验证 EN 版结构同步
    Tool: Bash
    Steps:
      1. test -f docs/02-roadmap/v0.2.0.0-roadmap_EN.md
      2. CN_SECTIONS=$(grep -c "^## " docs/02-roadmap/v0.2.0.0-roadmap.md)
      3. EN_SECTIONS=$(grep -c "^## " docs/02-roadmap/v0.2.0.0-roadmap_EN.md)
      4. test "$CN_SECTIONS" -eq "$EN_SECTIONS"
    Expected: 文件存在、章节数一致
    Evidence: .omo/evidence/v0.2-roadmap-en-sync.txt
  ```

- [x] 3. 重写中文版 `docs/02-roadmap/v1.0.0.0-roadmap.md`

  **What to do**:
  - 内容在 `.omo/drafts/v1-roadmap-redesign.md` 中规划完成
  - 章节结构：
    1. 定位（V1.0.x = 可演示可试用的工程交付闭环）
    2. 入口条件（V0.1.1.0~V0.8.x 全部完成）
    3. V1.0.0.0 ~ V1.0.2.0 子版本拆分
    4. V1.x.x.x+ 生态增强（SDK/AI成熟/模型市场/边缘云）
    5. V2.0.0.0+ 草案方向
    6. 排除范围
  - Frontmatter: Status: canonical-draft

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES（与 T1 并行）
  - **Blocks**: T4
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] 文件写入成功
  - [ ] Frontmatter 完整
  - [ ] 包含 V1.0.0.0~V1.0.2.0 三个子版本
  - [ ] 包含排除范围
  - [ ] 总行数 80+ 行

  **QA Scenarios**:
  ```
  Scenario: 验证 v1.0.0.0-roadmap.md 重写完整
    Tool: Bash
    Steps:
      1. test -f docs/02-roadmap/v1.0.0.0-roadmap.md
      2. head -8 ... | grep "Status: canonical-draft"
      3. grep -q "V1.0.0.0" docs/02-roadmap/v1.0.0.0-roadmap.md
      4. grep -q "V1.0.2.0" docs/02-roadmap/v1.0.0.0-roadmap.md
      5. grep -q "排.*除" docs/02-roadmap/v1.0.0.0-roadmap.md
      6. grep -q "入口条件\|Entry" docs/02-roadmap/v1.0.0.0-roadmap.md
    Expected: 文件、frontmatter、子版本、排除范围、入口条件均存在
    Evidence: .omo/evidence/v1.0-roadmap-rewritten.txt
  ```

- [x] 4. 翻译英文版 `docs/02-roadmap/v1.0.0.0-roadmap_EN.md`

  **What to do**:
  - 从 T3 完成的 CN 版翻译
  - 章节结构一一对应
  - Frontmatter: Status: canonical-draft, Language: EN

  **Recommended Agent Profile**:
  - **Category**: `writing`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES（与 T2 并行）
  - **Blocks**: F1
  - **Blocked By**: T3

  **Acceptance Criteria**:
  - [ ] 文件写入成功
  - [ ] Frontmatter 完整
  - [ ] 章节数与 CN 版一致

  **QA Scenarios**:
  ```
  Scenario: 验证 v1.0 英文版结构同步
    Tool: Bash
    Steps:
      1. test -f docs/02-roadmap/v1.0.0.0-roadmap_EN.md
      2. CN_SECTIONS=$(grep -c "^## " docs/02-roadmap/v1.0.0.0-roadmap.md)
      3. EN_SECTIONS=$(grep -c "^## " docs/02-roadmap/v1.0.0.0-roadmap_EN.md)
      4. test "$CN_SECTIONS" -eq "$EN_SECTIONS"
    Expected: 文件存在、章节数一致
    Evidence: .omo/evidence/v1.0-roadmap-en-sync.txt
  ```

---

## Final Verification Wave

- [x] F1. **综合 QA 验证** — `unspecified-low`
  验证 4 个文件的完整性和同步性：
  - 文件存在性: 4/4
  - Frontmatter 完整性: 每文件 6 字段
  - 版本结构: v0.2.0.0 含 V0.1.1.0~V0.8.x, v1.0.0.0 含 V1.0.0.0~V1.0.2.0
  - 章节同步: 2 对 CN/EN 各章节数一致
  - 编码合规: `python tools/ai-governance/check_text_encoding.py`
  - 排除范围章节存在: 4/4
  - 微服务归属表版本列更新: `grep "V0.*\."` 表格中存在新版本号
  Output: `Files [4/4] | Frontmatter [4/4] | Sections [2/2 sync] | Links [VALID] | Encoding [PASS] | VERDICT`

---

## Commit Strategy

- **1 commit**: Groups Tasks 1-4
  - Message: `docs(roadmap): restructure full version scheme (V0.1.1.0~V0.8.x→V1.0.x)`
  - Files: All 4 updated files
  - Pre-commit: F1 QA pass

---

## Success Criteria

### Verification Commands
```bash
# 文件存在
ls -la docs/02-roadmap/v0.2.0.0-roadmap.md docs/02-roadmap/v0.2.0.0-roadmap_EN.md docs/02-roadmap/v1.0.0.0-roadmap.md docs/02-roadmap/v1.0.0.0-roadmap_EN.md

# 版本树验证
grep "V0.1.1.0" docs/02-roadmap/v0.2.0.0-roadmap.md
grep "V0.8.x" docs/02-roadmap/v0.2.0.0-roadmap.md
grep "V1.0.2.0" docs/02-roadmap/v1.0.0.0-roadmap.md

# 编码检查
python tools/ai-governance/check_text_encoding.py
```

### Final Checklist
- [x] v0.2.0.0-roadmap.md 重构完成（CN）
- [x] v0.2.0.0-roadmap_EN.md 对偶完成（EN）
- [x] v1.0.0.0-roadmap.md 重写完成（CN）
- [x] v1.0.0.0-roadmap_EN.md 对偶完成（EN）
- [x] 所有文件 frontmatter 完整
- [x] 编码合规通过
