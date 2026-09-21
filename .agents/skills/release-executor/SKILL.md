---
name: release-executor
description: "Manual-only release checklist and evidence coordination for Huayan releases. This Skill may prepare release readiness records and Owner Gate summaries, but must not automatically bump versions, create tags, publish releases, upload release assets, or bypass manual acceptance."
---

# release-executor

## Purpose

为 Huayan / OpenHuayan 发布提供人工门禁检查清单、证据汇总和 Owner Gate 提请流程。

本 Skill 是 manual-only 发布治理 Skill。它可以组织发布检查、整理证据、发现阻塞项、准备发布说明草稿和 Owner Gate 摘要，但不能自动执行发布动作。

发布版本号修改、tag 创建、GitHub Release 创建、发布资产上传、正式发布公告、关闭发布门禁 Issue，都必须由明确授权的人类负责人执行或显式批准。

## When to use

- 发布门禁 Issue 或发布检查清单要求进行发布前复核。
- 需要汇总构建、测试、截图、录屏、人工验收和限制项证据。
- 需要判断发布是否满足提交 Owner Gate 的条件。
- 需要准备发布说明草稿、发布风险摘要或阻塞项清单。
- 需要复核版本号、tag、release notes、资产清单的一致性，但不直接修改或发布。

Do not use this Skill to execute an actual release without Owner Gate.

## Inputs

- 发布目标版本号或候选版本号。
- 发布门禁 Issue / PR。
- Release Gate 文档或发布检查清单。
- 构建、测试、可视化验证、截图、录屏和人工验收证据。
- 待发布变更摘要、关联 PR、关联 Issue、已知限制。
- Owner Gate 记录或发布负责人明确指令。

## Outputs

Default outputs:

- 发布门禁检查结果表。
- 阻塞项和风险清单。
- 证据缺口清单。
- 发布说明草稿。
- Owner Gate 提请摘要。
- 是否具备进入人工发布动作的建议。

Authorized outputs:

- 仅在明确授权时，准备版本号修改建议、tag 建议、release notes 文案或发布资产清单。
- 即使已授权准备内容，也不得自动创建 tag、GitHub Release 或上传资产，除非 Owner 明确要求执行该具体动作。

## Release Tag gate（F28 #2812）

- tag 命名以 `governance_policies.tag_policy.patterns` 为唯一事实源：product `vA.B.C.D`、ADS `ads-vA.B`、milestone `milestone/<programme>/<milestone>`；不匹配即 fail closed。
- 该 Skill 仍是 **manual Owner surface**：它可在明确授权下执行 exact tag action，但不得自行决定版本、自行 Release GO、绕过 HR-05 Acceptance，或上传/发布其它资产。
- **creation gate（逐项 fail closed）**：explicit Owner action；HR-05 Acceptance；exact main release commit；fresh tag absence（`fresh_absence_required_before_create=true`）；annotated tag only（`annotated_required=true`）；不得 move 既有 tag（`move_existing_tag_allowed=false`）；不得 delete immutable tag（`delete_existing_tag_allowed=false`）。
- **post-create readback**：ref readback（`refs/tags/<name>` exactly one）→ annotated tag object readback（`object.type == "tag"`）→ exact commit target readback（tag object 指向 exact accepted release commit）。
- **Tag 不能替代 main inclusion**：未进入 `main` 的内容不能打 release/completion tag；Tag 也不能反向把未发布内容变成发布事实。

## Permission model

### Manual-only by default

默认情况下，Agent 只能检查和整理，不得执行发布动作。

默认禁止：

- 修改版本号。
- 创建 Git tag。
- 推送 tag。
- 创建 GitHub Release。
- 发布或上传 release assets。
- 修改 release 分支保护或发布策略。
- 关闭发布门禁 Issue。
- 宣称发布完成。

### Owner Gate required

以下动作必须有 Owner Gate 或发布负责人明确授权：

- 版本号提升。
- 生成最终 release notes。
- 创建或推送 tag。
- 创建 GitHub Release。
- 上传二进制包、安装包或其他发布资产。
- 对外发布公告。
- 关闭发布门禁。
- 标记版本为 released。

