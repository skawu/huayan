# 路线图执行：V0.2.0.0 工程核心前置准备

## TL;DR

> **Quick Summary**: 完成从 V0.1.x 到 V0.2.0.0 的路线图过渡。3 个 Phase，共 7 个任务：关闭 V0.1.1.0 supplement → 创建 #267 Release Gate → 更新 #327 产品策略 → 创建 #320 AI 路线图 → 实现 #279 审计记录。
>
> **Deliverables**:
> - V0.1.1.0 OpenSpec change 归档完成
> - `docs/02-roadmap/v0.2-engineering-core-release-gate.md` — V0.2.0.0 发布门槛（21 项 check）
> - `docs/01-product/product-strategy.md` 更新至 V0.2.0.0 上下文
> - `docs/02-roadmap/ai-capability-roadmap.md` — AI 能力路线图
> - `src/core/audit/` — Runtime 动作执行审计最小记录实现
> - 4 个 Issue 全部关闭（#267, #327, #320, #279）
>
> **Estimated Effort**: Medium（~4-6 小时执行时间）
> **Parallel Execution**: YES — 3 个 Wave
> **Critical Path**: Phase A → Phase B → Phase C

---

## Context

### Original Request
用户要求按路线图执行，PO Proxy 承担决策角色，不再一步一停。

### Preceding Work (Round 2 Governance)
已完成 Round 2 治理基线 5 个 Issue（#278, #284, #349, #348, #281）的收口。F1-F3 Final Wave 全部 APPROVE。

### 路线图现状评估
基于 `openspec/specs/roadmap/spec.md` 和 `docs/02-roadmap/` 调研：

**V0.1.0.0**: ✅ Runtime 最小可信闭环 — 10/10 release gate done
**V0.1.1.0**: ✅ 开发基础设施 — 5 份文档全部交付（codegraph-index, ci-cd-strategy, atomic-task-gate, batch-pipeline, po-agent），openspec change 未归档
**V0.1.2.0**: ❌ #267 V0.2.0.0 Release Gate 文档待创建（P0 阻塞 V0.2.0.0）
**V0.2.0.0**: 依赖 #267 → #327(产品策略 P0) → #320(AI 路线图 P0) → #279(审计 P1) → IEC 61499 功能块实现

### Scope Boundaries

**V0.2.0.0 核心交付**（本计划不覆盖，仅建立前置条件）：
- IEC 61499 功能块类型系统（Composite/Basic/Service/Subapplication）
- DeviceModel 层级元模型（Device → Resource → FB Network）
- `.hy` 格式升级（向后兼容）

---

## Work Objectives

### Core Objective
完成 V0.2.0.0 工程核心的所有前置条件，包括 V0.1.x 收尾、P0 Issue 关闭、以及第 1 个 P1 Issue 交付。

### Concrete Deliverables
- V0.1.1.0 supplement change 归档
- `docs/02-roadmap/v0.2-engineering-core-release-gate.md`（21 项 check, 含目录结构/架构约束/排除范围）
- `docs/01-product/product-strategy.md` — V0.2.0.0 上下文更新
- `docs/02-roadmap/ai-capability-roadmap.md` — AI 集成路线图
- `src/core/audit/` — Runtime 动作审计最小 C++ 实现
- 4 个 Issue 全部关闭

### Must Have
- [x] V0.1.1.0 supplement 所有 5 份文档经 QA 验证
- [x] V0.2.0.0 Release Gate 明确定义 21 项发布门槛
- [x] product-strategy.md 体现 V0.2.0.0 工程核心定位
- [x] AI 能力路线图包含 V0.2.x~V0.7.x 的 AI 集成路径
- [x] Runtime 审计记录覆盖动作 ID/时间戳/结果/来源
- [x] 4 个 Issue 全部关闭

### Must NOT Have (Guardrails)
- ❌ 不实现 IEC 61499 功能块类型系统（那是 V0.2.0.0 主实现的内容）
- ❌ 不修改 Runtime UI/QML 层
- ❌ 不引入第三方依赖
- ❌ 不创建与现有文档重复的新文件
- ❌ 不修改 CMake 主构建链（仅审计模块新增 target）
- ❌ 不接入真实数据库或外部系统
- ❌ 不实施权限系统

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: CTest base exists (9 tests)
- **Automated tests**: Tests-after — verify C++ audit code with CTest
- **Docs**: dry-run commands, grep verification, git diff --check

### QA Policy
Every task includes agent-executed QA scenarios. Evidence saved to `.omo/evidence/` when applicable.

---

## Execution Strategy

### Parallel Execution Waves

