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

为所有 Huayan 任务提供唯一、工具中立、可审计的最终验证流程。

本 Skill 是项目唯一 active Validation Owner。它从 `.agents/registry.json` 读取当前 route 的 validation profile，并结合 Issue 验收标准和 task-specific checks 决定验证范围；Coding、Debug、Review 和 Adapter 不得维护平行完成定义。

### Private-repository CI status freeze

Owner Decision #2087 生效期间，只要 `skawu/huayan` visibility 仍为 `private`，Validation **不得读取、查询、轮询、判断或引用 CI/Actions/Checks 执行状态**，也不得访问 workflow run/job/step/log/artifact/check-run/commit combined status 等状态接口。CI 状态不得成为 required check、阻断、放行或总体结论依据；本地 deterministic validation 与 task-specific checks 按原 profile 执行。正式证据仅写：`CI status not inspected by private-repository policy`。只有确认仓库 visibility=`public` 后才恢复按届时规则检查 CI 状态。

## When to use

- 实现完成、创建或更新 PR 前；
- Review 要求补充或重跑验证；
- 治理、正式文档、C++、QML、CMake、发布或其他 route 需要形成正式证据；
- 环境或基础设施失败需要准确分类，而不是笼统解释。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue / PR | GitHub | 目标、范围、非范围、验收标准和 Owner Gate |
| Change-set handoff | Coding | `change-set-handoff` 或等价交付物 |
| Route ID | Registry | 唯一任务路由 |
| Validation profile | Registry | `required_checks` 与 canonical source |
| Evidence rule | `.agents/rules/evidence-format.md` | Active、工具中立的统一记录契约 |
| Base / Head | GitHub / Git | 可复核提交或分支基线 |
| Changed files | Diff | 与允许范围逐项对应 |
| 平台与工具 | 当前环境 | OS、工具版本、可用性和限制 |
| Scope / target | Issue / 构建指南 | 与任务产品或构建范围一致 |
| Task-specific checks | Issue | 启动、视觉、手工、Schema、安装或其他验收 |

## Outputs

- **Validation Plan**：每个 required/task-specific check 均有 `Check ID / Disposition / Reason / Evidence pointer`；
- **Executed Result evidence**：仅 `applicable` 且本次实际执行的 check 产生 `PASS / FAIL / NOT-RUN / BLOCKED` 结果条目；
- 总体结果：`PASS` / `FAIL` / `NOT-RUN` / `BLOCKED`；
- 失败分类：`regression` / `pre-existing-defect` / `environment` / `infrastructure` / `n/a`；
- 验证门禁是否满足的判断和 Owner 豁免指针；
- 当前 Issue/PR 中可复核的正式证据；
- 日志、报告、截图或 artifact 的受控指针和已知限制。

`not-applicable` 与 `already-covered` 是 **Plan disposition**，不是 Result；二者不执行、不生成新的 Result 行。不得用 `NOT-RUN` 表示正常的 `not-applicable/already-covered`，也不得用新的 `PASS` 冒充 evidence reuse。

## Risk-Proportional Validation Policy（冻结）

本 Skill 执行 profile 时遵循风险比例选择语义：Registry `required_checks` 是唯一 check catalog，**每项必须先判定 applicability，但不是每项都机械执行**。不得在缺少具体 risk / evidence gap 时重复或全量重跑。

每个 required/task-specific check 在执行前必须进入 Validation Plan，并且 `Disposition` 只能是：

- `applicable`：当前变更、风险、验收或上位 hard gate 要求本次执行；
- `not-applicable`：与本次 changed surface / risk / DoD 无因果关系且不是 always-on hard gate，必须记录理由；
- `already-covered`：允许复用既有可信 PASS，不重复执行；仅当以下 **5 条全部满足**时合法：
  1. 既有证据与本次为**同一 current head**；
  2. 既有证据来自**同一有效 environment / tested scope**；
  3. 被引用证据本身是**可信 PASS**；
  4. 该 PASS 之后**没有改动触及该 check 的输入、依赖或受测契约**；
  5. **Evidence pointer 可追溯**到正式证据。