授权必须明确到具体版本、具体动作和具体目标。泛泛的“检查发布”不等于“执行发布”。

## Steps

1. **确认发布范围**
   - 确认目标版本、发布门禁 Issue / PR、关联 milestone、候选提交或分支。
   - 若缺少正式发布 Issue / PR，停止并要求补齐。

2. **读取发布检查清单**
   - 收集 Release Gate、readiness checklist、manual acceptance、已知限制和 rollback 信息。

3. **检查验证证据**
   - 检查构建、测试、静态检查、可视化验证、截图、录屏、人工验收和平台覆盖情况。
   - 对缺失证据标记为 BLOCKED 或 NEEDS-EVIDENCE。

4. **整理阻塞项**
   - 任一关键证据缺失、测试失败、人工验收未完成、许可证或安全风险未处理，都必须阻塞发布。

5. **准备发布说明草稿**
   - 汇总新特性、修复项、已知限制、兼容性说明和回滚建议。
   - 草稿必须标记为 draft，不得作为正式发布公告。

6. **提请 Owner Gate**
   - 当检查项满足进入人工发布条件时，输出 Owner Gate 摘要。
   - Owner Gate 摘要必须包含：版本、候选提交、证据链接、阻塞项状态、已知风险和建议结论。

7. **记录结果**
   - 将发布检查结果回写到 GitHub Issue / PR。
   - Chat reply 只输出简短摘要和 GitHub 记录位置。

## Validation

- 发布检查结果已回写到 GitHub Issue / PR。
- 每项发布门禁均有 PASS / FAIL / BLOCKED / NOT-RUN / N/A 状态。
- 所有 PASS 项都有可追溯证据。
- 所有 NOT-RUN 或 BLOCKED 项都有原因。
- Owner Gate 触发项已列出。
- 未自动修改版本号、未创建 tag、未创建 release、未上传资产。

## Forbidden

Do not:

- Automatically bump versions.
- Automatically create or push tags.
- Automatically create GitHub Releases.
- Automatically upload release assets.
- Claim a release is complete without Owner Gate.
- Close release gate Issues without explicit authorization.
- Treat draft release notes as official release notes.
- Skip manual acceptance because build or tests passed.
- Hide failed, skipped, or unavailable validation evidence.
- Store release process records in long-lived docs instead of GitHub Issue / PR.

## Stop conditions

Stop and request Owner / release owner clarification when:

- Target version is unclear.
- Release gate Issue or PR is missing.
- Candidate commit, branch, or artifact source is unclear.
- Required validation is missing or failed.
- Manual acceptance is incomplete.
- Version bump, tag, GitHub Release, or asset upload is requested without explicit Owner Gate.
- Release scope changed during the task.
- Security, license, dependency, packaging, or rollback risk is unresolved.

## Evidence examples

Release readiness summary:

```markdown
Release readiness for vX.Y.Z:

- Candidate: <commit-or-pr>
- Build: PASS / evidence link
- Tests: PASS / evidence link
- Manual acceptance: BLOCKED / missing runtime screenshot
- Known limitations: ...
- Owner Gate: required / pending
- Recommendation: do not release until manual acceptance evidence is complete

No version bump, tag, release, or asset upload was performed.
```

Owner Gate request:

```markdown
Owner Gate request for vX.Y.Z:

- Candidate commit: ...
- Release notes draft: ...
- Evidence summary: ...
- Blocking issues: none / listed
- Explicit actions requested from Owner:
  - approve version bump
  - approve tag creation
  - approve GitHub Release creation
```

## 3O alignment

- `planning` may prepare the release task plan, but cannot authorize release.
- `validation` and `local-validation` provide evidence, but cannot replace manual acceptance.
- `screenshot-capture` and `screen-recording` may prepare evidence, but release-executor must check provenance and privacy boundaries.
- OpenCode may prepare release-related diffs only in an authorized PR.
- Owner Gate remains the final release authority.
