---
name: code-review
description: Canonical read-only pre-merge review of one Huayan Pull Request against its linked Issue, complete diff, active rules, and validation evidence.
---

# code-review

## Purpose

对**当前一个 Pull Request**执行 pre-merge 只读审查，核对范围、正确性、契约同步、验证证据，以及由 changed files 触发的安全、许可证、QML/CMake、workflow 和文档专项检查。

本 Skill 是 `review.pr` route 的唯一 active Owner。它不修改代码、不执行 Audit 生命周期、不批准或合并 PR，也不替代 `validation`。

## When to use

- 当前 PR 已有 linked Issue、完整 diff 和可读验证证据；
- PR 转 Ready 前的独立审查；
- 实现 Agent 需要只读 self-review 后返回 Coding 修复；
- PR 更新后需要针对新 head 重新审查；
- 兼容入口 `pr-review`、`ci-workflow-review` 或 `security-buddy` 被用于当前 PR 时。

周期、里程碑、事后或跨任务制度检查应显式使用 `audit`，不得加载本 Skill 代替。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| PR / linked Issue | GitHub | PR、Issue、范围、非范围、验收和动态裁决可读 |
| Base / Head SHA | GitHub / Git | 固定审查基线 |
| Changed files / full patch | PR | 必须完整，不能只看摘要 |
| Gate / dependencies | GitHub | Atomic、Owner Gate、前置 PR 和开放冲突 |
| Validation profile / evidence | Registry / PR | required checks、环境、退出码、结果、分类与限制 |
| Active rules | Registry | review.pr route、conditional rules、cross-cutting rules |
| Effective facts | Docs / machine facts | 仅加载与本 PR 变更相关的事实 |
| Conditional assets | Changed files | QML、CMake、dependency、workflow、security、docs 等按需加载 |

获取方式可以是 GitHub Connector/API、local git 或受控 CLI；`gh` 不是能力前提。

## Outputs

### Finding severity

唯一使用：

- `Blocker`：必须修复或取得当前 Owner 对该 finding 的明确豁免；
- `Important`：应在当前 PR 修复；延期需独立 Issue 与授权理由；
- `Normal`：非阻断改进，不得掩盖真实风险；
- `Info`：事实说明或无需行动。

每个 finding 必须包含：Finding ID、Severity、Path:Line/可复核对象、事实与影响、证据、Required action、Blocking。

### Review conclusion

只能使用：

- `BLOCKED`
- `NEEDS-REWORK`
- `NO-BLOCKING-FINDINGS`
- `INCOMPLETE-EVIDENCE`

`NO-BLOCKING-FINDINGS` 不等于批准、合并授权或 Validation PASS。

## Steps

1. **确认可审查性**
   - 核对 PR、linked Issue、base/head、完整 changed files/patch、Gate、依赖和验证证据；
   - 缺失 linked Issue、完整 diff 或关键证据时输出 `INCOMPLETE-EVIDENCE`；
   - head 变化后旧 review 失效，必须基于新 head 重审。

2. **范围映射**
   - 将每个 changed file 和主要 hunk 映射到 Issue 目标与验收；
   - 检查禁止范围、无关重构、依赖越界和多目标混入；
   - 无法解释的文件或 hunk 形成 finding。

3. **正确性与契约**
   - 检查正常路径、错误路径、边界条件、资源生命周期和兼容性；
   - 核对 Schema/API/CMake/tests/docs/manifest 与实现同步；
   - 不根据局部代码覆盖上位产品、模型或架构事实。

4. **验证充分性**
   - 按 Registry validation profile 和 Issue task-specific checks 审查方法、环境、退出码、Actual、Result、Classification 和 Limitation；
   - 不重新成为 Validation Owner，也不把红色/绿色 CI 状态当作完整证据；
   - 可执行只读复核或核对日志/制品，但不修改被测对象。

5. **按 changed files 进行专项检查**
   - QML/UI：resource/qmldir/import、状态、启动与视觉证据；
   - CMake/build/package：target、source、resource、dependency、Scope、install、test；
   - Dependency：来源、版本、SPDX/许可证、离线性、供应链和 Owner Gate；
   - Workflow：permissions、secrets、runner、trigger、checkout、外部访问与 Owner Gate，按实际用途判断，不使用无上下文绝对结论；
   - Security：凭据、注入、路径遍历、日志泄露、敏感数据和不安全默认值；
   - Docs/Schema：事实 Owner、元数据、链接、字段和变更同步。

6. **形成 findings**
   - 合并重复问题，按 Blocker → Important → Normal → Info 排序；
   - 使用项目唯一 severity；可附 CWE/OWASP 类别，但不得建立第二套安全等级；
   - 新 QML 未注册等问题按实际不可达和验收影响判断，不固定为某一等级。

7. **输出结论并回写 PR**
   - 有 Blocker：`BLOCKED`；
   - 无 Blocker但有需当前 PR 修复的 Important：`NEEDS-REWORK`；
   - 证据不足：`INCOMPLETE-EVIDENCE`；
   - 其余：`NO-BLOCKING-FINDINGS`；
   - 实现 Agent在 self-review 中发现问题时，退出 Review 并返回 Coding 修复；Review Skill 本身不写代码。

## Validation

- linked Issue、base/head、完整 diff 和 changed-file count 已记录；
- 每个主要 hunk 能映射到范围或形成 finding；
- Validation profile 与证据已核对，但未被本 Skill重跑为第二 Owner；
- 条件专项只在相关 changed files/风险触发时执行；
- 每个 finding 字段完整、去重并使用唯一 severity；
- Conclusion 与 findings/evidence 一致；
- Review 基于当前 head；
- Reviewer 未修改代码、approve、merge、close 或改变 PR 状态。

## GitHub write-back

在当前 PR 回写：

```markdown
## Code Review

- PR / Issue: #<pr> / #<issue>
- Base / Head: <base> / <head>
- Route / Profile: review.pr / review
- Changed files: <count>
- Gate / Dependencies: <summary>
- Validation evidence: <summary>

| ID | Severity | Path:Line / Object | Finding & Impact | Evidence | Required Action | Blocking |
|---|---|---|---|---|---|---|

- Conditional review: QML / CMake / dependency / workflow / security / docs
- Conclusion: BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE
- Unresolved blockers / evidence gaps: <list>
```

## Forbidden

- 修改代码、测试、workflow、Issue/PR 内容来消除 finding；
- approve、merge、close、改变 Ready/Draft 状态或代替 Owner/PO 裁决；
- 审查 linked Issue 之外的仓库历史、里程碑或跨任务制度执行；
- 只看 changed filenames、PR 摘要或部分 patch 就给无阻断结论；
- 自行重跑并改写 Validation 结果为第二套完成定义；
- 使用 Block/Warn/OWASP severity 等平行等级；
- 复述真实凭据或敏感数据；
- 将“常见 runner/permission 配置”无条件判安全或危险。

## Stop conditions

- 无 linked Issue 或无法确定范围；
- full diff/patch 不完整；
- base/head 变化使审查基线失效；
- 依赖 PR、Owner Gate 或 required validation 未决；
- 发现真实凭据，必须停止复述并进入安全处置；
- 需要改变产品、模型、架构、安全策略或权限才能判断；
- 证据来源互斥或无法验证；
- 当前请求实际是周期/事后审计，应转交 `audit`。
