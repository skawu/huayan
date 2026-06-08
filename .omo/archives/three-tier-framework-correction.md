# 三层框架行业/场景统一修正计划

## TL;DR

> **Quick Summary**: 修正三层场景框架文档与实际目录的不一致，统一多文档间的行业优先级定义，补充缺失目录，更新路线图，添加P3占位行业。
>
> **Deliverables**:
> - 修正 `scenario-three-tier-framework.md` 行业表（缺4个行业）
> - 统一 `mining-industry-strategy.md` 与框架文档的优先级定义
> - 创建 `steel/production-line/` 骨架目录
> - 更新 `examples/projects/industry/README.md`
> - 明确 silo-storage 行业归属
> - 更新 TrendService 路线图状态
> - 添加 P3 占位行业（建材/有色金属/数据中心/市政）
> - 增加场景成熟度阶段说明
>
> **Estimated Effort**: Quick（纯文档+目录操作）
> **Parallel Execution**: YES - 3 waves
> **Critical Path**: 无严格依赖，大部分任务可并行

---

## Context

### Original Request
审查三层框架的行业/场景划分是否合理，需要补充或校正什么。

### Interview Summary
**发现8个问题**：
1. 框架文档行业表缺4个行业（factory/ chemical/ water/ transportation）
2. 多文档间 P1 优先级不一致（框架文档=钢铁，mining-strategy=重工）
3. 钢铁 FM-01 产线监控目录缺失
4. 煤矿 CM-01/02/07 无场景原型
5. silo-storage 行业归属模糊
6. TrendService 路线图状态与实际脱节
7. 缺少 P3 占位行业
8. 场景定义与当前交付形态有差距

### Metis Review
- 确认所有8个问题
- 补充：MemoryTrendService 代码存在+单元测试通过，但未 Runtime 集成
- 补充：框架文档缺4个行业（非1个），CM-04/05/06 仅骨架
- 建议：同时更新 `examples/projects/industry/README.md` 和 `mining-industry-strategy.md`
- 风险提示：范围蔓延（P3目录内容过多）、TrendService状态争议

---

## Work Objectives

### Core Objective
一次性修正三层框架所有文档与实际目录的不一致，统一行业分类与优先级定义。

### Concrete Deliverables
- [ ] `docs/01-product/scenario-three-tier-framework.md` 修正版
- [ ] `docs/01-product/mining-industry-strategy.md` 修正版
- [ ] `examples/projects/industry/README.md` 修正版
- [ ] `examples/projects/industry/steel/production-line/README.md` 新建
- [ ] P3 占位目录（README.md only）

### Must Have
- 框架文档行业表与实际10个目录完全一致
- P1 优先级在框架文档和 mining-strategy 中统一
- 所有新建目录至少包含 README.md

### Must NOT Have (Guardrails)
- 不实现任何新的场景内容（CM-01/02/07 场景不在此计划）
- 不修改任何 .hy/.qml/.cpp/.h 文件
- 不修改 archive/ 文档
- P3 目录不包含 checklist.md 或资产文件
- 不重构三层框架结构
- 不修改 version roadmap 的版本号本身

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** - ALL verification is agent-executed.

### Test Decision
- **Infrastructure exists**: YES
- **Automated tests**: None（纯文档操作，无需单元测试）
- **Framework**: check_text_encoding.py

### QA Policy
- 文档内容验证：grep/read 验证关键字段
- 目录验证：ls 确认存在
- 编码检查：python check_text_encoding.py

---

## Execution Strategy

```
Wave 1 (Document corrections - MAX PARALLEL):
├── Task 1: Fix framework doc industry table + priorities
├── Task 2: Fix mining-industry-strategy.md priorities
├── Task 3: Update industry/README.md + add P3 entries
├── Task 4: Add scenario maturity clarification to framework doc
└── Task 5: Update TrendService roadmap status in framework doc

Wave 2 (Directory scaffolds):
├── Task 6: Create steel/production-line/ skeleton
├── Task 7: Create P3 placeholder directories (4 dirs)
└── Task 8: Clarify silo-storage industry belonging

Wave FINAL (Verification):
├── Task F1: Verify doc-directory consistency
├── Task F2: Run text encoding check
└── Task F3: Verify no source files modified
```

---

## TODOs

