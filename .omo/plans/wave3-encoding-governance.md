# Wave 3: 编码修复 + 治理去重

## TL;DR

> **Quick Summary**: 修复 #644 行业方案文件的 GBK→UTF-8 编码残留（7 个文件中的独立 `?` 字符），并完成 #614 治理文档三层重复合并（12 类重复内容→选定 canonical 源→交叉引用）。
>
> **Deliverables**:
> - 修复 7 个 industry-plan 文件的编码损伤
> - 更新 `check_text_encoding.py` 新增独立 `?` 检测能力
> - 治理去重：12 类重复内容确认 canonical 源，非 canonical 位置替换为交叉引用
>
> **Estimated Effort**: Medium
> **Parallel Execution**: YES — 3 waves
> **Critical Path**: Task 1 → Task 2 → Task 9 → F1-F4

---

## Context

### Original Request

用户要求将 #644（编码损坏 + 编码检查器增强）与 #614（治理重复合并）在 Wave 3 中一并完成。

### Issue Summary

**#644 （P1, type:bug, area:docs）— 行业方案文件编码损坏：**
- 14 个文件位于 `docs/01-product/industry-plans/`
- 其中 7 个文件（cement, chemical, non-ferrous, oil-gas, pharma, power-grid, steel）存在大量独立 `?` 字符
- 损伤模式：GBK 多字节字符被错误截断为 `·?`、`定·?`、`分·?`、`概·?`
- 另外 7 个文件（coal-mining, food-beverage, discrete-manufacturing, transportation, water, final-review-report, review-report）无问题
- 编码检查器 `tools/ai-governance/check_text_encoding.py` 只检查 `\?{4,}`（连续 4 个以上），无法检测独立 `?` 和 U+FFFD

**#614 （P1, type:governance）— 治理文档重复合并：**
- 12 类重复内容分布在三层：`AGENTS.md` / `.agents/rules/` / `docs/05-ai-project-os/`
- 需为每类确定 canonical 源，非 canonical 位置改为交叉引用

### Must Have

- 7 个受损文件的 `?` 字符全部修复
- `check_text_encoding.py` 新增独立 `?` 检测，且不产生误报
- `python tools/ai-governance/check_text_encoding.py` 对 `docs/01-product/industry-plans/` 返回 0 错误
- 治理去重后，`AGENTS.md` 不再复制 `.agents/rules/` 或 `docs/05-ai-project-os/` 的内容
- `cmake --build build` + `ctest` 通过

### Must NOT Have

- 不改变文件的语义内容（编码修复为纯字形修复，不重新组织行业方案）
- 不去重 unique content（仅合并复制的内容）
- 治理去重不删除 canonical 源
- 不引入新的治理层级或目录结构

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: NO（无 C++ 测试覆盖 .md 文件）
- **Automated tests**: NO
- **Agent-Executed QA**: MANDATORY for every task

### QA Policy
- **Encoding fix verification**: `python tools/ai-governance/check_text_encoding.py` → 0 errors
- **Build**: `cmake --build build` → no errors
- **Tests**: `ctest --output-on-failure` → all pass
- **Evidence saved to**: `.omo/evidence/task-{N}/`

---

## Execution Strategy

```
Wave 1 (Foundation — Parallel):
├── Task 1: 更新 check_text_encoding.py — 新增独立 `?` + U+FFFD 检测
├── Task 2: 治理去重审计 — 识别全部 12 类重复内容的 exact 位置和 canonical 源
└── Task 3: 读取/备份全部 7 个受损 industry-plan 文件

Wave 2 (Core — Parallel):
├── Task 4-10: 修复 7 个 industry-plan 文件（每个文件独立任务，完全并行）
├── Task 11: 治理去重执行 — 替换非 canonical 位置的重复内容为交叉引用

Wave 3 (Verification — Sequential):
├── Task 12: 全量编码检查 → ENSURE 0 errors
├── Task F1: Plan Compliance Audit (oracle)
├── Task F2: Code Quality Review (unspecified-high)
├── Task F3: Real Manual QA (unspecified-high)
└── Task F4: Scope Fidelity Check (deep)
```

---

## TODOs