```
Phase A (V0.1.1.0 收尾 — 1 task):
├── Task 1: Archive v0-1-1-0-supplement change + README update [quick]

Phase B (P0 Issues — 3 tasks, parallel):
├── Task 2: Create #267 V0.2.0.0 Release Gate doc [quick]
├── Task 3: Update #327 product-strategy.md for V0.2.0.0 [quick]
└── Task 4: Create #320 AI capability roadmap doc [quick]

Phase C (P1 Task — 1 task, after Phase B):
├── Task 5: Implement #279 Runtime action audit minimum records [unspecified-high]

Final Verification (ALL done):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Scope fidelity check (deep)
└── Task F4: Issue close + wrap-up
```

### Dependency Matrix
- **1**: None — 2, 3, 4
- **2**: None — 5, F1-F4
- **3**: None — 5, F1-F4
- **4**: None — 5, F1-F4
- **5**: 2 (需确认 V0.2.0.0 范围后确定审计需求) — F1-F4

### Agent Dispatch Summary
- **Phase A**: 1 sequential — `quick` agent
- **Phase B**: 3 parallel — `quick` agents
- **Phase C**: 1 sequential — `unspecified-high` agent (+ `coding` skill)
- **Final**: 3 parallel — `oracle`, `unspecified-high`, `deep`

---

## TODOs

- [x] 1. **V0.1.1.0 supplement change 归档 + README 更新**

  **What to do**:
  - 运行 `openspec archive v0-1-1-0-supplement` 归档 change，合并 delta specs 到 main specs
  - 检查 `docs/05-ai-project-os/README_CN.md` 是否引用所有 5 个新文档
  - 如有缺失，更新 README 添加引用
  - 验证归档后 `openspec list --changes` 不再显示 v0-1-1-0-supplement

  **Must NOT do**:
  - 不修改已存在的 doc 内容
  - 不修改 AGENTS.md
  - 不引入新的 change

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: NO（顺序 Phase A）
  - **Parallel Group**: Phase A (alone)
  - **Blocks**: Tasks 2, 3, 4
  - **Blocked By**: None

  **References**:
  - `openspec/changes/v0-1-1-0-supplement/` — 需归档的 change
  - `docs/05-ai-project-os/README_CN.md` — 需检查引用的 README
  - 已存在的 5 个 doc：codegraph-index.md, ci-cd-strategy.md, atomic-task-gate.md, batch-pipeline.md, po-agent.md

  **Acceptance Criteria**:
  - [ ] `openspec list --changes` 不再列出 v0-1-1-0-supplement
  - [ ] `docs/05-ai-project-os/README_CN.md` 包含所有 5 个新文档的链接引用
  - [ ] 所有 5 个 doc 文件仍然存在（归档不删除文件）

  **Commit**: YES
  - Message: `chore(openspec): archive v0-1-1-0-supplement change, update README refs`
  - Files: `openspec/`, `docs/05-ai-project-os/README_CN.md`

- [x] 2. **创建 #267 V0.2.0.0 Engineering Core Release Gate 文档**

  **What to do**:
  - 创建 `docs/02-roadmap/v0.2-engineering-core-release-gate.md`
  - 参照 `v0.1-runtime-release-gate.md` 格式
  - 包含 4 个 check 表格：IEC 61499 FB 类型系统（8 项）、DeviceModel（5 项）、`.hy` 格式升级（4 项）、治理与验证（6 项）
  - 包含目录结构建议、技术约束、排除范围
  - 关联 Issue: #267, #327, #320, #279
  - 状态汇总表（初始全 pending）

  **Must NOT do**:
  - 不定义实际实现细节（由 V0.2.0.0 实现计划负责）
  - 不包含 Designer 可视化的门槛
  - 不引入外部依赖要求

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Phase B (Tasks 3, 4)
  - **Blocks**: Task 5
  - **Blocked By**: None

  **References**:
  - `docs/02-roadmap/v0.1-runtime-release-gate.md` — 格式模板
  - `openspec/specs/roadmap/spec.md` — V0.2.0.0 规格定义（§V0.2.0.0 IEC 61499 function block framework）
  - `openspec/specs/roadmap/spec.md` — 多轨并行依赖关系（§Multi-track parallel development）
  - GitHub Issue #267 — 原始需求

  **Acceptance Criteria**:
  - [ ] `wc -l docs/02-roadmap/v0.2-engineering-core-release-gate.md` ≥ 150
  - [ ] `grep -c "^| [0-9]" docs/02-roadmap/v0.2-engineering-core-release-gate.md` ≥ 21（21 项 check）
  - [ ] `git diff --check` 通过
  - [ ] `python tools/ai-governance/check_text_encoding.py` 通过

  **Commit**: YES
  - Message: `docs(roadmap): create V0.2.0.0 engineering core release gate doc, close #267`
  - Files: `docs/02-roadmap/v0.2-engineering-core-release-gate.md`