任一复用条件不能证明，就不得标记 `already-covered`；必须重新判断为 `applicable` 或其它合法 disposition。禁止用宽泛的来源相似、环境近似、语义等价等表述替代上述 5 条。

显式 always-on hard gate 不得仅因成本高而标记 `not-applicable`；是否允许 evidence reuse 服从其上位 authority。修复后只精准重跑受影响 check 与必要依赖链（precise rerun），不重跑无关项。出现跨模块/shared contract/Schema/security/release/build toolchain/high-impact 变化或明确 evidence gap 时才扩展验证，并记录 escalation trigger。

## Steps

1. **读取任务、Profile 与 Evidence Rule，先形成 Validation Plan**：读取根契约、当前 Issue/PR、Route ID、Registry validation profile 与 active evidence-format rule；从 profile 获取 required checks，补充 Issue 明确的 task-specific checks。对每个 check 先记录 `Check ID / Disposition / Reason / Evidence pointer`。`already-covered` 必须逐项证明上述 5 个复用条件；`not-applicable` 必须给出无因果关系理由；always-on hard gate 不得因成本跳过。
2. **核对基线与范围**：记录 base、head、changed files、平台、Scope 和工具版本；将每个 changed file 映射到允许范围；范围漂移、依赖未合并或事实冲突时标记 `BLOCKED`。
3. **建立执行集与顺序**：实际执行集只包含 `applicable` checks；`not-applicable` / `already-covered` 不进入执行集。按 profile 和任务依赖确定执行顺序；构建失败只影响依赖该产物的 applicable checks，独立 applicable checks 在安全可行时继续。
4. **执行 Required Checks**：只执行被判定为 `applicable` 的 profile checks，使用 profile 规定的精确命令或检查方法；不得机械执行整个 catalog。private-repository CI status freeze 生效时，任何 CI/Actions 状态读取要求均按根契约视为无效下位要求，不执行也不计 evidence gap。
5. **执行 Task-specific Checks**：只执行被判定为 `applicable` 的 task-specific checks。若 applicable check 因环境、权限或依赖不能执行，才生成 `NOT-RUN` 或 `BLOCKED`，并记录原因、影响和风险。
6. **记录 Executed Result evidence**：仅对本次实际执行或合法尝试执行的 applicable check 记录 Check ID、Method、Environment、Expected、Actual、Result、Classification、Evidence 和 Limitation。`not-applicable` / `already-covered` 只保留 Validation Plan 行，不生成 Result 行。
7. **分类失败**：`regression` / `pre-existing-defect` / `environment` / `infrastructure`；仅对 applicable check 的本次实际执行证据分类。private-repository policy 禁止读取的 CI 状态不得进入分类输入。
8. **形成总体结论**：逐一核对所有 required/task-specific checks：
   - `not-applicable`：Plan 有合法理由即可满足本次完整性，不要求 Result；
   - `already-covered`：5 条复用条件全部成立且 Evidence pointer 可追溯即可满足本次完整性，不生成新 PASS；
   - `applicable`：必须有本次 Executed Result。
   在上述完整性成立、所有 applicable checks 均 `PASS`、所有 reused PASS 合法且无未裁决 Gate 时，总体 `PASS`；任一 applicable check `FAIL` → 总体 `FAIL`；任一 applicable check 无法合法执行 → 按影响给总体 `NOT-RUN` 或 `BLOCKED`；Plan 缺项、非法复用或 hard gate 被不当跳过 → `BLOCKED`，不得伪造 PASS/NOT-RUN 填补。
9. **GitHub 回写**：按 evidence-format 的正式模板同时写 Validation Plan 表、Executed Result 表、Overall、限制和 Gate 判断。修复后仅精准重跑受影响 check 与必要依赖链；无具体 risk/evidence gap 时，不得要求重复/全量验证。

## Validation

验证本 Skill 自身执行完整性：