- [ ] 1. 修正 scenario-three-tier-framework.md 行业表

  **What to do**:
  - 在§1.1 行业表中增加 factory/（工厂·产线监控），补充 chemical/ water/ transportation 的行
  - 对齐实际目录 `examples/projects/industry/` 的10个行业
  - 同步更新§1.1 的"当前有效目录"部分，增加 steel/ chemical/ water/ transportation/
  - 在§1.3 钢铁中确认 FM-01 位置（是否归入钢铁还是 factory/ 下）
  - 修正框架文档 P1 定义与 mining-industry-strategy.md 统一

  **Decisions Applied**:
  - P1 统一为：能源管理 + 重工（钢铁+工厂制造），重工为钢铁与工厂的集合标签
  - 钢铁 FM-01 产线监控 → 归入 `steel/production-line/`（钢铁下独立的子场景）

  **Must NOT do**:
  - 不改变版本号或路线图整体结构
  - 不删除现有内容

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 1, blocks tasks 2-4

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md` - 目标文档，完整阅读
  - `examples/projects/industry/README.md` - 行业目录的事实源
  - `docs/01-product/mining-industry-strategy.md` - 需要对齐的优先级定义

  **QA Scenarios**:
  ```
  Scenario: Verify industry table has 10 rows
    Tool: Bash (grep)
    Steps: grep "P[012]|" docs/01-product/scenario-three-tier-framework.md | grep "|" | wc -l
    Expected: 10+ rows (header + 10 industries)
    Evidence: .omo/evidence/task-1-industry-count.txt

  Scenario: Verify all 10 industries mentioned
    Tool: Bash (grep -c for each industry)
    Steps: grep "煤矿|能源管理|钢铁|电力|油气|化工|水务|安防|交通|工厂" docs/01-product/scenario-three-tier-framework.md
    Expected: All 10 found
    Evidence: .omo/evidence/task-1-industry-names.txt
  ```

  **Commit**: YES (groups with 2-4)
  - Message: `docs(framework): align industry table with actual directory structure`

- [ ] 2. 修正 mining-industry-strategy.md 优先级定义

  **What to do**:
  - 将 P1 "重工" 改为与框架文档一致的分类（钢铁 + 工厂/重工）
  - 明确 P1/P2 边界与框架文档统一
  - 保持"P0 煤矿优先"核心原则不变

  **Must NOT do**:
  - 不弱化煤矿优先级
  - 不删除视频融合方向

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 1, blocked by task 1

  **References**:
  - `docs/01-product/mining-industry-strategy.md` - 目标文档
  - `docs/01-product/scenario-three-tier-framework.md` - 对齐源

  **QA Scenarios**:
  ```
  Scenario: Verify P1 definition matches framework doc
    Tool: Bash (grep)
    Steps: grep "P1" docs/01-product/mining-industry-strategy.md
    Expected: P1 definition consistent with framework doc
    Evidence: .omo/evidence/task-2-p1-alignment.txt
  ```

  **Commit**: YES (with 1)

- [ ] 3. 更新 examples/projects/industry/README.md

  **What to do**:
  - 确认该文件已正确列出10个行业目录
  - 在目录树中增加 P3 占位行业（cement/ non-ferrous/ data-center/ municipal/）
  - 添加 P3 占位说明文字

  **Must NOT do**:
  - 不修改现有行业的描述

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 1, blocked by task 1

  **References**:
  - `examples/projects/industry/README.md` - 目标文档
  - 框架文档修正版 - 对齐版本

  **QA Scenarios**:
  ```
  Scenario: Verify P3 placeholder entries
    Tool: Bash (grep)
    Steps: grep "cement|non-ferrous|data-center|municipal" examples/projects/industry/README.md
    Expected: All 4 P3 entries present
    Evidence: .omo/evidence/task-3-p3-entries.txt
  ```

  **Commit**: YES (with 1, 2)

- [ ] 4. 添加场景成熟度阶段说明

  **What to do**:
  - 在框架文档中增加场景成熟度阶段定义：
    - 骨架目录（README.md + checklist.md）
    - 可运行场景（.hy 文件 + Runtime 验证通过）
    - 完整场景（工程模型 + 数据流 + 事件流 + Runtime 表达 + 交付物）
  - 为每个行业标注当前成熟度阶段

  **Recommended Agent Profile**: `writing`
  **Parallelization**: Wave 1, blocked by task 1

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md` §4.3 场景资产结构

  **QA Scenarios**:
  ```
  Scenario: Verify maturity stages defined
    Tool: Bash (grep)
    Steps: grep "成熟度|骨架|可运行|完整场景" docs/01-product/scenario-three-tier-framework.md
    Expected: Maturity section present with 3 stages
    Evidence: .omo/evidence/task-4-maturity.txt
  ```

  **Commit**: YES (with 1-3)