- [x] 3. **更新 #327 product-strategy.md 至 V0.2.0.0 上下文**

  **What to do**:
  - 读取现有 `docs/01-product/product-strategy.md`（102 行）
  - 在现有策略基础上，添加 V0.2.0.0 工程核心相关的策略声明：
    - V0.2.0.0 定位：从"最小闭环"到"工程核心"的跨越
    - IEC 61499 功能块战略意义
    - V0.2.x 系列对后续版本（V0.3.x Designer, V0.4.x 微服务）的支撑关系
  - 更新版本策略章节，明确 V0.2.0.0 的产品边界
  - 关闭 #327 并回写验证结果

  **Must NOT do**:
  - 不重写或删除现有策略内容
  - 不包含产品战略之外的实现细节
  - 不修改版本号或产品定位声明

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Phase B (Tasks 2, 4)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `docs/01-product/product-strategy.md` — 现有产品策略
  - `openspec/specs/roadmap/spec.md` — V0.2.0.0 规格
  - `docs/01-product/product-rebaseline.md` — 产品再基线（#327 原暂停状态）
  - GitHub Issue #327 — 原始需求

  **Acceptance Criteria**:
  - [ ] `grep -c "V0.2.0.0\|工程核心\|IEC 61499" docs/01-product/product-strategy.md` ≥ 3（V0.2 内容已添加）
  - [ ] `git diff --check` 通过
  - [ ] #327 状态变为 closed

  **Commit**: YES
  - Message: `docs(product): update product-strategy.md for V0.2.0.0 engineering core, close #327`
  - Files: `docs/01-product/product-strategy.md`

- [x] 4. **创建 #320 AI 能力路线图文档**

  **What to do**:
  - 创建 `docs/02-roadmap/ai-capability-roadmap.md`
  - 定义 Huayan AI 能力从 V0.2.0.0 到 V0.7.x 的集成路径：
    - **V0.2.x~V0.3.x**: AI Engineering Assistant MVP（利用 AI Provider Gateway 接入外部大模型 API）
    - **V0.4.x~V0.5.x**: AI 辅助诊断（数据分析、异常检测）
    - **V0.6.x~V0.7.x**: AI Service 独立服务 + 模型市场
  - 引用现有 `docs/01-product/ai-engineering-assistant-mvp.md` 作为基础输入
  - 明确 Huayan 的 AI 边界（model-driven, 不部署大模型, 不承担推理算力）
  - 关闭 #320 并回写验证结果

  **Must NOT do**:
  - 不实现 AI 集成代码
  - 不定义具体 API 设计
  - 不承诺具体发布时间

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Phase B (Tasks 2, 3)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `docs/01-product/ai-engineering-assistant-mvp.md` — 现有 AI 工程助手定义
  - `docs/01-product/product-rebaseline.md` — #320 原暂停状态
  - `openspec/specs/roadmap/spec.md` — V0.7.x AI and Ecosystem 规格
  - GitHub Issue #320 — 原始需求

  **Acceptance Criteria**:
  - [ ] `wc -l docs/02-roadmap/ai-capability-roadmap.md` ≥ 100
  - [ ] `grep -c "V0\.2\|V0\.3\|V0\.4\|V0\.5\|V0\.6\|V0\.7" docs/02-roadmap/ai-capability-roadmap.md` ≥ 3（多个版本覆盖）
  - [ ] `git diff --check` 通过
  - [ ] #320 状态变为 closed

  **Commit**: YES
  - Message: `docs(roadmap): add AI capability roadmap from V0.2.x to V0.7.x, close #320`
  - Files: `docs/02-roadmap/ai-capability-roadmap.md`