- Route ID 与 validation profile 可追溯；
- Evidence Rule 已读取且字段未被工具专属格式覆盖；
- required checks 来自 Registry，而不是本 Skill 的固定命令；
- changed files 与范围已核对；
- 每个 required/task-specific check 都有完整 Validation Plan 行；
- `not-applicable` / `already-covered` 没有被强制生成 Result；
- 每个 `applicable` check 都有 Executed Result，或以 `NOT-RUN/BLOCKED` 明确说明不能执行的原因、影响和风险；
- 每个 `already-covered` 都逐项满足同一 current head、同一有效 environment/tested scope、可信 PASS、PASS 后无相关改动、Evidence pointer 可追溯 5 个条件；
- Overall 由 Plan dispositions 与 applicable Result 联合判定，而不是要求所有 catalog checks 都有 PASS；
- 失败使用统一分类并有证据；
- private-repository policy 生效时，CI 证据仅记录 `CI status not inspected by private-repository policy`，没有任何运行状态判断；
- 正式证据已写入当前 GitHub Issue/PR。

## GitHub write-back

推荐统一格式必须同时包含：Task/Route、Profile、Base/Head、Environment、**Validation Plan 表**、**Executed Result 表**、Overall（四态）、验证门禁与限制。具体字段以 `.agents/rules/evidence-format.md` 为准。

本地日志、`build/reports/**`、截图和 Adapter 临时目录只能作为附件；GitHub 回写才是正式任务证据。

## Contract

| 字段 | 值 |
|---|---|
| contract_version | 1 |
| ownership | final-verification |
| consumes | change-set-handoff / validation-profile / task-acceptance / repository-diff |
| produces | validation-evidence |
| handoff_to | coding / code-review / pr / owner-gate |

## Handoff

- `regression` → `coding`；
- 验证门禁满足 → `code-review` / `pr`；
- NOT-RUN/BLOCKED 且需要决策或豁免 → `owner-gate`；
- Validation 只提供证据和门禁结论，不执行分支/Commit/PR/Review/Merge 或 Owner waiver 职责。

## Forbidden

- private-repository CI status freeze 生效时读取、查询、轮询、判断或引用任何 CI/Actions/Checks 执行状态，或通过其他工具/Agent 绕过该限制；
- 自行发明与 Registry profile 无关的通用默认命令；
- 将裸 CMake/CTest、固定构建目录、特定 LSP 或特定产品 smoke 设为所有任务强制流程；
- 把 `not-applicable` / `already-covered` 写成 `NOT-RUN`，或为 evidence reuse 新造一个 `PASS`；
- 未满足 5 个复用条件就标记 `already-covered`，或以来源相似、环境近似、语义等价等宽泛描述替代条件证明；
- 因成本高把 always-on hard gate 标记 `not-applicable`；
- 无具体 risk/evidence gap 时要求全量重跑、重复执行已覆盖检查；
- 因 CI 存在而跳过 required local/task checks；
- 构建失败后跳过所有独立安全、diff、编码或静态检查；
- 把红色 Actions 状态自动归类为 regression，或把 0-step Runner 失败解释为内容 PASS；private-repository policy 生效时更不得读取这些状态；
- 伪造退出码、日志、截图、测试计数或环境；
- 修改测试、断言、检查器或被测代码来掩盖失败；
- 在证据中输出凭据、客户数据、生产配置或完整敏感日志；
- 直接声称或修改 `ready-for-merge` / Merge / Owner waiver，或替代 Code Review / PR 交付职责。

## Stop conditions

- Registry、route、profile 或 Issue 验收标准缺失/互斥；
- base/head 或 changed files 无法确定；
- 需要未批准凭据、网络、生产环境、自托管 Runner 或外部工具；
- 失败来源无法在当前证据下可靠分类；
- 验证要求会改变产品、架构、构建实现或测试语义；
- 存在未裁决 Owner Gate、开放 review 阻断或依赖冲突。

## 3O alignment

- Coding 和 Debug 只提供变更与诊断输入；
- Validation 执行唯一最终 profile 并形成正式证据；
- Code Review 只审查证据充分性，**不得成为第二 Validation Owner**；
- GitHub Issue/PR 是正式事实源，工具目录和 Adapter 只承载附件。
