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
- `validation-evidence`：Validation Plan、applicable Executed Results、环境、退出码、结果、分类与限制。
- `active-rules`：review.pr route、conditional rules、cross-cutting rules。

获取方式可以是 GitHub Connector/API、local git 或受控 CLI；`gh` 不是能力前提。private-repository CI status freeze 生效时，任何获取方式都不得访问 CI/Actions/Checks 执行状态接口。

## Outputs

`review-record`：Finding severity 唯一使用 `Blocker`/`Important`/`Normal`/`Info`；Review conclusion 唯一使用 `BLOCKED`/`NEEDS-REWORK`/`NO-BLOCKING-FINDINGS`/`INCOMPLETE-EVIDENCE`。`NO-BLOCKING-FINDINGS` 不等于批准、合并授权或 Validation PASS。

## Contract

本 Skill 是 `pr-review-findings` 的唯一 Owner，只产生 `review-record`。它对一个 PR 的固定 base/head 和完整 diff 做只读 pre-merge 审查，核对范围、正确性、契约同步、证据充分性和条件专项，输出 finding 与 `BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE` review-record。不得修改代码/测试/Issue/PR，不得执行 Validation、改变 Draft/Ready、approve、merge、close 或批准 Owner waiver；head 变化后旧 review-record 失效。

Review 是独立的**证据充分性判断者**，不得成为第二 Validation Owner，不得自行重跑验证并改写为第二套完成定义。若需要额外验证，必须指出具体 changed surface、risk 或 evidence gap，并把执行交回 `validation`；“更稳妥”“再跑一遍全量”“多跑一些测试”不是合法理由。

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

首答 Gate envelope **不改变 Review Owner 边界**：Review 不修改代码 / 测试 / Issue / PR 内容，不 approve / merge / Ready / close，**不得成为第二 Validation Owner**。缺失上述任一核心项（1–10）的 review-record 视为首答 envelope 不完整，须在补充后再给结论。

## Risk-Proportional Validation Policy（冻结）

Review 审查 Validation 的风险比例选择是否符合 canonical contract，但不替代 Validation 做选择或执行：

- Registry `required_checks` 是唯一 check catalog：每项必须先判 applicability，但不是每项都机械执行；
- 每个 required/task-specific check 必须有 Validation Plan 行：`Check ID / Disposition / Reason / Evidence pointer`；
- `Disposition=applicable`：需要本次 Executed Result；
- `Disposition=not-applicable`：需要具体无因果关系 Reason，不应生成 Result；always-on hard gate 不得仅因成本高而使用此 disposition；
- `Disposition=already-covered`：不生成新的 Result/PASS；只有以下 **5 条全部满足**才可接受：
  1. 同一 current head；
  2. 同一有效 environment / tested scope；
  3. 引用证据本身是可信 PASS；
  4. 该 PASS 之后没有改动触及 check 的输入、依赖或受测契约；
  5. Evidence pointer 可追溯到正式证据。

任一条件不能证明，Review 必须把该 reuse 视为 evidence gap；禁止接受来源相似、环境近似、语义等价等宽泛描述代替 5 条证明。

修复后只精准重跑受影响 check 与必要依赖链（precise rerun）。只有跨模块/shared contract/Schema/security/release/build toolchain/high-impact 变化或明确 evidence gap 才支持扩展验证，并必须记录 escalation trigger。无具体 risk/evidence gap 时，Review **不得**要求重复执行已 covered checks、全量重跑或“再跑一遍”。

## Steps

1. **确认可审查性**：核对 PR、linked Issue、base/head、完整 changed files/patch、Gate、依赖和验证证据。先按「首答 Gate envelope（冻结）」输出 10 项，再进入后续步骤；缺失任一核心项时不得给结论。缺失 linked Issue、完整 diff 或关键证据时输出 `INCOMPLETE-EVIDENCE`；head 变化后旧 review 失效，须基于新 head 重审。private-repository policy 排除的 CI 状态不属于关键证据，不得因未读取 CI 而判证据不完整。
2. **范围映射**：将每个 changed file 和主要 hunk 映射到 Issue 目标与验收；检查禁止范围、无关重构、依赖越界和多目标混入。无法解释的文件或 hunk 形成 finding。
3. **正确性与契约**：检查正常/错误路径、边界条件、资源生命周期和兼容性；核对 Schema/API/CMake/tests/docs/manifest 与实现同步。不根据局部代码覆盖上位产品、模型或架构事实。
4. **验证充分性**：按 Registry profile 与 task-specific checks 审查 `Validation Plan + Executed Results`：
   - 每个 check 是否有合法 Plan disposition；
   - `applicable` 是否有真实 Method/Environment/Actual/Result；
   - `not-applicable` 是否有充分 Reason 且没有伪造 NOT-RUN/PASS；
   - `already-covered` 是否满足 5 条严格 reuse 条件且没有新造 PASS；
   - Overall 是否按 Plan dispositions 与 applicable Results 联合判定。
   Review 不重跑为第二 Validation Owner；private-repository policy 生效时不读取任何 CI runtime，也不把其缺失视为 evidence gap。
