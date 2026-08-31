---
name: validation
description: Canonical Huayan validation owner that executes the Registry profile, classifies failures, and writes auditable evidence to the current GitHub Issue or PR.
contract_version: "1"
ownership: final-verification
consumes: change-set-handoff|validation-profile|task-acceptance|repository-diff
produces: validation-evidence
handoff_to: coding|code-review|pr|owner-gate
---

# validation

## Purpose

Huayan 唯一 active Validation Owner。读取 `.agents/registry.json` 的 route/profile、Issue 验收与 `.agents/rules/evidence-format.md`，形成工具中立、可审计的最终验证证据；Coding/Debug/Review/Adapter 不维护平行完成定义。

### Private-repository CI status freeze

Owner Decision #2087 生效且仓库为 private 时，不得读取、查询、轮询、判断或引用 CI/Actions/Checks runtime；CI 不得成为 required check、阻断、放行或总体结论依据。正式证据固定写：`CI status not inspected by private-repository policy`。确认仓库 public 后才恢复届时规则。

## When to use

实现完成、PR 更新、Review 要求验证，或治理/文档/代码/构建/发布需要正式验证证据时使用。

## Inputs

- Issue/PR：目标、范围、验收、Owner Gate。
- Registry：Route ID、validation profile、`required_checks`。
- Evidence Rule：统一证据字段。
- Change-set、Base/Head、Changed files、环境。
- Issue 明确的 task-specific checks。

## Outputs

- **Validation Plan**：每个 required/task-specific check 记录 `Check ID / Disposition / Reason / Evidence pointer`。
- **Executed Result**：仅 `applicable` 且本次实际执行/合法尝试执行的 check 产生 `PASS / FAIL / NOT-RUN / BLOCKED`。
- Overall 四态、失败分类、Gate 判断、证据与限制。

`not-applicable` / `already-covered` 是 Plan disposition，不进入执行集，也不生成新的 Result；不得以 `NOT-RUN` 或新 `PASS` 冒充。

## Risk-Proportional Validation Policy（冻结）

Registry `required_checks` 是唯一 check catalog：每项先判 applicability，但不是机械全跑。Disposition 仅：

- `applicable`：当前变更、风险、验收或上位 hard gate 要求执行。
- `not-applicable`：与 changed surface/risk/DoD 无因果关系且不是 always-on hard gate，记录理由。
- `already-covered`：仅在以下 5 条全部满足时复用既有证据，不重复执行：
  1. **同一 current head**；
  2. **同一有效 environment / tested scope**；
  3. 引用证据为**可信 PASS**；
  4. PASS 后**没有改动触及**该 check 的输入、依赖或受测契约；
  5. **Evidence pointer 可追溯**。

任一条件不能证明就不得 `already-covered`。禁止以来源相似、环境近似、语义等价替代 5 条证明。always-on hard gate 不得因成本标记 `not-applicable`。修复后只**精准重跑**受影响 check 与必要依赖链；仅在跨模块/shared contract/Schema/security/release/build toolchain/high-impact 变化或明确 evidence gap 时扩展，并记录 escalation trigger。无具体 risk/evidence gap 不得重复/全量重跑。

## Execution Tiers & Observability（Q17，机器词汇冻结）

执行层词汇恰为四层：`focused` / `impacted-profile` / `full-profile` / `production-acceptance`（Registry `governance_policies.validation_execution_policy`）。

- **普通 Atomic Task 默认路径 = `focused -> impacted-profile`**，不得"为安全"机械全量。
- **`full-profile` 仅在显式 escalation trigger 下允许/要求**：hard-cutover / production-control-plane change、release 或 HR-05 final gate、shared schema/contract/security/build-toolchain 或不可定界的跨模块影响、任务 DoD 明确要求全量、impacted 验证后仍存在 credible evidence gap。无 trigger 禁止全量。
- **correction 默认只重跑受影响 check + 必要依赖链**；扩展到 full 仅经显式 trigger。任何语义代码变更后，消费过被改输入的既有 full 证据即失效（等价 evidence gap trigger）。
- **`already-covered` 复用仍须五条证明全部成立**（同 head、同环境、可信 PASS、无相关输入变更、证据指针可追溯）。
- **长时验证必须可观测**：使用 `tools/ai-governance/validation_runner.py`（AI Development System 基础设施，非 Huayan 构建系统替代）——流式输出、`[VALIDATION i/N] START/PASS/FAIL/BLOCK`、子进程静默时**至多每 30 秒**一条 HEARTBEAT（liveness-only）；**禁止发明 ETA**；hard timeout 仅当该 check/profile 定义。
- `required_checks` 永远是 catalog（含 disposition），**不是 always-run 列表**。

