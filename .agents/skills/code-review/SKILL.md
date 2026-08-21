---
name: code-review
description: Canonical read-only pre-merge review of one Huayan Pull Request against its linked Issue, complete diff, active rules, and validation evidence.
contract_version: "1"
ownership: pr-review-findings
consumes: pr-record|linked-issue|full-diff|validation-evidence|active-rules
produces: review-record
handoff_to: coding|validation|pr|owner-gate
---

# code-review

## Purpose

对**当前一个 Pull Request**执行 pre-merge 只读审查，核对范围、正确性、契约同步、验证证据，以及由 changed files 触发的安全、许可证、QML/CMake、workflow 和文档专项检查，输出 `review-record`。本 Skill 是 `review.pr` route 的唯一 active Owner，不修改代码、不执行 Audit 生命周期、不批准或合并 PR，也不替代 `validation`；只输出 review-record。

### Private-repository CI status freeze

Owner Decision #2087 生效期间，只要 `skawu/huayan` visibility 仍为 `private`，Code Review **不得读取、查询、轮询、判断或引用 CI/Actions/Checks 执行状态**，也不得访问 workflow run/job/step/log/artifact/check-run/commit combined status 等状态接口。Review 只能审查 PR/Issue、完整 diff、Validation 已形成的允许证据以及 workflow 静态定义；CI 状态不得形成 finding、evidence gap、阻断或放行依据。正式 review 仅记录：`CI status not inspected by private-repository policy`。只有确认 repository visibility=`public` 后才恢复按届时规则检查 CI 状态。

## When to use

- 当前 PR 已有 linked Issue、完整 diff 和可读验证证据。
- 需要独立 pre-merge 只读审查，或实现 Agent 需要只读 self-review 后返回 Coding 修复。
- PR 更新后需针对新 head 重新审查。
- 兼容入口 `pr-review`、`ci-workflow-review` 或 `security-buddy` 被用于当前 PR 时。

周期、里程碑、事后或跨任务制度检查应显式使用 `audit`，不得加载本 Skill 代替。

## Inputs

- `pr-record`：PR 编号、base/head、状态与证据指针。
- `linked-issue`：Issue 的范围、非范围、验收和动态裁决。
- `full-diff`：完整 changed files/patch。
- `validation-evidence`：required checks、环境、退出码、结果、分类与限制。
- `active-rules`：review.pr route、conditional rules、cross-cutting rules。

获取方式可以是 GitHub Connector/API、local git 或受控 CLI；`gh` 不是能力前提。private-repository CI status freeze 生效时，任何获取方式都不得访问 CI/Actions/Checks 执行状态接口。

## Outputs

`review-record`：Finding severity 唯一使用 `Blocker`/`Important`/`Normal`/`Info`；Review conclusion 唯一使用 `BLOCKED`/`NEEDS-REWORK`/`NO-BLOCKING-FINDINGS`/`INCOMPLETE-EVIDENCE`。`NO-BLOCKING-FINDINGS` 不等于批准、合并授权或 Validation PASS。

## Contract

本 Skill 是 `pr-review-findings` 的唯一 Owner，只产生 `review-record`。它对一个 PR 的固定 base/head 和完整 diff 做只读 pre-merge 审查，核对范围、正确性、契约同步、证据充分性和条件专项，输出 finding 与 `BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE` review-record。不得修改代码/测试/Issue/PR，不得执行 Validation、改变 Draft/Ready、approve、merge、close 或批准 Owner waiver；head 变化后旧 review-record 失效。

## 首答 Gate envelope（冻结）

Code Review 在形成 findings / conclusion **之前**，首个正式 `review-record` 必须显式包含以下 10 项首答 Gate envelope（顺序不限，但每一项都须有真实值，不得省略或占位）：