- [ ] 5. 更新 TrendService 路线图状态

  **What to do**:
  - 在框架文档§2.6 中将 TrendService 从 "V1.1 目标" 改为：
    "MemoryTrendService 已实现(V0.1，单元测试通过)，Runtime 集成待 V1.1"
  - 在§4.1 版本对应表中增加 V1.0 TrendService 状态标注

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 1, blocked by task 1

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md` §2.6
  - `shared/core/services/impl/tests/` - 确认 MemoryTrendService 测试

  **QA Scenarios**:
  ```
  Scenario: Verify TrendService status updated
    Tool: Bash (grep)
    Steps: grep "TrendService\|Trend" docs/01-product/scenario-three-tier-framework.md
    Expected: No longer says "V1.1 目标" alone; mentions MemoryTrendService
    Evidence: .omo/evidence/task-5-trend-status.txt
  ```

  **Commit**: YES (with 4)

- [ ] 6. 创建 steel/production-line/ 骨架目录

  **What to do**:
  - 创建 `examples/projects/industry/steel/production-line/README.md`
  - 内容包含：场景说明、Tags清单、页面边界定义
  - 参照 steel/rolling-monitoring/README.md 的格式
  - 不创建 checklist.md（当前仅做目录占位）

  **Must NOT do**:
  - 不创建 checklist.md
  - 不创建 .hy 文件
  - 不创建 assets/ 或 docs/ 子目录

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 2, blocked by task 1（确定钢铁分类）

  **References**:
  - `examples/projects/industry/steel/rolling-monitoring/README.md` - 格式参照
  - `docs/01-product/scenario-three-tier-framework.md` §1.4 - FM-01 定义

  **QA Scenarios**:
  ```
  Scenario: Verify new directory exists
    Tool: Bash (Test-Path)
    Steps: Test-Path "examples/projects/industry/steel/production-line/README.md"
    Expected: True
    Evidence: .omo/evidence/task-6-steel-dir.txt
  ```

  **Commit**: YES (with 7, 8)

- [ ] 7. 创建 P3 占位目录（4个）

  **What to do**:
  - 创建以下目录，每个包含 README.md（场景说明+行业描述）：
    - `examples/projects/industry/cement/rotary-kiln/README.md`
    - `examples/projects/industry/non-ferrous/electrolysis/README.md`
    - `examples/projects/industry/data-center/environment/README.md`
    - `examples/projects/industry/municipal/infrastructure/README.md`

  **Must NOT do**:
  - 不创建 checklist.md
  - 不创建 .hy 或 .qml 文件
  - README.md 仅限1页简要说明

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 2, parallel with 6, 8

  **References**:
  - 竞品分析报告中的行业覆盖范围
  - 框架文档 P3 章节定义

  **QA Scenarios**:
  ```
  Scenario: Verify 4 P3 directories exist
    Tool: Bash (Test-Path each)
    Steps: Test-Path each of the 4 README.md files
    Expected: All 4 True
    Evidence: .omo/evidence/task-7-p3-dirs.txt
  ```

  **Commit**: YES (with 6, 8)

- [ ] 8. 明确 silo-storage 行业归属

  **What to do**:
  - 在框架文档中确认 silo-storage 归入 `factory/production-line`（料仓常见于工厂产线）
  - 在框架文档附录中注明料仓归属于工厂行业
  - 在框架文档附录中注明归属
  - 更新 `examples/projects/v1/silo-storage/` 目录的说明（如有）

  **Must NOT do**:
  - 不移动或重命名 silo-storage 的 .hy 文件

  **Recommended Agent Profile**: `quick`
  **Parallelization**: Wave 2, blocked by task 1

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md` 附录A
  - `examples/projects/v1/silo-storage/`

  **QA Scenarios**:
  ```
  Scenario: Verify silo-storage industry stated
    Tool: Bash (grep)
    Steps: grep "silo-storage\|料仓" docs/01-product/scenario-three-tier-framework.md
    Expected: Clear industry belonging stated
    Evidence: .omo/evidence/task-8-silo.txt
  ```

  **Commit**: YES (with 6, 7)

---

## Final Verification Wave

- [ ] F1. 文档-目录一致性审计 — `oracle`
  读框架文档行业表，对照 `ls examples/projects/industry/` 逐行比对。
  输出: `Industries [N/N match] | VERDICT`

- [ ] F2. 编码检查 — `quick`
  `python tools/ai-governance/check_text_encoding.py`
  输出: `PASS/FAIL`

- [ ] F3. 源文件未修改审计 — `quick`
  `git diff --name-only --diff-filter=ACMR` 检查是否有 .hy/.qml/.cpp/.h 被修改。
  输出: `Clean/[Violation list] | VERDICT`

---

## Commit Strategy

- **1-5**: `docs(framework): align industry table, priorities, roadmap with actual directory structure`
- **6-8**: `docs(industry): add steel production-line skeleton, P3 placeholder dirs, clarify silo-storage`

---

## Success Criteria

### Final Checklist
- [ ] 框架文档行业表 = 10个行业，与实际目录完全对齐
- [ ] mining-industry-strategy.md 优先级与框架文档统一
- [ ] steel/production-line/README.md 创建
- [ ] 4个P3占位目录创建完成
- [ ] silo-storage 行业归属明确
- [ ] TrendService 路线图状态更新
- [ ] 场景成熟度阶段说明已添加
- [ ] 编码检查通过
- [ ] 无 .hy/.qml/.cpp/.h 文件被修改