---
name: evidence-format
description: Tool-neutral validation evidence record for Huayan tasks, with GitHub Issue or PR as the formal evidence location.
---

# 验证证据记录规则

## Purpose

统一 Huayan 治理、文档、代码、QML、CMake、发布和人工验收的证据字段，使验证结果可追溯、可复核、可比较。

本规则不规定具体构建命令；具体检查由 `.agents/registry.json` 的 validation profile 与当前 Issue 验收标准决定。正式证据只能写入当前 GitHub Issue/PR。

## Evidence layers

验证证据分成两个严格不同的层次：

1. **Validation Plan**：执行前对每个 required/task-specific check 做 applicability 判定；
2. **Executed Result**：只记录本次实际执行或合法尝试执行的 `applicable` check。

不得把 Plan disposition 当成 Result，也不得要求正常的 `not-applicable` / `already-covered` 生成新的 Result 行。

## Validation Plan fields

每个 required/task-specific check 必须先有一行 Validation Plan：

| 字段 | 要求 |
|---|---|
| Check ID | Profile 或任务定义的稳定标识 |
| Disposition | `applicable` / `not-applicable` / `already-covered` |
| Reason | 选择该 disposition 的具体依据 |
| Evidence pointer | `already-covered` 时必填，指向被复用的正式可信 PASS；其它 disposition 可填 `n/a` |

Disposition 语义：

- `applicable`：当前 changed surface、风险、DoD、验收或上位 hard gate 要求本次执行；
- `not-applicable`：与本次 changed surface / risk / DoD 无因果关系，且不是 always-on hard gate；记录理由后不执行、不生成 Result；
- `already-covered`：不重复执行、不生成新的 Result/PASS，只引用既有可信 PASS；仅当以下 **5 条全部满足**时合法：
  1. 与本次为**同一 current head**；
  2. 来自**同一有效 environment / tested scope**；
  3. 被引用证据本身是**可信 PASS**；
  4. 该 PASS 之后**没有改动触及该 check 的输入、依赖或受测契约**；
  5. **Evidence pointer 可追溯**到正式证据。

任一条件不能证明，就不得标记 `already-covered`。禁止以来源相似、环境近似、语义等价等宽泛说法替代上述 5 条。

Registry `required_checks` 是唯一 check catalog：**每项必须先判定 applicability，但不是每项都机械执行。** 显式 always-on hard gate 不得仅因成本高而标记 `not-applicable`；是否允许 evidence reuse 服从上位 authority。

## Executed Result fields

只有 `Disposition=applicable` 的 check 才允许进入 Executed Result 表。每个执行结果使用以下字段：

| 字段 | 要求 |
|---|---|
| Check ID | 必须能回到对应 Validation Plan 行 |
| Method | 精确命令、人工步骤、静态审查或连接器查询 |
| Environment | OS、工具版本、Scope、base/head 等必要上下文 |
| Expected | 可验证预期，不使用“正常”“无问题”等空泛表述 |
| Actual | 退出码、计数、关键输出或观察结果 |
| Result | `PASS` / `FAIL` / `NOT-RUN` / `BLOCKED` |
| Classification | `regression` / `pre-existing-defect` / `environment` / `infrastructure` / `n/a` |
| Evidence | PR 评论、日志、报告、截图或 artifact 指针 |
| Limitation | 未覆盖范围、证据限制和剩余风险 |

## Result semantics

- `PASS`：本次 applicable check 按记录的方法实际执行，结果满足 Expected；
- `FAIL`：本次 applicable check 实际执行且不满足 Expected；
- `NOT-RUN`：本应执行的 applicable check 因环境/能力等条件未执行，必须说明原因、影响和风险；
- `BLOCKED`：本应执行的 applicable check 因 Gate、依赖、事实冲突、安全或权限条件不能合法执行。

`not-applicable` / `already-covered` **不是** `NOT-RUN`。evidence reuse **不是**新的 `PASS`。不得把没有实际 step 的 CI、旧日志、历史截图或他人环境结果标记为本次 PASS。

## Overall semantics

Overall 必须联合 Validation Plan 与 Executed Result 判定：

- 对每个 required/task-specific check，必须恰好存在一个合法 Plan disposition；
- `not-applicable`：有充分 Reason 即可满足本次完整性，不要求 Result；
- `already-covered`：5 个复用条件全部成立且 Evidence pointer 可追溯即可满足本次完整性，不要求新 Result；
- `applicable`：必须有 Executed Result。

当所有 checks 都满足上述完整性、所有 applicable checks 均 PASS、所有 reused PASS 合法且无未裁决 Gate 时，Overall=`PASS`。任一 applicable check FAIL → Overall=`FAIL`；任一 applicable check 无法执行 → 根据影响给 Overall=`NOT-RUN` 或 `BLOCKED`；Plan 缺失、非法 reuse、hard gate 被不当跳过 → Overall=`BLOCKED`。

## Failure classification

- `regression`：由当前变更引入或直接导致；
- `pre-existing-defect`：可在可信基线复现，且有当前机器事实或 GitHub Issue 支持；
- `environment`：本地工具、Kit、依赖、权限或运行环境缺失；
- `infrastructure`：Runner、Actions、网络服务、配额或平台执行链故障；
- `n/a`：PASS 或无需失败分类的非失败结果。

