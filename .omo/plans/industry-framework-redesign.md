# 行业框架重新设计

## TL;DR

> **Quick Summary**: 基于 GB/T 4754-2017 国民经济行业分类标准，重新设计 Huayan 三层场景框架的行业层。纠正当前框架中「能源管理/安防(视频)」被错误归类为行业、「工厂」过于笼统、P1 优先级定义矛盾、缺少真实 SCADA 行业等系统性问题。
>
> **Deliverables**:
> - 修正后的 `scenario-three-tier-framework.md`（行业表、平台能力、路线图三处修改）
> - 对齐后的 `mining-industry-strategy.md`（P1 定义统一）
> - 更新的 `examples/projects/industry/README.md`
> - 调整后的目录结构（factory → discrete-manufacturing/ 等）
>
> **Estimated Effort**: Short（6-8 个原子任务）
> **Parallel Execution**: YES - 3 waves
> **Critical Path**: Wave 1（文档）→ Wave 2（目录）→ Wave 3（验证）

---

## Context

### Original Request

用户要求重新审视行业框架划分，基于真实社会现实（GB/T 4754-2017 标准）、真实行业信息，不允许出现错误。

### Evidence Sources

- **GB/T 4754-2017 国民经济行业分类** — 国家统计局官方标准（std.samr.gov.cn 已验证大类 B/C/D 门类）
- **行业标准代码** — 国家标准化平台 76 个行业标准代码（MT=煤炭、YB=黑色冶金、HG=化工、DL=电力、SH=石油化工、YS=有色金属、JC=建材、YY=医药等）
- **现有代码库验证** — 实际核查 examples/projects/industry/ 下 10 个目录、每个子场景 README

### Interview Summary

**Key Decisions**:
- 「能源管理」和「安防(视频)」→ 移出行业层，放入平台能力层
- factory/（生产线）→ 明确为「离散制造」，与流程工业区分
- P1 统一为 钢铁 + 电力（替代原来矛盾的「能源管理+钢铁」vs「能源+重工」）
- 补充 P3 占位行业：有色金属(C32)、建材/水泥(C30)、制药(C27)、食品饮料(C14/C15)

---

## Work Objectives

### Core Objective
基于 GB/T 4754-2017 官方标准，修正 Huayan 行业层框架，使其与实际工业分类对齐。

### Concrete Deliverables
1. `docs/01-product/scenario-three-tier-framework.md` — 行业表修正、平台能力补充、路线图对齐
2. `docs/01-product/mining-industry-strategy.md` — P1 定义统一
3. `examples/projects/industry/README.md` — 目录描述更新
4. 目录结构调整（factory/ → discrete-manufacturing/ 等）

### Must Have
- 行业表必须基于 GB/T 4754-2017 分类，禁止虚构分类
- 能源管理和安防(视频)必须移出行业层
- P1 在两个文档中必须一致（钢铁+电力）
- 流程工业与离散制造必须分节表述
- P3 占位行业必须列出

### Must NOT Have (Guardrails)
- 不新写行业子场景内容（不创建新的.hy/.qml文件）
- 不删除任何现有代码（energy-management/ 和 security/ 目录保留内容，仅调整位置或标注）
- 不改动平台能力层的实质内容（仅增加能源管理描述）
- 不改动部署层
- 不修改 archive 目录文档

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: NO（Python 编码检查工具可用）
- **Automated tests**: None（纯文档变更）
- **Framework**: None needed

### QA Policy
每个任务配置 Agent-Executed 验证场景。文档类任务使用 grep/文件存在性验证，目录类任务使用 ls/Test-Path 验证。

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — document corrections, 高度并行):
├── Task 1: 框架文档 - 行业表重写 + 流程/离散分节 + 移除能源管理/安防
├── Task 2: 框架文档 - 平台能力层增加「能源数据采集能力」
├── Task 3: 框架文档 - 路线图对齐 + P1定义修正
├── Task 4: mining-industry-strategy.md P1 定义对齐
└── Task 5: industry/README.md 更新

Wave 2 (After Wave 1 — directory adjustments):
├── Task 6: 目录结构调整（factory → discrete-manufacturing）
├── Task 7: 目录结构调整（energy-management → platform/ 标注）
└── Task 8: 新增 P3 占位目录