- [ ] 1. 更新 `check_text_encoding.py` — 新增独立 `?` 和 U+FFFD 检测

  **What to do**:
  - 在 `GARBLED_CONTENT_EXTENSIONS` 基础上，新增正则：匹配中文字符上下文中的独立 `?`（非连续 4+ 个的孤立问号）
  - 具体模式：在中文常用字（CJK Unified Ideographs U+4E00-U+9FFF）周围出现 `·?` 或 `?` 后跟中文字符
  - 将 U+FFFD `\ufffd` 的检测从 MOJIBAKE_MARKERS 提升为独立规则（匹配即报错，明确消息「replacement character U+FFFD found」）
  - 确保不误报英文问号、列表中的合法 `?`、URL 中的 `?`
  - 白名单：行末英文问号、URL query string 中的 `?`、Markdown 标题中的 `?`
  - 添加 `--path` 参数支持指定目录（以便 CI 只检查特定路径）
  - 添加 `--verbose` 参数显示详细信息
  - 运行 `python tools/ai-governance/check_text_encoding.py` 测试当前代码库，确认 0 误报

  **Must NOT do**:
  - 不改变现有 `?{4,}` 检测（保留兼容性）
  - 不删除或修改已有 MOJIBAKE_MARKERS

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 单文件 Python 修改，范围明确
  - **Skills**: 无特殊技能需求
  - **Skills Evaluated but Omitted**:
    - `coding`: 这是 Python 工具，非 C++/QML

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 2, 3)
  - **Blocks**: Task 12
  - **Blocked By**: None

  **References**:
  - `tools/ai-governance/check_text_encoding.py` — 现有编码检查器源码（121 行）
  - `tools/ai-governance/README.md` — 工具使用说明

  **Acceptance Criteria**:
  - [ ] `python tools/ai-governance/check_text_encoding.py` → 0 errors（无回归）
  - [ ] 对包含 `·?` 的测试行应报错
  - [ ] 对英文问号语句不报错

  **QA Scenarios**:
  ```
  Scenario: 工具不产生回归误报
    Tool: Bash
    Preconditions: 在 main 分支 ee77998
    Steps:
      1. Run: python tools/ai-governance/check_text_encoding.py
      2. Check return code
    Expected Result: Exit code 0, "Text encoding check passed"
    Evidence: .omo/evidence/task-1/no-regression.txt

  Scenario: 工具能检测独立 `?`
    Tool: Bash
    Preconditions: 创建临时测试文件
    Steps:
      1. echo '测试·?字符' > /tmp/test-mojibake.md
      2. python tools/ai-governance/check_text_encoding.py /tmp/test-mojibake.md
    Expected Result: Exit code 1, 报错 "standalone question mark"
    Evidence: .omo/evidence/task-1/detects-standalone-qmark.txt

  Scenario: 英文问号不误报
    Tool: Bash
    Preconditions: 创建临时测试文件
    Steps:
      1. echo 'Are you sure?' > /tmp/test-english.md
      2. python tools/ai-governance/check_text_encoding.py /tmp/test-english.md
    Expected Result: Exit code 0, no false positive
    Evidence: .omo/evidence/task-1/no-english-false-positive.txt
  ```

  **Evidence to Capture:**
  - [ ] task-1/regression-check.txt — 回归测试结果
  - [ ] task-1/mojibake-detect.txt — 编解码错误检测结果
  - [ ] task-1/english-no-false.txt — 英文问号无错误

  **Commit**: YES
  - Message: `tools(encoding): add standalone ? and U+FFFD detection to checker`
  - Files: `tools/ai-governance/check_text_encoding.py`