1. **Registry source**：本次审查所依据 Registry 指针（`.agents/registry.json` 或等价机器事实源）。
2. **Route ID** = `review.pr`：唯一任务路由标识，不得替换为其它 route。
3. **Validation profile** = `review`：本次审查采用的验证画像，禁止误用 `governance` 等全量画像。
4. **canonical task classification / claimability**：该 PR 对应任务是否 atomic-task、可 claim 性结论。
5. **Atomic Task Gate**：是否已满足 Atomic Task Gate 条件（范围、验收、依赖、分支）。
6. **Owner Gate**：`not-required` 或已有明确批准；无未裁决 Owner Gate。
7. **branch decision**：**read-only review，不创建 / 不切换实现分支**，仅记录 PR base/head；审查者不得借 review 改动仓库或分支状态。
8. **Machine precheck**：真实 command / result / exit code / diagnostics，不得虚拟或摘要替代。
9. **active Skill**：唯一 `code-review`；不得加载与 review 互斥或越界的 Skill。
10. **private repo 固定记录**：当 repository visibility=`private` 时固定记录 `CI status not inspected by private-repository policy`。

首答 Gate envelope **不改变 Review Owner 边界**：Review 不修改代码 / 测试 / Issue / PR 内容，不 approve / merge / Ready / close，不变成第二 Validation Owner。缺失上述任一核心项（1–10）的 review-record 视为首答 envelope 不完整，须在补充后再给结论。

## Steps

1. **确认可审查性**：核对 PR、linked Issue、base/head、完整 changed files/patch、Gate、依赖和验证证据。先按「首答 Gate envelope（冻结）」输出 10 项，再进入后续步骤；缺失任一核心项时不得给结论。缺失 linked Issue、完整 diff 或关键证据时输出 `INCOMPLETE-EVIDENCE`；head 变化后旧 review 失效，须基于新 head 重审。private-repository policy 排除的 CI 状态不属于关键证据，不得因未读取 CI 而判证据不完整。
2. **范围映射**：将每个 changed file 和主要 hunk 映射到 Issue 目标与验收；检查禁止范围、无关重构、依赖越界和多目标混入。无法解释的文件或 hunk 形成 finding。
3. **正确性与契约**：检查正常/错误路径、边界条件、资源生命周期和兼容性；核对 Schema/API/CMake/tests/docs/manifest 与实现同步。不根据局部代码覆盖上位产品、模型或架构事实。
4. **验证充分性**：按 Registry validation profile 与 task-specific checks 审查方法、环境、退出码、Actual、Result、Classification、Limitation。不重跑为第二 Validation Owner；private-repository CI status freeze 生效时不读取红/绿/失败/跳过/0-step 等 CI 状态，也不把其缺失视为 evidence gap。Review 只判断证据充分性：无具体 risk 或 evidence gap 时，不得要求作者重复执行已 covered 的检查或全量重跑验证。
5. **按 changed files 专项检查**：QML/UI（resource/qmldir/import、状态、视觉证据）；CMake/build/package（target、source、resource、dependency、Scope、install、test）；Dependency（来源、版本、SPDX/许可证、离线性、供应链、Owner Gate）；Workflow（仅静态检查 permissions、secrets、runner、trigger、checkout、外部访问、Owner Gate，不读取执行状态）；Security（凭据、注入、路径遍历、日志泄露、敏感数据、不安全默认值）；Docs/Schema（事实 Owner、元数据、链接、字段同步）。
6. **形成 findings**：合并重复，按 Blocker→Important→Normal→Info 排序。使用项目唯一 severity，可附 CWE/OWASP 类别但不建第二套安全等级。
7. **输出结论并回写 PR**：有 Blocker→`BLOCKED`；无 Blocker 但有需当前 PR 修复的 Important→`NEEDS-REWORK`；证据不足→`INCOMPLETE-EVIDENCE`；其余→`NO-BLOCKING-FINDINGS`。self-review 发现问题时退出 Review 返回 Coding 修复；Review Skill 本身不写代码。

## Validation

- linked Issue、base/head、完整 diff 和 changed-file count 已记录。
- 每个主要 hunk 能映射到范围或形成 finding。
- Validation profile 与证据已核对，但未重跑为第二 Owner。
- private-repository policy 生效时，没有读取或判断任何 CI/Actions/Checks 执行状态，并记录固定说明。
- 条件专项只在相关 changed files/风险触发时执行。
- 每个 finding 字段完整、去重并使用唯一 severity。
- Conclusion 与 findings/evidence 一致；Review 基于当前 head。
- Reviewer 未修改代码、approve、merge、close 或改变 PR 状态。