## Steps

1. 读取根契约、Issue/PR、Registry profile、Evidence Rule；先为每个 check 写 Validation Plan。
2. 核对 base/head、changed files、Scope、环境与依赖；事实冲突或越界则 `BLOCKED`。
3. 执行集仅含 `applicable` checks；按依赖顺序执行 profile/task-specific checks。private-repo CI freeze 排除的 CI 状态不是 evidence gap。
4. 对 applicable check 记录 Method/Environment/Expected/Actual/Result/Classification/Evidence/Limitation；不能执行时才用 `NOT-RUN/BLOCKED`。
5. Overall 联合 Plan + Executed Result 判定：`not-applicable` 有合法理由即可；`already-covered` 5 条成立且 pointer 可追溯即可；`applicable` 必须有本次 Result。全部完整、applicable 全 `PASS`、复用合法且无未裁决 Gate → `PASS`；任一 applicable `FAIL` → `FAIL`；applicable 无法执行 → `NOT-RUN/BLOCKED`；Plan 缺项、非法复用或 hard gate 被跳过 → `BLOCKED`。
6. 按 Evidence Rule 回写 GitHub；只精准重跑受影响项，不重复无关验证。

## Validation

- Route/profile、Base/Head、changed files 可追溯。
- 每个 required/task-specific check 有完整 Validation Plan。
- `not-applicable/already-covered` 未被强制生成 Result；每个 applicable check 有 Executed Result 或合法 `NOT-RUN/BLOCKED`。
- 每个 already-covered 均满足同一 current head、同一有效 environment/tested scope、可信 PASS、PASS 后无相关改动、Evidence pointer 可追溯。
- Overall 由 Plan dispositions 与 applicable Result 联合判定。
- 正式证据在当前 GitHub Issue/PR；private repo 只记录冻结句。
- 编译级 / 构建类 check applicable 时，正式产品 build evidence 必须来自统一入口 `build.cmd`（Windows）/ `./build.cmd`（POSIX）；裸 `cmake`/`ninja`/`ctest` 仅接受为 `build.cmake` 内部诊断 / 专项证据，不得替代产品构建 PASS；发现 build-system defect 时先分类 / 回流独立 Follow-up，不 workaround。

## GitHub write-back

必须包含 Task/Route、Profile、Base/Head、Environment、**Validation Plan 表**、**Executed Result 表**、Overall、Gate 与限制；具体字段以 Evidence Rule 为准。

## Contract

| 字段 | 值 |
|---|---|
| contract_version | 1 |
| ownership | final-verification |
| consumes | change-set-handoff / validation-profile / task-acceptance / repository-diff |
| produces | validation-evidence |
| handoff_to | coding / code-review / pr / owner-gate |
| build_evidence_provenance | 编译级验证证据须来自统一入口 `build.cmd`（Windows）/ `./build.cmd`（POSIX）；裸 CMake/Ninja/CTest 只允许在 profile、统一构建指南或明确诊断任务允许的窄例外下作为内部/诊断证据，不得替代产品构建 PASS |

## Handoff

- regression → coding；
- 验证门禁满足 → code-review / pr；
- NOT-RUN/BLOCKED 且需裁决/豁免 → owner-gate。
Validation 只提供证据与门禁结论，不执行实现、分支/Commit/PR/Review/Merge 或 Owner waiver 职责。

## Forbidden

- private repo 时读取或绕过读取 CI/Actions/Checks runtime；
- 自行发明 Registry profile 外的默认命令；
- 把 `not-applicable/already-covered` 写成 `NOT-RUN` 或新造 `PASS`；
- 未满足 5 条就 `already-covered`，或用来源相似/环境近似/语义等价替代证明；
- 因成本跳过 always-on hard gate；
- 无具体 risk/evidence gap 要求重复/全量验证；
- 伪造证据、泄露敏感信息、修改测试/检查器掩盖失败；
- 声称或修改 Ready/Merge/Owner waiver，或替代 Code Review。

## Stop conditions

Registry/route/profile/验收互斥或缺失；base/head/changed files 无法确定；需要未批准凭据/生产环境；失败无法可靠分类；验证要求会改变产品/架构/测试语义；存在未裁决 Owner Gate、开放 review 阻断或依赖冲突。

## 3O alignment

Coding/Debug 提供变更与诊断；Validation 是唯一最终验证 Owner；Code Review 只审证据充分性，**不得成为第二 Validation Owner**；GitHub Issue/PR 是正式事实源。