- [ ] 2. 治理去重审计 — 识别全部 12 类重复内容的 exact 位置和 canonical 源

  **What to do**:
  - 读取 `AGENTS.md`（198 行）、`.agents/rules/*.md`（218 行）、`docs/05-ai-project-os/*.md`（7625 行）
  - 识别全部重复段落，按以下格式记录：
    ```
    Category: 分支命名规则
    Layer A: AGENTS.md §分支（第15行）
    Layer B: .agents/rules/git-review-rules.md §分支（第5-8行）
    Layer C: docs/05-ai-project-os/ai-development-standard.md §11（第XX行）
    Canonical source: AGENTS.md
    Resolution: .agents/rules/ 改为引用 AGENTS.md; ai-development-standard 保留内容（不同粒度）
    ```
  - 已知重复类别包括但不限于：分支命名、PR 标准、审查规范、Qt/QML 规则、安全边界、Owner Gate、完成定义、PO Proxy 授权、技术栈定义、语言规则、构建命令、必须读取的文档顺序
  - 输出审计结果到 `.omo/evidence/task-2/dedup-audit.md`

  **Must NOT do**:
  - 不修改任何文件（仅审计）
  - 不删除 unique content（仅标记重复）

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 需要细致阅读 8000+ 行文档并对比三层重叠
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 3)
  - **Blocks**: Task 11
  - **Blocked By**: None

  **References**:
  - `AGENTS.md` — 根入口
  - `.agents/rules/` — 规则层
  - `docs/05-ai-project-os/` — 治理层
  - `.omo/drafts/wave3-dedup-audit.md` — 已有初步发现

  **Acceptance Criteria**:
  - [ ] 审计报告记录了每类重复的 exact 位置（文件名+行号）
  - [ ] 每类重复指定了 canonical 源
  - [ ] 每类重复指定了非 canonical 位置的修复方式（交叉引用/删除）

  **QA Scenarios**:
  ```
  Scenario: 审计结果完整
    Tool: Bash
    Preconditions: 审计报告已生成
    Steps:
      1. Read: .omo/evidence/task-2/dedup-audit.md
      2. Count categories: grep '^Category:' | wc -l
    Expected Result: ≥10 categories identified, each with canonical source
    Evidence: .omo/evidence/task-2/categories-count.txt
  ```

  **Evidence to Capture:**
  - [ ] task-2/dedup-audit.md — 完整审计结果

  **Commit**: NO

- [ ] 3. 读取/备份全部 7 个受损 industry-plan 文件

  **What to do**:
  - 读取 `docs/01-product/industry-plans/{cement,chemical,non-ferrous,oil-gas,pharma,power-grid,steel}.md`
  - 保存原始文件到 `.omo/evidence/task-3/backup/{file}.md.bak`
  - 确认每个文件中的 `?` 损伤模式（`·?` `定·?` `分·?` `概·?`）
  - 统计每个文件中的 `?` 数量作为 baseline

  **Must NOT do**:
  - 不修改任何文件

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 纯读取和备份操作

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 2)
  - **Blocks**: Tasks 4-10
  - **Blocked By**: None

  **References**:
  - `docs/01-product/industry-plans/*.md`

  **Acceptance Criteria**:
  - [ ] 7 个文件的 `.bak` 备份已保存
  - [ ] 每个文件的 `?` 数量已记录

  **QA Scenarios**:
  ```
  Scenario: 备份存在
    Tool: Bash
    Steps: ls .omo/evidence/task-3/backup/
    Expected Result: 7 .bak files present
    Evidence: .omo/evidence/task-3/backups-exist.txt
  ```

  **Evidence to Capture:**
  - [ ] task-3/backup/ — 7 个备份
  - [ ] task-3/baseline-stats.txt — 损伤统计

  **Commit**: NO

- [ ] 4. 修复 `docs/01-product/industry-plans/cement.md` 编码损伤

  **What to do**:
  - 读取 `.omo/evidence/task-3/backup/cement.md.bak` 了解原始内容
  - 修复约 269 个独立 `?` 字符（GBK→UTF-8 转换残留）
  - 损伤模式：`·?` → `·` 或正确中文字符；`定·?` → `定`+正确字符
  - 使用上下文推断原始字符。如果无法确定，保留 `·?` 并添加 TODO comment
  - 修复后运行 `python tools/ai-governance/check_text_encoding.py docs/01-product/industry-plans/cement.md` 确认 0 错误

  **Must NOT do**:
  - 不改变文件语义内容
  - 不重新组织行业方案结构
  - 不修改非 `?` 内容

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 单文件重复性修复，模式明确

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 5-11)
  - **Blocks**: Task 12
  - **Blocked By**: Task 3

  **References**:
  - `.omo/evidence/task-3/backup/cement.md.bak` — 原始备份
  - `docs/01-product/industry-plans/coal-mining.md` — 无问题文件（参考正确格式）

  **Acceptance Criteria**:
  - [ ] `python tools/ai-governance/check_text_encoding.py docs/01-product/industry-plans/cement.md` → 0 errors
  - [ ] 修复后文件长度约等于原始文件 - 269（减去已修复的 `?` 数量）

  **QA Scenarios**:
  ```
  Scenario: 编码检查通过
    Tool: Bash
    Preconditions: 文件已修复
    Steps:
      1. python tools/ai-governance/check_text_encoding.py docs/01-product/industry-plans/cement.md
    Expected Result: Exit code 0
    Evidence: .omo/evidence/task-4/encoding-check-pass.txt
  ```

  **Evidence to Capture:**
  - [ ] task-4/encoding-check-pass.txt

  **Commit**: YES (groups with 5-10)
  - Message: `docs(industry-plans): fix GBK→UTF-8 encoding residue in cement`
  - Files: `docs/01-product/industry-plans/cement.md`