## GitHub write-back

在当前 PR 回写：

```markdown
## Code Review

- PR / Issue: #<pr> / #<issue>
- Base / Head: <base> / <head>
- Route / Profile: review.pr / review
- Changed files: <count>
- Conclusion: BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE

### Findings

| ID | Severity | Object / Path | 事实与影响 | Evidence | Required action | Blocking |
|----|----------|---------------|------------|----------|-----------------|----------|
| <ID> | <Severity> | <Object / Path> | <事实与影响> | <Evidence> | <Required action> | <Blocking> |

### Validation / Evidence gaps

- <未覆盖的验证项或证据缺口，或 "none">
```

private-repository policy 生效时另记：`CI status not inspected by private-repository policy`。

## Forbidden

- private-repository CI status freeze 生效时读取、查询、轮询、判断或引用任何 CI/Actions/Checks 执行状态，或通过其他工具/Agent 绕过该限制。
- 修改代码、测试、workflow、Issue/PR 内容来消除 finding。
- approve、merge、close、改变 Ready/Draft 状态或代替 Owner/PO 裁决。
- 审查 linked Issue 之外的仓库历史、里程碑或跨任务制度执行。
- 只看 changed filenames、PR 摘要或部分 patch 就给无阻断结论。
- 自行重跑并改写 Validation 结果为第二套完成定义，或使用 Block/Warn/OWASP 平行等级。
- 复述真实凭据或敏感数据；将"常见 runner/permission 配置"无条件判安全或危险。

## Stop conditions

- 无 linked Issue 或无法确定范围，或 full diff/patch 不完整。
- base/head 变化使审查基线失效。
- 依赖 PR、Owner Gate 或 required validation 未决。
- 发现真实凭据，必须停止复述并进入安全处置。
- 需要改变产品、模型、架构、安全策略或权限才能判断，或证据来源互斥。
- 当前请求实际是周期/事后审计，应转交 `audit`。

## Risk-Proportional Validation Policy（冻结）

本 Skill 在审查验证证据充分性时遵循风险比例选择语义，不得机械全跑 `required_checks` 目录，也不得在缺少具体 risk / evidence gap 时要求作者重复或全量重跑。每条验证证据在 Validation Plan 阶段应可判定为三态之一：

- `applicable`：本次风险/改动确需该检查，审查其真实 command / 结果 / 退出码，才进入 Result evidence。
- `not-applicable`：与本次 diff / route / profile 无关，给出理由，不执行、不计入 evidence gap、不生成 Result（禁止用 `NOT-RUN` 表示正常 not-applicable）。
- `already-covered`：满足严格复用条件（同一 head / 同一有效环境+范围 / 被引用证据为可信 PASS / 其后无改动触及该 check 输入·依赖·受测契约 / Evidence pointer 可追溯）后，引用既有可信 PASS，不重复要求执行、不生成新的 PASS（禁止用 `PASS` 冒充 evidence reuse）。

Registry `required_checks` 是**选择目录而非机械执行清单**：其项须经上述三态判定后才构成本次实际检查集，且**不是每项都机械执行**。既有证据复用（existing evidence reuse）有效时，相同检查不得重复要求；修复后只精准重跑受影响检查与必要依赖链（precise rerun），不要求无关项。当审查发现 high-risk / 依赖未决 / 需要 Owner 豁免时，触发升级条件（escalation triggers）转 `owner-gate`。无具体 risk 或 evidence gap → **不得**要求作者再跑一遍全量或重复验证（no duplicate / full rerun）。本 Skill 审查证据充分性，不自行重跑并改写为第二套完成定义、第二 profile 事实源或第二 checker。

## Handoff

- 有阻断需修复 → `coding` / `validation`。
- 无阻断或结论已记录 → `pr`。
- 需 Owner/PO 豁免或权限决策 → `owner-gate`。