5. **按 changed files 专项检查**：QML/UI（resource/qmldir/import、状态、视觉证据）；CMake/build/package（target、source、resource、dependency、Scope、install、test）；**构建证据来源（#2235/#2236）**：凡含 C/C++/Qt/QML/CMake 产品代码或构建目标的 PR，审查其验证证据是否来自统一入口 `build.cmd`（Windows）/ `./build.cmd`（POSIX）；若作者以裸 `cmake`/`ninja`/`make`/`msbuild`/直接 `ctest`/自造脚本/IDE 私有 build action 作为产品构建或验收证据，且无 `build.cmake` 窄例外授权，应形成 finding（必要时 Blocker）；Dependency（来源、版本、SPDX/许可证、离线性、供应链、Owner Gate）；Workflow（仅静态检查 permissions、secrets、runner、trigger、checkout、外部访问、Owner Gate，不读取执行状态）；Security（凭据、注入、路径遍历、日志泄露、敏感数据、不安全默认值）；Docs/Schema（事实 Owner、元数据、链接、字段同步）。
6. **形成 findings**：合并重复，按 Blocker→Important→Normal→Info 排序。使用项目唯一 severity，可附 CWE/OWASP 类别但不建第二套安全等级。任何新增验证要求必须在 finding 中明确写出具体 risk/evidence gap 与所需 check。
7. **输出结论并回写 PR**：有 Blocker→`BLOCKED`；无 Blocker 但有需当前 PR 修复的 Important→`NEEDS-REWORK`；证据不足→`INCOMPLETE-EVIDENCE`；其余→`NO-BLOCKING-FINDINGS`。self-review 发现问题时退出 Review 返回 Coding/Validation；Review Skill 本身不写代码。

## Validation

- linked Issue、base/head、完整 diff 和 changed-file count 已记录；
- 每个主要 hunk 能映射到范围或形成 finding；
- Validation Plan 与 Executed Results 已按 Plan/Result 分层核对；
- `already-covered` 的 5 条复用条件已逐项核对；
- Reviewer 未自行重跑为第二 Validation Owner；
- private-repository policy 生效时，没有读取或判断任何 CI/Actions/Checks 执行状态，并记录固定说明；
- 条件专项只在相关 changed files/风险触发时执行；
- 每个 finding 字段完整、去重并使用唯一 severity；
- Conclusion 与 findings/evidence 一致；Review 基于当前 head；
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

- <具体 risk/evidence gap 与所需 check，或 "none">
```

private-repository policy 生效时另记：`CI status not inspected by private-repository policy`。

## Forbidden

- private-repository CI status freeze 生效时读取、查询、轮询、判断或引用任何 CI/Actions/Checks 执行状态，或通过其他工具/Agent 绕过该限制；
- 修改代码、测试、workflow、Issue/PR 内容来消除 finding；
- approve、merge、close、改变 Ready/Draft 状态或代替 Owner/PO 裁决；
- 审查 linked Issue 之外的仓库历史、里程碑或跨任务制度执行；
- 只看 changed filenames、PR 摘要或部分 patch 就给无阻断结论；
- 自行重跑并改写 Validation 结果为第二套完成定义；
- 没有具体 risk/evidence gap 就要求“更多测试”“再跑一次全量”“更稳妥地全部验证”；
- 接受 `not-applicable/already-covered` 被塞入四态 Result；
- 接受未证明 5 条复用条件的 `already-covered`；
- 使用 Block/Warn/OWASP 平行等级；
- 复述真实凭据或敏感数据；将“常见 runner/permission 配置”无条件判安全或危险。

## Stop conditions

- 无 linked Issue 或无法确定范围，或 full diff/patch 不完整；
- base/head 变化使审查基线失效；
- 依赖 PR、Owner Gate 或 required validation 未决；
- 发现真实凭据，必须停止复述并进入安全处置；
- 需要改变产品、模型、架构、安全策略或权限才能判断，或证据来源互斥；
- 当前请求实际是周期/事后审计，应转交 `audit`。

## Handoff

- 有实现阻断 → `coding`；
- 有具体 validation evidence gap → `validation`，并明确 risk/gap/check；
- 无阻断或结论已记录 → `pr`；
- 需 Owner/PO 豁免或权限决策 → `owner-gate`。
