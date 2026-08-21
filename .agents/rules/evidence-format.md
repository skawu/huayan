---
name: evidence-format
description: Tool-neutral validation evidence record for Huayan tasks, with GitHub Issue or PR as the formal evidence location.
---

# 验证证据记录规则

## Purpose

统一 Huayan 治理、文档、代码、QML、CMake、发布和人工验收的证据字段，使验证结果可追溯、可复核、可比较。

本规则不规定具体构建命令；具体检查由 `.agents/registry.json` 的 validation profile 与当前 Issue 验收标准决定。正式证据只能写入当前 GitHub Issue/PR。

## Mandatory fields

每个 check 使用同一组字段：

| 字段 | 要求 |
|---|---|
| Task / Route | Issue/PR、Route ID、validation profile |
| Check ID | Profile 或任务定义的稳定标识 |
| Method | 精确命令、人工步骤、静态审查或连接器查询 |
| Environment | OS、工具版本、Scope、base/head 等必要上下文 |
| Expected | 可验证预期，不使用“正常”“无问题”等空泛表述 |
| Actual | 退出码、计数、关键输出或观察结果 |
| Result | `PASS` / `FAIL` / `NOT-RUN` / `BLOCKED` |
| Classification | `regression` / `pre-existing-defect` / `environment` / `infrastructure` / `n/a` |
| Evidence | PR 评论、日志、报告、截图或 artifact 指针 |
| Limitation | 未覆盖范围、证据限制和剩余风险 |

## Validation Plan（风险比例选择语义）

Validation Plan 是**执行前**的选择记录，与本次实际执行的 Result 证据分层。每个 required / task-specific check 在计划阶段须给出 disposition，字段结构如下（不得用其它枚举或自由文本替代）：

| 字段 | 要求 |
|---|---|
| Check ID | 对应 Registry `required_checks` 或 task-specific 检查的唯一标识 |
| Disposition | `applicable` / `not-applicable` / `already-covered` |
| Reason | 选择该 disposition 的依据（范围、风险或既有证据） |
| Evidence pointer | `already-covered` 时**必填**，指向可复用的既有可信证据位置；其它状态可为空 |

- `applicable`：当前变更 / 风险 / 验收要求需要执行；
- `not-applicable`：与本次范围无关，记录理由，**不执行**，不生成 Result；
- `already-covered`：满足下方严格复用条件后，引用既有可信 PASS，**不执行**，不生成新的 Result / PASS。

### `already-covered` 严格复用条件（全部满足，禁止宽泛措辞）

仅当以下 5 项**全部成立**才允许 `already-covered`，禁止用「同源或等价」等宽泛措辞替代：

1. 同一 current head；
2. 同一有效 environment / tested scope；
3. 被引用证据本身是可信 `PASS`；
4. 该 `PASS` 之后没有改动触及该 check 的输入、依赖或受测契约；
5. Evidence pointer 可追溯。

任一条件不能证明 → 不得标记 `already-covered`，应回退为 `applicable` 实际执行。

### Validation Plan 与 Result 的分层边界

- Result 四态 `PASS / FAIL / NOT-RUN / BLOCKED` **只属于本次实际执行的 check evidence**；
- `applicable` 且本次实际执行 → 才进入 Result evidence table；
- `not-applicable` → 不执行、不生成 Result（禁止用 `NOT-RUN` 表示正常的 not-applicable）；
- `already-covered` → 不执行、不生成新的 `PASS`，只引用既有可信 PASS（禁止用 `PASS` 冒充 evidence reuse）；
- `required_checks` 是选择目录而非机械执行清单：每项先判定 applicability，但不是每项都机械执行。

Registry `required_checks` 是选择目录而非机械执行清单；disposition 判定后才构成本次实际检查集。无具体 risk 或 evidence gap 时，不得重复执行已 covered 的检查或全量重跑。

## Result semantics