- [ ] 5. 修复 `docs/01-product/industry-plans/chemical.md` 编码损伤

  **What to do**: 同上模式，约 402 个 `?` 修复。
  **Parallelization**: Wave 2, Blocks: Task 12, Blocked By: Task 3
  **Commit**: YES (groups with 4, 6-10)

- [ ] 6. 修复 `docs/01-product/industry-plans/non-ferrous.md` 编码损伤

  **What to do**: 同上模式，约 361 个 `?` 修复。
  **Parallelization**: Wave 2, Blocks: Task 12, Blocked By: Task 3
  **Commit**: YES (groups with 4-5, 7-10)

- [ ] 7. 修复 `docs/01-product/industry-plans/oil-gas.md` 编码损伤

  **What to do**: 同上模式，约 678 个 `?` 修复。
  **Parallelization**: Wave 2, Blocks: Task 12, Blocked By: Task 3
  **Commit**: YES (groups with 4-6, 8-10)

- [ ] 8. 修复 `docs/01-product/industry-plans/pharma.md` 编码损伤

  **What to do**: 同上模式，约 294 个 `?` 修复。
  **Parallelization**: Wave 2, Blocks: Task 12, Blocked By: Task 3
  **Commit**: YES (groups with 4-7, 9-10)

- [ ] 9. 修复 `docs/01-product/industry-plans/power-grid.md` 编码损伤

  **What to do**: 同上模式，约 370 个 `?` 修复。
  **Parallelization**: Wave 2, Blocks: Task 12, Blocked By: Task 3
  **Commit**: YES (groups with 4-8, 10)

- [ ] 10. 修复 `docs/01-product/industry-plans/steel.md` 编码损伤

  **What to do**: 同上模式，约 472 个 `?` 修复。
  **Parallelization**: Wave 2, Blocks: Task 12, Blocked By: Task 3
  **Commit**: YES (groups with 4-9)

- [ ] 11. 治理去重执行 — 替换非 canonical 位置的重复内容为交叉引用

  **What to do**:
  - 根据 Task 2 的审计结果，逐类修复：
    1. **分支命名规则**：`AGENTS.md` 保留（canonical），`.agents/rules/git-review-rules.md` 改为引用 AGENTS.md
    2. **PR 标准**：`AGENTS.md` 保留，`.agents/rules/git-review-rules.md` 去重
    3. **Qt/QML 规则**：`AGENTS.md` 保留（紧凑），`.agents/rules/qt-cmake-qml-rules.md` 引用
    4. **安全边界**：`AGENTS.md` 保留（紧凑），`.agents/rules/security-rules.md` 引用
    5. **Owner Gate**：`AGENTS.md` 保留，`docs/05-ai-project-os/` 引用
    6. **完成定义**：`AGENTS.md` 保留，其他位置引用
    7. **技术栈定义**：`AGENTS.md` 保留，`docs/05-ai-project-os/` 引用
    8. **语言规则**：`AGENTS.md` 保留，其他位置引用
    9. **构建命令**：`AGENTS.md` 保留
    10. **必须读取的文档顺序**：`AGENTS.md` 保留
  - 对于每个非 canonical 位置：
    - 删除重复的详细内容
    - 替换为：`详见 \`AGENTS.md\` §[章节名]` 或 `详见 \`docs/05-ai-project-os/[file]\``
  - 更新 `.agents/rules/git-review-rules.md` 精简为仅保留 unique content
  - 修复完成后运行 `python tools/ai-governance/check_text_encoding.py` 确认无编码错误

  **Must NOT do**:
  - 不删除 canonical 源
  - 不修改 unique content 部分
  - 不改变 AGENTS.md 的结构
  - 不引入新的治理层级

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 需要跨文件精确修改，且不能破坏文档结构
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 4-10)
  - **Blocks**: Task 12
  - **Blocked By**: Task 2

  **References**:
  - `.omo/evidence/task-2/dedup-audit.md` — 审计结果

  **Acceptance Criteria**:
  - [ ] 每个非 canonical 位置的内容已替换为交叉引用或删除
  - [ ] `AGENTS.md` 不再复制 `.agents/rules/` 或 `docs/05-ai-project-os/` 的内容
  - [ ] `python tools/ai-governance/check_text_encoding.py` → 0 errors（无回归）

  **QA Scenarios**:
  ```
  Scenario: 去重验证
    Tool: Bash
    Preconditions: 治理去重已执行
    Steps:
      1. grep '分支命名' AGENTS.md | head -5
      2. grep '分支命名' .agents/rules/git-review-rules.md | head -5
    Expected Result: AGENTS.md 保留分支规则内容，.agents/rules 改为引用
    Evidence: .omo/evidence/task-11/dedup-verify.txt
  ```

  **Evidence to Capture:**
  - [ ] task-11/dedup-verify.txt

  **Commit**: YES
  - Message: `docs(governance): deduplicate 12 content categories across AGENTS.md/.agents/docs/05`
  - Files: `AGENTS.md .agents/rules/git-review-rules.md .agents/rules/security-rules.md .agents/rules/qt-cmake-qml-rules.md`

