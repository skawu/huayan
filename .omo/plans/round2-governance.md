# Round 2: 治理与安全基线完成

## TL;DR

> **Quick Summary**: 完成 5 个治理/安全 Issue 的收口工作。Metis + Oracle 双重验证发现其中 4 个 Issue（#278、#284、#349、#348）已存在成熟的文档/脚本。实际工作量远小于初始假设。 
>
> **Deliverables**:
> - 修复 `scripts/ai/notify_wecom_owner_gate.py` 中的跨平台时间 bug（1 行代码改动）
> - 验证并提升 `atomic-task-gate.md` 文档状态，关闭 #284
> - 验证并提升 `data-components-security-baseline.md` 文档状态，关闭 #349
> - 补充/完善 `runtime-external-access-boundary.md`（添加交叉引用），关闭 #348
> - 新建 `docs/05-ai-project-os/risk-register.md`（≥10 项已知风险），关闭 #281
>
> **Estimated Effort**: Short（~2-3 小时执行时间）
> **Parallel Execution**: YES — 2 个 Wave
> **Critical Path**: Wave 1 全部完成 → Wave 2 → 验证

---

## Context

### Original Request
用户授权 PO Proxy 全权安排新任务（"新任务你自己安排"）。上一轮已完成 V0.1.0.0 Release Gate 全部 10 项 + Round 1 产品开发（#274、#275、#345、#350）。

### Interview Summary
**Key Discussions**:
- PO Proxy 全权委托：优先级自定、自动继续、自动标记完成
- Round 2 = 补全治理/安全基线的 5 个 open Issue

**Metis Review** (关键发现):
- **#278**: 脚本已存在，dry-run/env-var/fallback 已实现。唯一代码缺陷：`os.popen('date /T 2>nul || date')` 跨平台兼容问题。deepseek-tui.md §17 已包含本地通知文档。
- **#284**: `atomic-task-gate.md`（454 行，34 节）已覆盖全部要求。需状态提升后关闭。
- **#349**: `data-components-security-baseline.md`（275 行）已引用 #349。需状态提升后关闭。
- **#348**: `runtime-external-access-boundary.md`（229 行）已存在。需补充完成 + 交叉引用 #349。
- **#281**: 无现有文件。真正的新建工作。

**Oracle Phase 1 验证**: CONDITIONAL GO（条件已解决 — #348 的动作修正为补充/完善已有文档）

---

## Work Objectives

### Core Objective
完成 5 个 open Issue 的治理/安全基线收口，确保 V0.1.0.0 社会治理体系完整可执行。

### Concrete Deliverables
- `scripts/ai/notify_wecom_owner_gate.py` — 修复跨平台时间 bug
- `docs/05-ai-project-os/risk-register.md` — 新建风险登记表（≥10 项风险）
- `docs/04-development/runtime-external-access-boundary.md` — 补充完成 + 交叉引用
- `docs/05-ai-project-os/atomic-task-gate.md` — 状态提升确认
- `docs/04-development/data-components-security-baseline.md` — 状态提升确认
- 5 个 Issue 全部关闭

### Must Have
- [ ] #278: 脚本 dry-run 可通过；跨平台时间机制使用 `datetime` 或 `subprocess`
- [ ] #284: atomic-task-gate.md 如果缺少 DeepSeek TUI 领取规则，补充后关闭；否则直接确认关闭
- [ ] #281: 风险登记表 ≥10 项已知风险，每项含影响/概率/等级/Owner/缓解措施/状态/关联Issue
- [ ] #349: 确认 data-components-security-baseline.md 覆盖全部要求后关闭
- [ ] #348: runtime-external-access-boundary.md 补充完成后关闭，明确交叉引用 #349

### Must NOT Have (Guardrails)
- ❌ 不创建任何与现有文档重复的新文件
- ❌ 不修改业务代码、Runtime 主路径、协议适配器
- ❌ 不引入第三方依赖或通知平台
- ❌ 不实现数据库访问代码或真实凭据管理
- ❌ 不实施权限系统或 QML 审计执行
- ❌ 不保存任何真实 Secret/Token/Webhook 到仓库

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: No unit test infra for Python scripts; no test infra for docs
- **Automated tests**: None — docs + script fix tasks
- **Agent QA**: dry-run commands, grep verification, git diff --check