- `PASS`：本次检查按记录的方法**实际执行**，结果满足 Expected；
- `FAIL`：实际执行且不满足 Expected；
- `NOT-RUN`：检查**本应执行但缺失能力/条件**未执行，必须说明缺失能力、原因和影响；
- `BLOCKED`：由于 Gate、依赖、事实冲突、安全或权限条件不能合法执行。

不得把没有实际 step 的 CI、旧日志、历史截图或他人环境结果标记为本次 PASS；不得用 `PASS` 冒充 evidence reuse，也不得用 `NOT-RUN` 表示正常的 `not-applicable` / `already-covered`。

## Failure classification

- `regression`：由当前变更引入或直接导致；
- `pre-existing-defect`：可在可信基线复现，且有当前机器事实或 GitHub Issue 支持；
- `environment`：本地工具、Kit、依赖、权限或运行环境缺失；
- `infrastructure`：Runner、Actions、网络服务、配额或平台执行链故障；
- `n/a`：PASS 或无需失败分类的非失败结果。

`quota-limited`、`runner-no-steps`、`network-outage` 等写入 Actual/Limitation，归入 `infrastructure`，不建立平行一级分类。

## Formal evidence location

- 当前 GitHub Issue/PR 是正式验证事实源；
- PR body 可以保存总体摘要，逐项结果优先写入 PR/Issue 评论；
- 本地日志、`build/reports/**`、截图、录屏、临时目录和 Adapter 输出只是附件；
- 附件必须通过路径、artifact、提交或评论链接被正式回写引用；
- `.omo/`、`.opencode/`、`.claude/` 或任何工具私有目录不得成为通用证据根。

## Evidence template

```markdown
## Validation Evidence

- Task / Route: #<issue> / <route-id>
- Profile: <profile-id>
- Base / Head: <base> / <head>
- Environment: <OS, tool versions, Scope>

| Check ID | Method | Expected | Actual | Result | Classification | Evidence / Limitation |
|---|---|---|---|---|---|---|
| <id> | <command, review or connector method> | <expected> | <exit code / count / summary> | PASS/FAIL/NOT-RUN/BLOCKED | <class> | <pointer / limitation> |

- Overall: PASS / FAIL / NOT-RUN / BLOCKED
- Ready: yes / no
- Owner waiver: none / <GitHub link>
```

## Recording rules

1. 一项 check 一行，不合并不同退出码或不同依赖的检查；
2. Method 必须足以让第三方重复执行或理解人工审查过程；
3. Actual 只摘录关键输出和计数，完整日志作为附件；
4. Required check 为 FAIL/NOT-RUN/BLOCKED 时，Ready 必须为 no，除非有当前 Owner 对该具体门禁的书面豁免；
5. 修复后重跑时保留前次失败记录，并新增本次结果；
6. CI 不能替代 Issue/Registry 要求的本地或任务专项验证；
7. Review 只能判断证据是否充分，不得改写原始结果或自行制造 PASS。

## Security and privacy

- 不粘贴密钥、Token、证书、生产配置、客户数据和现场拓扑；
- 敏感路径只保留完成审查所需的最小摘要；
- 发现真实凭据时停止回写原文，记录“敏感信息已发现并转人工处置”；
- 超长日志必须使用 artifact/文件指针，不在评论中完整复制。

## Forbidden

- 强制使用特定 CLI、LSP、Adapter 或本地目录；
- 把某个工具的临时 evidence 目录写成项目规范；
- 使用“应该通过”“看起来正常”代替实际结果；
- 省略 NOT-RUN/BLOCKED 的影响和风险；
- 用 CI 红/绿状态替代命令、step、退出码和任务验收；
- 修改、删除或弱化测试与检查来得到 PASS；
- 伪造时间、环境、输出、截图、计数或 Owner 豁免。

## Validation

一份合格证据必须满足：

- Task、Route、Profile、Base/Head 可追溯；
- 每个 required/task-specific check 字段完整；
- Result 与 Actual 一致；
- 失败分类有证据；
- 正式记录位于当前 GitHub Issue/PR；
- 附件有可访问指针；
- Overall 和 Ready 与逐项结果一致；
- 无敏感信息泄露。
