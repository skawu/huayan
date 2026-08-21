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

- 每个 required check 与 task-specific check 的统一证据条目；
- 总体结果：`PASS` / `FAIL` / `NOT-RUN` / `BLOCKED`；
- 失败分类：`regression` / `pre-existing-defect` / `environment` / `infrastructure` / `n/a`；
- 验证门禁是否满足的判断和 Owner 豁免指针；
- 当前 Issue/PR 中可复核的正式证据；
- 日志、报告、截图或 artifact 的受控指针和已知限制。

## Risk-Proportional Validation Policy（冻结）

本 Skill 遵循风险比例选择语义，不得机械全跑 `required_checks` 目录，也不得在缺少具体 risk / evidence gap 时重复或全量重跑。每个 check 在 Validation Plan 阶段判定为三态之一：

- `applicable`：当前变更 / 风险 / 验收要求需要执行；
- `not-applicable`：与本次范围无关，记录理由，不执行，不生成 Result；
- `already-covered`：满足严格复用条件（同一 head / 同一有效环境 / 被引用证据为可信 PASS / 其后无改动触及该 check 输入或依赖 / Evidence pointer 可追溯）后，引用既有可信 PASS，不重复执行，不生成新 PASS。

Registry `required_checks` 是**选择目录而非机械执行清单**：其项须经三态判定后才是本次实际检查集，且**不是每项都机械执行**。既有证据复用有效时，相同检查不得重复执行；修复后只精准重跑受影响检查与依赖链（precise rerun）。当发现 high-risk / 依赖未决 / 需 Owner 豁免时触发升级条件（escalation triggers）转 `owner-gate`。无具体 risk 或 evidence gap → **不得**全量或重复验证（no duplicate / full rerun）。

## Steps

1. **读取任务、Profile 与 Evidence Rule，先形成 Validation Plan**：读取根契约、当前 Issue/PR、Route ID 和 Registry validation profile；读取 active evidence-format rule；从 profile 获取 required checks，不自行发明默认构建、测试或编码命令；补充 Issue 明确的 task-specific checks。在逐项执行前，对每个 required/task-specific check 给出 disposition（applicable / not-applicable / already-covered）与证据指针，形成 Validation Plan；`required_checks` 目录经三态判定后才是本次实际检查集。
2. **核对基线与范围**：记录 base、head、changed files、平台、Scope 和工具版本；将每个 changed file 映射到允许范围；范围漂移、依赖未合并或事实冲突时标记 `BLOCKED`。
3. **建立执行顺序**：按 profile 和任务依赖确定检查顺序；构建失败只跳过依赖该构建产物的检查；独立检查在安全可行时继续；任何跳过项必须记录 `NOT-RUN` 或 `BLOCKED` 及原因。
4. **执行 Required Checks**：使用 profile 规定的精确命令或检查方法；raw CMake/CTest 只有在 profile、统一构建指南或明确诊断任务允许时才可使用。private-repository CI status freeze 生效时，任何 CI/Actions 状态读取要求均按根契约视为无效下位要求，不执行也不计为 required check 缺失。
5. **执行 Task-specific Checks**：按 Issue 验收启动、UI 状态、视觉、Schema、安装树、文档结构、发布制品或手工检查；无运行环境时记录 NOT-RUN，不使用截图、旧日志或 CI 状态冒充本次执行。
6. **记录证据**：每项记录 Check ID、Method、Environment、Expected、Actual、Result、Classification、Evidence 和 Limitation；长日志只给摘要与指针，不泄露凭据。
7. **分类失败**：`regression` / `pre-existing-defect` / `environment` / `infrastructure`；仅对本次实际执行且允许读取的验证证据分类，private-repository policy 禁止读取的 CI 状态不得进入分类输入。
8. **形成总体结论**：全部 required/验收检查 PASS 且无未裁决 Gate → 总体 PASS；任一 required FAIL → 总体 FAIL；required 无法执行 → 总体 NOT-RUN 或 BLOCKED。private-repository policy 排除的 CI 状态不是 required 执行项，不得因此产生 NOT-RUN/BLOCKED。
9. **GitHub 回写**：将证据表、总体结论、门禁判断和限制写回当前 Issue/PR；修复后只精准重跑受影响检查和必要依赖链（precise rerun），同时保留前次失败审计记录；无具体 risk 或 evidence gap 时，不得重复执行已 covered 的检查或全量重跑。

## Validation

验证本 Skill 自身执行完整性：

- Route ID 与 validation profile 可追溯；
- Evidence Rule 已读取且字段未被工具专属格式覆盖；
- required checks 来自 Registry，而不是本 Skill 的固定命令；
- changed files 与范围已核对；
- 每个 required/task-specific check 均有结果；
- 失败使用统一分类并有证据；
- NOT-RUN/BLOCKED 说明缺失能力、影响和风险；
- private-repository policy 生效时，CI 证据仅记录 `CI status not inspected by private-repository policy`，没有任何运行状态判断；
- 正式证据已写入当前 GitHub Issue/PR。

## GitHub write-back

推荐统一格式：包含 Task/Route、Profile、Base/Head、Environment、Check ID/Method/Expected/Actual/Result/Classification/Evidence 证据表、Overall（四态）、验证门禁是否满足。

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
- Code Review 审查证据充分性，不重新成为验证 Owner；
- GitHub Issue/PR 是正式事实源，工具目录和 Adapter 只承载附件。