- [ ] 12. 全量编码检查 + 构建验证

  **What to do**:
  - 运行 `python tools/ai-governance/check_text_encoding.py` 检查全部文件
  - 运行 `cmake --build build` 确认构建无错误
  - 运行 `cd build && ctest --output-on-failure` 确认测试通过
  - 将结果保存到 `.omo/evidence/task-12/`

  **Must NOT do**:
  - 不修改任何文件

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 纯验证任务

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 3 (sequential after all Wave 2 tasks)
  - **Blocks**: F1-F4
  - **Blocked By**: Tasks 4-11

  **References**: 无

  **Acceptance Criteria**:
  - [ ] `python tools/ai-governance/check_text_encoding.py` → exit 0
  - [ ] `cmake --build build` → no errors
  - [ ] `cd build && ctest --output-on-failure` → 100% pass

  **QA Scenarios**:
  ```
  Scenario: Full encoding check
    Tool: Bash
    Steps: python tools/ai-governance/check_text_encoding.py
    Expected Result: Exit 0
    Evidence: .omo/evidence/task-12/encoding-final.txt

  Scenario: Build + tests
    Tool: Bash
    Steps: cmake --build build && cd build && ctest
    Expected Result: Build ok, 26/26 tests pass
    Evidence: .omo/evidence/task-12/build-test.txt
  ```

  **Evidence to Capture:**
  - [ ] task-12/encoding-final.txt
  - [ ] task-12/build-test.txt

  **Commit**: NO

---

## Final Verification Wave

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. Verify: 7 files fixed, encoding checker updated, governance dedup complete. Check evidence files exist. Compare deliverables against plan.
  Output: `Must Have [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-high`
  Review `check_text_encoding.py` changes for false-positive risk. Review .md fix quality (no lost or corrupted characters). Check for `as any`/`@ts-ignore`, empty catches, console.log in prod.
  Output: `Encoding checker [PASS/FAIL] | Fix quality [PASS/FAIL] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high`
  Run `python tools/ai-governance/check_text_encoding.py` from scratch. Verify 0 encoding errors. Run `cmake --build build` + `ctest --output-on-failure`. Collect evidence.
  Output: `Encoding check [PASS/FAIL] | Build [PASS/FAIL] | Tests [N/N pass] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do" → read actual diff. Verify only the 7 industry-plan files were changed (encoding fix); verify governance dedup didn't delete canonical content.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

- **Task 1**: `tools(encoding): add standalone ? and U+FFFD detection to checker` — `tools/ai-governance/check_text_encoding.py`
- **Tasks 4-10**: `docs(industry-plans): fix GBK→UTF-8 encoding residue in {file}` — `docs/01-product/industry-plans/{file}.md`
- **Task 11**: `docs(governance): deduplicate 12 content categories across AGENTS.md/.agents/docs/05` — `AGENTS.md .agents/rules/ docs/05-ai-project-os/`

---

## Success Criteria

### Verification Commands
```bash
python tools/ai-governance/check_text_encoding.py  # Expected: "Text encoding check passed. Checked N files."
cmake --build build  # Expected: no errors
cd build && ctest --output-on-failure  # Expected: 100% tests passed
```

### Final Checklist
- [ ] All 7 industry-plan files fixed
- [ ] `check_text_encoding.py` detects standalone `?` in Chinese text context
- [ ] Encoding check passes on full `docs/` directory
- [ ] Governance dedup: 12 content categories canonical-sourced + cross-referenced
- [ ] `AGENTS.md` no longer duplicates `.agents/` or `docs/05-ai-project-os/` content
- [ ] Build + all tests pass