### QA Policy
Every task includes agent-executed QA scenarios. Evidence saved when applicable.

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — all independent 4 tasks in parallel):
├── Task 1: #278 — Fix os.popen bug + doc emphasis [quick]
├── Task 2: #284 — Verify atomic-task-gate.md, sample issues, close [quick]
├── Task 3: #349 — Verify data-components-security-baseline.md, close [quick]
└── Task 4: #281 — Create risk-register.md (new doc) [quick]

Wave 2 (After Wave 1 — cross-reference dependency):
└── Task 5: #348 — Refine runtime-external-access-boundary.md + cross-ref #349 [quick]

Wave FINAL (After ALL tasks):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality + doc lint review
└── Task F3: Scope fidelity check
-> Present results -> Get explicit PO okay -> Close 5 issues
```

### Dependency Matrix
- **1**: None — 2, 3, 4, 5
- **2**: None — 5, F1-F3
- **3**: None — 5, F1-F3
- **4**: None — 5, F1-F3
- **5**: 3 (需读取 #349 的文档内容用于交叉引用) — F1-F3

### Agent Dispatch Summary
- **Wave 1**: 4 parallel — `quick` agents
- **Wave 2**: 1 sequential — `quick` agent
- **Wave FINAL**: 3 parallel — `oracle`, `unspecified-high`, `deep`

---

## TODOs

- [x] 1. **#278 — 修复 Owner Gate 通知脚本跨平台时间 bug + 文档强调**

  **What to do**:
  - 读取 `scripts/ai/notify_wecom_owner_gate.py`，定位第 47 行 `os.popen('date /T 2>nul || date')`
  - 替换为跨平台兼容的 `datetime.now().isoformat()` 或 `subprocess` 方式获取时间
  - 保留函数签名与返回格式不变
  - 读取 `docs/04-development/agent-profiles/deepseek-tui.md` §17，确认"Owner Gate 本地通知"文档覆盖完整
  - 如果缺少强调"GitHub Actions 不可用时的本地通知路径"，补充 2-3 行
  - 验证已有 `--dry-run` / `--no-dry-run` / 环境变量读取逻辑均保持正常

  **Must NOT do**:
  - 不重构脚本整体结构
  - 不新增通知平台（仅 WeCom）
  - 不引入第三方依赖
  - 不创建新脚本文件
  - 不添加测试基础设施

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 2, 3, 4)
  - **Blocks**: Task 5 (no direct dependency)
  - **Blocked By**: None

  **References**:
  - `scripts/ai/notify_wecom_owner_gate.py:47` — 需要修复的 `os.popen` bug
  - `docs/04-development/agent-profiles/deepseek-tui.md:252-271` — §17 Owner Gate 本地通知文档

  **Acceptance Criteria**:
  - [ ] `python scripts/ai/notify_wecom_owner_gate.py --dry-run` 执行成功，输出含 `Dry-run` 字样
  - [ ] `python -c "from datetime import datetime; print(datetime.now().isoformat())"` 可执行（确认新时间机制跨平台）
  - [ ] `grep -c "本地通知" docs/04-development/agent-profiles/deepseek-tui.md` ≥ 3（原内容保留 + 新增强调）

  **Commit**: YES
  - Message: `fix(governance): fix os.popen cross-platform date bug in notify_wecom_owner_gate.py`
  - Files: `scripts/ai/notify_wecom_owner_gate.py`, `docs/04-development/agent-profiles/deepseek-tui.md`

- [x] 2. **#284 — 验证 Atomic Task 门禁文档，抽样分类 10 个 Issue，关闭**

  **What to do**:
  - 读取 `docs/05-ai-project-os/atomic-task-gate.md`（454 行，34 节），逐项对照 #284 验收标准：
    - [ ] 形成可执行的 Atomic Task 粒度规则 → 已存在
    - [ ] DeepSeek TUI 能据此判断是否领取任务 → 已存在
    - [ ] Project Owner 代理能据此审查 → 已存在
    - [ ] 后续任务被打回时必须引用本规则说明原因 → 已存在
  - 抽样 10 个 open Issue，标记为 Epic / Parent / Atomic / needs-splitting（结果回写到 Issue comment 或 PR）
  - 如有微小缺口（如缺少 DeepSeek TUI 专属领取 checklist），补充后提升状态
  - 关闭 #284 并回写验证结果

  **Must NOT do**:
  - 不创建重复文档
  - 不重写现有规则
  - 不关闭其他 Issue

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 3, 4)
  - **Blocks**: Task 5 (no direct dependency)
  - **Blocked By**: None

  **References**:
  - `docs/05-ai-project-os/atomic-task-gate.md` — 现有门禁规则
  - GitHub Issue #284 — 验收标准

  **Acceptance Criteria**:
  - [ ] `wc -l docs/05-ai-project-os/atomic-task-gate.md` ≥ 450（已有内容未丢失）
  - [ ] 抽样 10 个 Issue 的结果已记录到 Issue comment
  - [ ] #284 状态变为 closed

  **Commit**: YES (if any changes) | NO (if pure verification)
  - Message: `docs(governance): verify atomic-task-gate.md, sample 10 issues, close #284`