`quota-limited`、`runner-no-steps`、`network-outage` 等写入 Actual/Limitation，归入 `infrastructure`，不建立平行一级分类。当前 development-phase Human override 下 CI runtime 不是开发 merge 证据；不要把 CI 红绿状态升级为当前开发 Gate。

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

### Validation Plan

| Check ID | Disposition | Reason | Evidence pointer |
|---|---|---|---|
| <id> | applicable / not-applicable / already-covered | <why> | <formal pointer or n/a> |

### Executed Results

| Check ID | Method | Expected | Actual | Result | Classification | Evidence / Limitation |
|---|---|---|---|---|---|---|
| <applicable-id> | <command, review or connector method> | <expected> | <exit code / count / summary> | PASS/FAIL/NOT-RUN/BLOCKED | <class> | <pointer / limitation> |

- Overall: PASS / FAIL / NOT-RUN / BLOCKED
- Ready: yes / no
- Owner waiver: none / <GitHub link>
```

模板规则：

- Validation Plan 必须覆盖全部 required/task-specific checks；
- Executed Results 只允许出现 `applicable` checks；
- `not-applicable` / `already-covered` 不得出现在 Executed Results 表中；
- `already-covered` 的 Evidence pointer 必须指向满足 5 条复用条件的既有正式 PASS；
- Overall 必须按本文件的联合判定算法得出。

## Recording rules

1. 一项 check 一行，不合并不同退出码或不同依赖的检查；
2. Plan 必须先于执行形成；Method 只属于 Executed Result；
3. Actual 只摘录关键输出和计数，完整日志作为附件；
4. applicable check 为 FAIL/NOT-RUN/BLOCKED 时，Ready 必须为 no，除非有当前 Owner 对该具体门禁的书面豁免；
5. `not-applicable` / `already-covered` 不生成 Result；
6. 修复后只精准重跑受影响 applicable checks 与必要依赖链，保留前次失败记录；无具体 risk/evidence gap 时不得重复或全量重跑；
7. CI 不能替代 Issue/Registry 要求的本地或任务专项验证；当前 development-phase override 下，构建/测试/运行验证统一后置，本地验证债务必须在 tag/release/Freeze 前关闭；
8. Review 只能判断证据是否充分，不得改写原始结果、自行制造 PASS 或成为第二 Validation Owner。

## Security and privacy

- 不粘贴密钥、Token、证书、生产配置、客户数据和现场拓扑；
- 敏感路径只保留完成审查所需的最小摘要；
- 发现真实凭据时停止回写原文，记录“敏感信息已发现并转人工处置”；
- 超长日志必须使用 artifact/文件指针，不在评论中完整复制。

## Forbidden

- 强制使用特定 CLI、LSP、Adapter 或本地目录；
- 把某个工具的临时 evidence 目录写成项目规范；
- 使用“应该通过”“看起来正常”代替实际结果；
- 把 `not-applicable` / `already-covered` 塞入四态 Result；
- 用 `PASS` 冒充 reuse，或用 `NOT-RUN` 冒充正常的 Plan-only disposition；
- 未满足 5 条复用条件就标记 `already-covered`；
- 省略 applicable `NOT-RUN/BLOCKED` 的影响和风险；
- 用 CI 红/绿状态替代命令、step、退出码和任务验收；
- 修改、删除或弱化测试与检查来得到 PASS；
- 伪造时间、环境、输出、截图、计数或 Owner 豁免。

## Validation

一份合格证据必须满足：

- Task、Route、Profile、Base/Head 可追溯；
- 每个 required/task-specific check 有且只有一个完整 Validation Plan 行；
- `already-covered` 逐项证明 5 个复用条件；
- 只有 `applicable` checks 出现在 Executed Results；
- 每个 applicable check 都有 Result，且 Result 与 Actual 一致；
- `not-applicable` / `already-covered` 没有伪造 Result；
- 失败分类有证据；
- 正式记录位于当前 GitHub Issue/PR；
- 附件有可访问指针；
- Overall 和 Ready 与 Plan + Result 联合判定一致；
- 无敏感信息泄露。

## 附录 A：Validation 与证据回传

`EXECUTOR.DEVELOPER` 完成 bounded Assignment 时只返回 Owner 需要的最小充分证据：

- exact authorized physical workspace path（若使用本地 workspace）；
- exact branch / delivered head SHA；
- **实际使用的 accepted control-plane commit + fingerprint**；
- 修改文件；
- 执行命令；
- exit code / PASS / FAIL / NOT-RUN；
- 必要日志摘要；普通 ADS evidence 进入 stdout / canonical Issue/PR，不在仓库父目录创建额外文件；
- exact own-fence release 结果；
- stage-aware terminal recycle proof：记录 canonical selector 已选择的 accepted stage/ref/head，并证明当前 `HEAD == local accepted ref == accepted remote ref`、clean tree/index、no in-progress Git operation、no fence、identity valid；本 Rule 不另行实现 branch-selection 算法，也不得把 `main` 作为 universal development target；
- 未完成项或真实阻断。

Owner 无论运行在本地还是远端，都按自身 canonical Owner Profile lifecycle 直接记录 Decision/Review/Disposition/Acceptance evidence，不需要伪装成 `EXECUTOR.DEVELOPER` Result。

Executor 不得把“建议 Owner 下一步做什么”扩展成新的项目计划；Owner fresh-read 后自行继续。