- [x] 5. **实现 #279 Runtime 动作执行审计最小记录**

  **What to do**:
  - 在 `src/core/` 下创建 `audit/` 目录
  - 实现 Runtime 动作审计最小记录能力：
    - 审计条目结构：动作 ID / 时间戳 / 动作类型 / 执行结果（成功/失败）/ 来源组件
    - 审计记录存储：内存环形缓冲区（固定大小，如 1000 条）
    - 审计查询：按时间范围、动作类型过滤
    - 审计导出：JSON 格式导出
  - 集成到现有的 `EventFlow/ActionDispatcher` 链路（在动作执行完成后写入审计记录）
  - 实现 CTest 测试（≥3 test cases）
  - 更新 CMakeLists.txt（新增 `huayan_audit` target 或并入 core target）
  - 关闭 #279 并回写验证结果

  **Must NOT do**:
  - 不实现持久化存储（纯内存，文件持久化 → V0.2.1.0+）
  - 不修改现有 ActionDispatcher 的接口签名
  - 不引入外部依赖
  - 不实现 UI 显示审计日志
  - 不实现权限控制
  - 不影响现有 CTest 基线（9/9 pass 保持不变）

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
  - **Skills**: [`coding`] — 需遵循 Huayan C++20/QML/CMake 编码规范

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Phase C (after Phase B)
  - **Blocks**: None
  - **Blocked By**: Task 2（需要确认 V0.2.0.0 发布门禁的范围边界）

  **References**:
  - `src/core/event/` — EventFlow/ActionDispatcher 现有实现（集成目标）
  - `docs/03-architecture/` — 架构分层参考
  - `openspec/specs/roadmap/spec.md` — V0.2.0.0 规格
  - GitHub Issue #279 — 原始需求

  **Acceptance Criteria**:
  - [ ] `ls src/core/audit/` 存在且包含至少 `audit.h`, `audit.cpp`
  - [ ] `grep -c "struct AuditEntry\|class AuditLog" src/core/audit/audit.h` ≥ 1
  - [ ] `grep "ActionDispatcher\|onActionExecuted" src/core/audit/` ≥ 1（存在集成点）
  - [ ] `ctest --test-dir build --output-on-failure -R audit` 通过（≥3 test cases）
  - [ ] cmake build 通过，无新增 warning
  - [ ] #279 状态变为 closed

  **Commit**: YES
  - Message: `feat(audit): implement runtime action audit minimum records, close #279`
  - Files: `src/core/audit/*`, `src/core/CMakeLists.txt`, `tests/CMakeLists.txt`

---

## Final Verification Wave

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, check git log, run CTest). For each "Must NOT Have": search codebase for forbidden patterns. Check each of the 4 issues is actually closed in GitHub. Compare deliverables against plan. Verify V0.1.1.0 supplement docs preserved after archive.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Issues [N/4 closed] | Docs [N/N preserved] | VERDICT: APPROVE/REJECT`

- [x] F2. **Code Quality + Doc Lint Review** — `unspecified-high`
  Run `git diff --check` + `python tools/ai-governance/check_text_encoding.py`. Review C++ code for: no raw `new`/`delete` (use RAII), proper header guards, const-correctness, noexcept where appropriate. Review doc changes for: correct Status headers, valid cross-references, UTF-8 encoding.
  Output: `DiffCheck [PASS/FAIL] | Encoding [PASS/FAIL] | C++ [PASS/FAIL] | Docs [PASS/FAIL] | VERDICT`

- [x] F3. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built, nothing beyond spec was built. Check "Must NOT do" compliance. Particularly critical: verify #267 release gate does NOT include V0.2.0.0 implementation code. Verify #279 audit does NOT modify existing ActionDispatcher API.
  Output: `Tasks [5/5 compliant] | MustNOT [N/N clean] | Contamination [CLEAN/N issues] | Scope Creep [NONE/N found] | VERDICT`

- [x] F4. **Wrap-up: Close 4 Issues + PO Summary**
  After F1-F3 all pass: Close #267, #327, #320, #279 on GitHub. Write closing summary comment on each Issue referencing the PR and verification results. Present final PO summary.
  Output: `Issues [4/4 closed] | Summary written`

---

## Commit Strategy

- **1**: `chore(openspec): archive v0-1-1-0-supplement change, update README refs` — openspec/ + README
- **2**: `docs(roadmap): create V0.2.0.0 engineering core release gate doc, close #267` — release gate doc
- **3**: `docs(product): update product-strategy.md for V0.2.0.0 engineering core, close #327` — product-strategy.md
- **4**: `docs(roadmap): add AI capability roadmap from V0.2.x to V0.7.x, close #320` — AI roadmap doc
- **5**: `feat(audit): implement runtime action audit minimum records, close #279` — src/core/audit/ + tests

---

## Success Criteria

### Verification Commands
```bash
# Encoding check
python tools/ai-governance/check_text_encoding.py

# Git diff quality
git diff --check

# Audit tests
ctest --test-dir build --output-on-failure -R audit

# Doc existence
ls docs/02-roadmap/v0.2-engineering-core-release-gate.md
ls docs/02-roadmap/ai-capability-roadmap.md
ls docs/01-product/product-strategy.md
ls src/core/audit/audit.h

# Full build
cmake --build build --parallel
```

### Final Checklist
- [x] Openspec v0-1-1-0-supplement archived
- [x] 4 Issues closed (#267, #327, #320, #279)
- [x] All Must Have items present
- [x] All Must NOT Have items absent
- [x] git diff --check and encoding check pass
- [x] CTest still 9/9 pass + audit tests pass
- [x] All 5 V0.1.1.0 docs preserved
