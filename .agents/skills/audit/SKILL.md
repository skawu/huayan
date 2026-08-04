---
name: audit
description: Manual-only, read-only Huayan governance audit across completed tasks, milestones, periods, or explicitly defined control samples.
---

# audit

## Purpose

对**已完成任务集合、里程碑、时间区间、Agent 输出批次或治理制度**执行事后、周期或跨任务审计，评估可追溯性、制度执行、例外授权、重复缺陷和改进机会。

本 Skill 不承担当前 PR 的 pre-merge review，不进入 `review.pr` route，不修改被审计对象，不执行发布或修复。

## When to use

仅在以下任一条件明确存在时手动加载：

- 独立 Audit Issue 定义了 scope、period、sample/corpus 和 controls；
- Owner/PO 明确要求里程碑、周期、事后或跨任务审计；
- 需要统计 Gate、Preflight、Validation、Review、合并或分支生命周期的制度执行情况；
- 需要对一组已完成事实进行安全、workflow、许可证或治理专项抽样。

当前单个 PR 的合并前审查必须使用 `code-review`。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Audit Issue / Owner instruction | GitHub | scope、period、sample/corpus、criteria、controls 和授权 |
| Completed Issue/PR set | GitHub | 编号、状态、base/head、合并和分支记录 |
| Governance baseline | AGENTS / Registry / Rules | 适用版本和生效区间明确 |
| Evidence corpus | Issue/PR comments / artifacts | Gate、Preflight、Validation、Review、Owner waiver 等 |
| Sampling method | Audit plan | 全量或可复核抽样方式 |
| Conditional controls | Audit plan | security/workflow/license/release 等仅在明确范围内执行 |

## Outputs

### Finding severity

与 Code Review 共用项目唯一 finding severity：

- `Blocker`
- `Important`
- `Normal`
- `Info`

Audit 中的 Blocker 表示治理或合规风险需要立即建立纠正任务，不代表本 Skill直接阻止某个当前 PR。

### Audit conclusion

只能使用：

- `PASS`
- `IMPROVEMENT-REQUIRED`
- `NON-COMPLIANT`
- `INCOMPLETE-EVIDENCE`

输出还包括审计范围、样本、controls、例外、证据缺口、聚合指标、findings 和独立纠正 Issue 建议/编号。

## Steps

1. **定义审计计划**
   - 固定 scope、period、sample/corpus、criteria、controls 和适用治理版本；
   - 明确全量/抽样方法、排除项和证据来源；
   - 缺少计划时不开始审计。

2. **建立事实清单**
   - 收集已完成 Issue/PR、Gate、Route、Preflight、Validation、Review、Owner waiver、合并和分支生命周期记录；
   - 记录缺失或不可访问证据，不以聊天或 memory 补造。

3. **检查制度执行**
   - 按审计 controls 检查 Atomic Gate、Owner Gate、route、范围、validation profile、Evidence、review、合并和 Issue/分支闭环；
   - 不逐 hunk 重新执行当前 PR Code Review；
   - 只使用审计期内实际生效的规则。

4. **聚合跨任务模式**
   - 识别重复缺陷、异常豁免、范围漂移、证据缺口、工具/Runner 问题和制度误用；
   - 区分单例与系统性问题；
   - 记录分母、样本量和推断限制。

5. **执行条件专项 controls**
   - 只有 Audit plan 明确包含时，才检查 security、workflow、license、release 或其他专项；
   - 专项审计面向 corpus 和制度执行，不复制当前 PR 的逐 hunk checklist；
   - 发现真实凭据时停止复述并转安全处置。

6. **形成 findings 与例外**
   - 每项记录 ID、severity、control、sample/object、事实、影响、证据、例外授权和纠正建议；
   - 去重并区分已授权例外、未授权偏离和证据不足；
   - 不修改被审计 Issue/PR、代码或配置。

7. **输出结论和纠正路径**
   - 全部 controls 满足且证据完整：PASS；
   - 有非合规但未达到制度失效：IMPROVEMENT-REQUIRED；
   - 存在重大/系统性未授权偏离：NON-COMPLIANT；
   - 样本/事实无法支撑结论：INCOMPLETE-EVIDENCE；
   - 需要修复时创建或建议独立 Issue，当前 Audit 不直接实现。

## Validation

- 存在明确 Audit Issue/指令和计划；
- scope、period、sample/corpus、criteria、controls 可复核；
- 使用了正确治理版本；
- findings 只基于 GitHub/仓库/制品事实；
- 统计包含样本量、分母和限制；
- conditional controls 未被无条件应用；
- Audit 未调用 Code Review、未逐 hunk 审当前 PR、未修改被审对象；
- Conclusion 与 findings/evidence 一致；
- 纠正项以独立 Issue 建议或编号回写。

## GitHub write-back

在 Audit Issue 回写：

```markdown
## Governance Audit

- Scope / Period: <...>
- Sample / Corpus: <method + count>
- Baseline / Controls: <governance version + list>
- Exclusions / Limitations: <...>

| ID | Severity | Control | Sample/Object | Finding & Impact | Evidence / Exception | Corrective Action |
|---|---|---|---|---|---|---|

- Metrics / recurring patterns: <...>
- Conclusion: PASS / IMPROVEMENT-REQUIRED / NON-COMPLIANT / INCOMPLETE-EVIDENCE
- Corrective Issues: none / <list>
```

## Forbidden

- 用于当前单个 PR 的 pre-merge review、approval 或 merge；
- 修改被审计 Issue/PR、代码、workflow、规则、标签或状态；
- 对所有 Audit 无条件执行安全、workflow、许可证等全部 controls；
- 复制 Code Review 的逐 hunk scope/security/CI checklist；
- 依据聊天、memory 或不完整样本形成确定结论；
- 隐藏分母、样本偏差、例外或证据缺口；
- 直接实施纠正措施或发布；
- 复述凭据、生产配置或客户敏感数据。

## Stop conditions

- 无明确 Audit Issue/Owner 指令；
- scope、period、sample/corpus、criteria 或 controls 缺失；
- 治理基线版本无法确定；
- 证据不可访问或样本不足以支持结论；
- 审计需要未批准权限、凭据、外部系统或客户数据；
- 发现需要产品、架构、安全策略或权限裁决；
- 请求实际是当前 PR Review，应转交 `code-review`；
- 发现真实凭据或重大安全事件，需要立即停止常规审计并转安全处置。
