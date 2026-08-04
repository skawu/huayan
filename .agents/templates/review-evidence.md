# Code Review Evidence 回写模板

## 基本信息

- PR / Issue：#<pr> / #<issue>
- Reviewer：<人工或 Agent>
- Route / Profile：`review.pr` / `review`
- Base / Head：<base> / <head>
- Changed files：<count>
- Review time：<timestamp>

## Gate 与依赖

- Atomic Task Gate：<classification / claimability / link>
- Owner Gate：<status / link>
- 前置 PR / 依赖：<merged-main / pending / none>
- 同范围开放 PR：<none / list>

## Review scope

- Issue 目标与验收：<summary>
- 允许范围：<files/modules>
- 禁止范围：<summary>
- 完整 diff 可读：yes / no
- Head 是否在审查期间变化：yes / no

## Validation evidence summary

- Profile required checks：<summary>
- Task-specific checks：<summary>
- PASS / FAIL / NOT-RUN / BLOCKED：<counts>
- Failure classification / limitations：<summary>
- Evidence gaps：<none / list>

## Findings

| ID | Severity | Path:Line / Object | Finding & Impact | Evidence | Required Action | Blocking |
|---|---|---|---|---|---|---|
| CR-001 | Blocker / Important / Normal / Info | <path:line> | <fact + impact> | <pointer> | <action> | yes / no |

## Conditional review

| Area | Triggered | Result / Findings |
|---|---|---|
| QML / UI | yes / no | <summary> |
| CMake / build / package | yes / no | <summary> |
| Dependency / license | yes / no | <summary> |
| Workflow | yes / no | <summary> |
| Security | yes / no | <summary> |
| Docs / Schema | yes / no | <summary> |

## 结论

- Conclusion：BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE
- Unresolved blockers：<none / list>
- Unresolved evidence gaps：<none / list>
- Owner waiver：<none / GitHub link>
- Reviewer actions：read-only；未修改、未批准、未合并

> 本模板不固定文本编码、Agent 资产或 PR 回写为所有 PR 的三项验证；实际检查由 Registry validation profile 和当前 Issue 验收决定。