- [x] 3. **#349 — 验证数据组件安全基线文档，关闭**

  **What to do**:
  - 读取 `docs/04-development/data-components-security-baseline.md`（275 行），逐项对照 #349 验收标准：
    - [ ] PostgreSQL / TDengine / RustFS 接入安全基线 → 已覆盖
    - [ ] 明确禁止凭据写入工程文件、示例、日志和仓库 → 已覆盖
    - [ ] 明确数据组件必须经 Runtime 服务/Adapter 边界接入 → 已覆盖 (§6)
    - [ ] 明确 TDengine license 风险和 Owner Gate 条件 → 已覆盖
  - 如有微小缺口（如未引用 #348），补充后提升状态
  - 关闭 #349 并回写验证结果

  **Must NOT do**:
  - 不重写文档
  - 不修改状态头以外的内容（除非发现缺口）
  - 不实现数据库访问代码

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 2, 4)
  - **Blocks**: Task 5（#348 需读取本文件用于交叉引用）
  - **Blocked By**: None

  **References**:
  - `docs/04-development/data-components-security-baseline.md` — 现有基线文档
  - GitHub Issue #349 — 验收标准

  **Acceptance Criteria**:
  - [ ] `grep -c "Related issue: #349" docs/04-development/data-components-security-baseline.md` ≥ 1
  - [ ] `grep -c "PostgreSQL\|TDengine\|RustFS" docs/04-development/data-components-security-baseline.md` ≥ 3（三类组件覆盖）
  - [ ] #349 状态变为 closed

  **Commit**: YES (if any changes) | NO (if pure verification)
  - Message: `docs(security): verify data-components-security-baseline.md, close #349`

- [x] 4. **#281 — 新建 Huayan 项目风险登记表**

  **What to do**:
  - 新建 `docs/05-ai-project-os/risk-register.md`
  - 按以下结构登记 ≥10 项已知风险：
    - **表头**：风险项 | 影响 | 概率 (L/M/H) | 等级 (P0-P3) | Owner | 缓解措施 | 状态 | 关联 Issue
    - 覆盖领域：产品、技术、治理、交付、质量、CI、AI 协作
    - 每项风险至少关联 1 个 GitHub Issue
  - 参考现有文档的风险相关内容：
    - `docs/05-ai-project-os/governance.md`
    - `docs/05-ai-project-os/po-worker-coordination-hard-gate.md`
  - 文档元信息：Status, Language, Maintainer, Created date

  **Must NOT do**:
  - 不替代 Issue 跟踪系统
  - 不包含商业合同风险或法律意见
  - 不创建空泛的假设性风险（仅登记已知风险）
  - 不修改业务代码

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 2, 3)
  - **Blocks**: Task 5 (no direct dependency)
  - **Blocked By**: None

  **References**:
  - `docs/05-ai-project-os/governance.md` — 现有治理文档（提取已知风险）
  - `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` — 协作硬门禁风险
  - GitHub Issue #281 — 验收标准

  **Acceptance Criteria**:
  - [ ] `grep -c "^|" docs/05-ai-project-os/risk-register.md` ≥ 12（表头 + ≥10 行风险 + 空行）
  - [ ] `git diff --check` 通过
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过
  - [ ] #281 状态变为 closed

  **Commit**: YES
  - Message: `docs(governance): add risk-register.md with >=10 known risks, close #281`
  - Files: `docs/05-ai-project-os/risk-register.md`