Wave FINAL (Parallel verification):
├── F1: 合规审计 — 检查 Must Have/Must Not Have
├── F2: 质量审查 — 检查格式、一致性
├── F3: 验证执行 — 运行编码检查
└── F4: 范围审查 — 检查无超范围变更
```

---

## TODOs

- [x] 1. **框架文档 - 行业表重写 + 流程/离散分节**

  **What to do**:
  - 重写 `docs/01-product/scenario-three-tier-framework.md` 第 1 节「行业层」：
    - **1.1 总览表**（L93-103）：
      - 删除「能源管理（P1）」行
      - 删除「安防(视频)（P2）」行
      - 将「电力(配电)（P2）」改为「电力（P1）」
      - 新增「离散制造（P2）」行
      - 新增 P3 占位行：「有色金属 / 建材(水泥) / 制药 / 食品饮料（P3）」
      - 更新表格注脚说明更正依据（引用GB/T 4754）
    - **1.1 有效目录列表**（L105-114）：更新为 10 个实际目录（加 chemical, steel, water, transportation）
    - **新增 1.x 流程工业 vs 离散制造**：在 1.2 之前插入一节，解释流程工业和离散制造的根本区别
    - **1.3 P1: 能源管理** → 整节重写为「1.3 P1: 电力」
    - **1.5 P2: 其他行业** → 更新为：化工(P2)、水务(P2)、交通-隧道(P2)、离散制造(P2)
    - **新增 1.6 P3: 待扩展行业** → 列出有色金属(C32)、建材水泥(C30)、制药(C27)、食品饮料(C14/C15)

  **References**:
  - GB/T 4754-2017 大类 B/D/C 门类（来自 std.samr.gov.cn 官方分类）
  - 行业标准代码：MT=煤炭、YB=黑色冶金、DL=电力、HG=化工、SH=石油化工、YS=有色金属、JC=建材、YY=医药

  **QA Scenarios**:
  - grep "能源管理.*P1\|安防.*P2" → 不应在行业表出现
  - grep "离散制造.*P2" → 存在
  - grep "电力.*P1" → 存在
  - grep "流程工业" → 存在

- [x] 2. **框架文档 - 平台能力层增加「能源数据采集能力」**

  **What to do**:
  - 在 2.6 平台能力表（L262-270）新增行：「能源数据采集与展示」
  - 在 2.6 或新增 2.7 写说明：能源管理不是行业（GB/T 4754 中不存在），而是跨行业的平台数据维度

  **QA Scenarios**:
  - grep "能源数据采集" scenario-three-tier-framework.md → 在平台能力层中存在

- [x] 3. **框架文档 - 路线图对齐 + P1定义修正**

  **What to do**:
  - 4.1 版本表（L294-302）：V1.1.0.0 行业层增加「电力场景验证」
  - 文档头部注释增加本次更正依据

  **QA Scenarios**:
  - grep -A5 "V1.1" scenario-three-tier-framework.md → 行业层包含"电力"

- [x] 4. **mining-industry-strategy.md P1 定义对齐**

  **What to do**:
  - L9-12：P1 从「能源 / 重工」改为「电力 / 钢铁」
  - 增加注释说明已与框架文档统一

  **QA Scenarios**:
  - grep -A2 "P1" mining-industry-strategy.md → 显示"电力 / 钢铁"

- [x] 5. **industry/README.md 更新**

  **What to do**:
  - 在目录结构图中标注 energy-management/ 和 security/ 已移入平台能力层
  - 增加流程/离散区分说明
  - 增加 P3 占位提示

  **QA Scenarios**:
  - grep "移入\|平台能力" industry/README.md → 包含说明

- [x] 6. **目录结构调整 — factory/ 重命名为 discrete-manufacturing/**

  **What to do**:
  - 在 Windows/macOS/Linux 上，区分大小写的重命名需要分两步：
    - `git mv factory discrete-manufacturing` 或使用 `Move-Item factory discrete-manufacturing` 后 `git add -A`
  - **但先确认**：`factory/production-line/README.md` 中是否引用了 `factory` 路径。如有引用，同步更新
  - 更新后所有文档中对 `examples/projects/industry/factory/` 的引用改为 `discrete-manufacturing/`
  
  **Critical note**: Git 对纯大小写不敏感的重命名需要特殊处理。`factory` → `discrete-manufacturing` 是完整的名称变更，不会遇到大小写问题。

  **Must NOT do**:
  - 不改动 production-line/ 目录下的 README.md 和 checklist.md 内容（仅调整路径）
  - 不删除任何现有文件
  
  **References**:
  - `examples/projects/industry/factory/production-line/README.md`
  - `examples/projects/industry/factory/production-line/checklist.md`
  
  **QA Scenarios**:
  ```
  Scenario: 验证目录已重命名
    Tool: Bash (Test-Path)
    Steps:
      1. Test-Path "examples/projects/industry/discrete-manufacturing/production-line/README.md"
    Expected Result: True
  ```

- [x] 7. **目录结构调整 — energy-management/ 和 security/ 移入平台能力目录**

  **What to do**:
  - 创建新目录 `examples/projects/platform-capabilities/`
  - `git mv examples/projects/industry/energy-management/ examples/projects/platform-capabilities/energy-management/`
  - `git mv examples/projects/industry/security/ examples/projects/platform-capabilities/security/`
  - 在 industry/README.md 中删除这两个目录的行业引用
  - 在 platform-capabilities/ 下创建 README.md 说明：这些是跨行业平台能力，不是行业垂直
  
  **Must NOT do**:
  - 不删除任何文件内容（仅移动位置）
  - 不修改被移动目录下的 README.md 内容（可选添加注释说明新位置）
  
  **References**:
  - `examples/projects/industry/energy-management/`
  - `examples/projects/industry/security/`
  
  **QA Scenarios**:
  ```
  Scenario: 验证目录已移动
    Tool: Bash (Test-Path)
    Steps:
      1. Test-Path "examples/projects/platform-capabilities/energy-management/energy-dashboard/README.md"
      2. Test-Path "examples/projects/platform-capabilities/security/video-surveillance/README.md"
      3. Test-Path "examples/projects/industry/energy-management/"
    Expected Result: 1=True, 2=True, 3=False
  ```

- [x] 8. **新增 P3 占位目录**

  **What to do**:
  - 在 `examples/projects/industry/` 下创建 P3 占位目录：
    - `non-ferrous-metals/`（有色金属 C32）— 创建 `README.md` 注明 P3
    - `building-materials-cement/`（建材水泥 C30）— 创建 `README.md` 注明 P3
    - `pharmaceutical/`（制药 C27）— 创建 `README.md` 注明 P3
    - `food-beverage/`（食品饮料 C14/C15）— 创建 `README.md` 注明 P3
  - 每个 README.md 格式：行业名称、GB/T 4754 代码、P3 占位说明、子场景参考（可选）
  
  **Must NOT do**:
  - 不在 P3 目录中创建 checklist.md 或资产目录
  - 不编写子场景具体定义（仅做占位）
  
  **References**:
  - 其他 P2 目录的 README.md 格式作为模板
  
  **QA Scenarios**:
  ```
  Scenario: 验证 P3 目录已创建
    Tool: Bash (Test-Path)
    Steps:
      1. foreach ($dir in @("non-ferrous-metals","building-materials-cement","pharmaceutical","food-beverage")) { Test-Path "examples/projects/industry/$dir/README.md" }
    Expected Result: 全部为 True
  ```

---

## Final Verification Wave

> 4 个验证任务并行运行。全部通过后提交给用户获取最终确认。

- [x] F1. **合规审计 — Plan Compliance Audit** — `oracle`
  逐项检查 Must Have：行业表基于GB/T 4754、能源管理/安防移出行业层、P1=钢铁+电力一致、流程/离散分节、P3占位存在。逐项检查 Must NOT Have：无新子场景创建、无删除现有代码、无修改archive。
  输出: `Must Have [N/N] | Must NOT Have [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **质量审查 — Code Quality Review** — `unspecified-high`
  检查所有文档变更：格式一致性（Markdown 表格对齐）、术语一致性（GB/T 4754 行业名称拼写）、无冲突新旧并存（新旧 P1 定义不应同时出现）、无事实错误（行业代码正确）
  输出: `Format [PASS/FAIL] | Terminology [PASS/FAIL] | Conflicts [CLEAN/ISSUES] | VERDICT`

- [x] F3. **验证执行 — Local Validation** — `quick`
  运行 `python tools/ai-governance/check_text_encoding.py` 检查文档编码
  执行 F1-F4 中每个 QA Scenario 的 grep/Test-Path 命令
  输出: `Encoding Check [PASS/FAIL] | QA Scenarios [N/N pass] | VERDICT`

- [x] F4. **范围审查 — Scope Fidelity Check** — `deep`
  对比 diff：
  - 每个变更在 "Must Have" 列表中吗？
  - 超出 "Must NOT Have" 限制的变更？检查是否修改了非计划中的文件
  - 检查是否跨任务污染（Task N 改了 Task M 的文件）
  输出: `Tasks [N/N compliant] | Contamination [CLEAN/ISSUES] | VERDICT`

---

## Commit Strategy

| 任务 | Commit | 说明 |
|------|--------|------|
| 1-3 (框架文档) | 1 commit | `docs(core): fix industry framework based on GB/T 4754-2017` |
| 4-5 (策略对齐) | 1 commit | `docs: align P1 priority and industry README with framework` |
| 6-8 (目录调整) | 1 commit | `refactor(industry): restructure directories per corrected framework` |

---

## Success Criteria

### Verification Commands
```bash
# 验证行业表变更
python tools/ai-governance/check_text_encoding.py

# 验证目录结构
Test-Path examples/projects/industry/discrete-manufacturing/production-line/README.md
Test-Path examples/projects/platform-capabilities/energy-management/energy-dashboard/README.md
Test-Path examples/projects/industry/non-ferrous-metals/README.md

# 验证文档一致性
grep -n "P1" docs/01-product/scenario-three-tier-framework.md
grep -n "P1" docs/01-product/mining-industry-strategy.md
```

### Final Checklist
- [ ] 行业表：基于 GB/T 4754，无虚构分类
- [ ] 能源管理/安防已移出行业层
- [ ] P1 在两份文档中一致（钢铁+电力）
- [ ] 流程工业 vs 离散制造已区分
- [ ] P3 占位行业已列出
- [ ] 目录结构已调整
- [ ] 编码检查通过
- [ ] 无超出范围的变更