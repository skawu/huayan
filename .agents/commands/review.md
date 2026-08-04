# review（当前 PR 审查命令）

## Purpose

对一个当前 Pull Request 执行 Registry `review.pr` route 的只读 pre-merge 审查。

## 调用技能

唯一调用：

- `code-review`

不得调用 `pr-review`、`ci-workflow-review`、`security-buddy` 或 `audit` 等兼容/周期入口。

## 输入

- PR 编号与 linked Issue；
- base/head SHA；
- 完整 changed files 与 patch；
- Gate、依赖、Owner Gate；
- Registry `review.pr` route、conditional rules 与 `review` profile；
- Validation Evidence。

## 执行

1. 读取 PR/Issue、完整 diff 和验证证据；
2. 通过 Registry `review.pr` route 加载 `code-review`；
3. 根据 changed files 条件触发 QML/CMake/dependency/workflow/security/docs 检查；
4. 输出统一 findings 和 conclusion；
5. 回写当前 PR。

## 输出

- Findings：Blocker / Important / Normal / Info；
- Conclusion：BLOCKED / NEEDS-REWORK / NO-BLOCKING-FINDINGS / INCOMPLETE-EVIDENCE；
- 未决阻断、证据缺口和 Owner waiver 指针。

## Forbidden

- 不调用 redirect Skill 或 `audit`；
- 不修改代码、测试、workflow、Issue/PR 内容或状态；
- 不 approve、merge、close 或代替 Owner/PO 裁决；
- 不把 NO-BLOCKING-FINDINGS 表述为批准；
- 不在 diff 不完整或 head 变化后继续沿用旧结论。