- [x] 5. **#348 — 补充完善 Runtime 外部访问边界检查文档 + 交叉引用 #349**

  **What to do**:
  - 读取 `docs/04-development/runtime-external-access-boundary.md`（229 行），逐项对照 #348 验收标准：
    - [ ] QML 禁止直连外部系统的审查规则 → 检查是否覆盖
    - [ ] 工程文件敏感信息禁止项 → 检查是否覆盖
    - [ ] 日志脱敏、连接状态和数据质量要求 → 检查是否覆盖
  - 补充缺少的部分
  - 添加对 `data-components-security-baseline.md` (#349) 的交叉引用，避免重复
  - 添加 #348 的 PR review checklist 样式段落

  **Must NOT do**:
  - 不重复 #349 已覆盖的 Runtime 边界内容（使用交叉引用替代）
  - 不修改 Runtime 主路径
  - 不实现具体协议适配器
  - 不接入真实数据库或对象存储
  - 不实施权限系统

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 2 (after Wave 1)
  - **Blocks**: None (last task)
  - **Blocked By**: Task 3 (需读取 #349 文档用于交叉引用)

  **References**:
  - `docs/04-development/runtime-external-access-boundary.md` — 需补充的主文档
  - `docs/04-development/data-components-security-baseline.md` — #349 基线（交叉引用目标）
  - GitHub Issue #348 — 验收标准

  **Acceptance Criteria**:
  - [ ] `wc -l docs/04-development/runtime-external-access-boundary.md` ≥ 240（已有内容未丢失 + 新增）
  - [ ] `grep -c "#349\|data-components-security-baseline" docs/04-development/runtime-external-access-boundary.md` ≥ 1（交叉引用存在）
  - [ ] `git diff --check` 通过
  - [ ] #348 状态变为 closed

  **Commit**: YES
  - Message: `docs(security): complete runtime-external-access-boundary.md with cross-ref to #349, close #348`
  - Files: `docs/04-development/runtime-external-access-boundary.md`

---

## Final Verification Wave (MANDATORY — after ALL implementation tasks)

> 3 review agents run in PARALLEL. ALL must APPROVE. Present consolidated results and get explicit PO okay.

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, check git log, curl endpoint if applicable). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check each of the 5 issues is actually closed in GitHub. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Issues [N/5 closed] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality + Doc Lint Review** — `unspecified-high`
  Run `git diff --check` + `python tools/ai-governance/check_text_encoding.py`. Review script changes for: no `os.popen` remaining, proper error handling, no hardcoded secrets. Review doc changes for: correct Status headers, cross-references valid, UTF-8 encoding.
  Output: `DiffCheck [PASS/FAIL] | Encoding [PASS/FAIL] | Script [PASS/FAIL] | Docs [PASS/FAIL] | VERDICT`

- [ ] F3. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Particularly critical: verify no duplicate docs were created (each issue's file must be the EXISTING file, not a new duplicate). Detect cross-task contamination.
  Output: `Tasks [5/5 compliant] | Contamination [CLEAN/N issues] | Duplicate Docs [CLEAN/N found] | VERDICT`

---

## Commit Strategy

- **1**: `fix(governance): fix os.popen cross-platform date bug in notify_wecom_owner_gate.py` - script + doc
- **2** (if changed): `docs(governance): verify atomic-task-gate.md, sample 10 issues, close #284`
- **3** (if changed): `docs(security): verify data-components-security-baseline.md, close #349`
- **4**: `docs(governance): add risk-register.md with >=10 known risks, close #281`
- **5**: `docs(security): complete runtime-external-access-boundary.md with cross-ref to #349, close #348`

---

## Success Criteria

### Verification Commands
```bash
# Script dry-run
python scripts/ai/notify_wecom_owner_gate.py --dry-run

# Encoding check
python tools/ai-governance/check_text_encoding.py

# Git diff quality
git diff --check

# Doc existence
ls docs/05-ai-project-os/risk-register.md
ls docs/05-ai-project-os/atomic-task-gate.md
ls docs/04-development/data-components-security-baseline.md
ls docs/04-development/runtime-external-access-boundary.md
```

### Final Checklist
- [ ] All 5 issues are closed (#278, #284, #281, #349, #348)
- [ ] All Must Have items present
- [ ] All Must NOT Have items absent (no duplicates, no scope creep)
- [ ] git diff --check and encoding check pass
- [ ] Atomic-task-gate.md and data-components-security-baseline.md preserved (not rewritten)
- [ ] New risk-register.md has ≥10 risks
- [ ] runtime-external-access-boundary.md cross-references #349
