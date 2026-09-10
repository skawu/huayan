# Git 与 Pull Request 治理规则

本规则细化根 `AGENTS.md` 的 GitHub 红线。`.agents/registry.json -> governance_policies.git_policy` 是 Git 分支、PR 与 merge 策略的**唯一机器事实源**；本文件不得复制出第二套冲突格式。破坏性 Git 操作边界以 `.agents/rules/security-rules.md` 为准。

## 分支

- 每个 Atomic Task / Work Goal 同一时刻最多一个活动 task branch、一个 OPEN delivery PR；correction / resume 继续使用原 branch + 原 PR。
- 新分支名称必须匹配 Registry `git_policy.branch_pattern`，类型仅取 `branch_types`。当前机器集合为 `feat|fix|docs|test|build|chore|refactor|design|governance`；Issue 编号必须位于 `<type>/<issue>-...` 前缀中。
- `existing_branches_grandfathered=true` 只允许**已经存在**的历史非规范分支继续收口，不得把历史名称作为新分支模板。
- 禁止直接修改、提交、推送或移动 `main`、release、stable 或受保护分支；所有进入 `main` 的 tracked delta 必须来自 PR merge。
- GitHub Contents/API/Connector 进行远端文件写入时，`branch/ref` 参数必须显式给出并精确等于当前 task branch；**禁止省略 branch 参数让 API 默认写入 main**。
- 创建 task branch 必须发生在第一笔 tracked file write 之前；默认分支只允许读取、检查和创建安全 task branch。
- 涉及 rebase、非快进、force-push、冲突或共享分支时，按 `branch-lifecycle` 与安全 Rule 停止并回写风险；不得覆盖已发布历史。

## 仓库根目录硬门禁

- `tools/ai-governance/root-directory-manifest.json` 是 repository top-level directory 的唯一机器分类事实源；已有目录不代表未来自动获准新增同级目录。
- 所有 Agent 默认禁止新增 repository top-level directory。确需新增时，当前 Issue 必须先有 Project Owner 对 exact directory name + purpose 的明确 Owner Gate，并同步更新 manifest。
- 临时、生成、测试、缓存和构建目录必须进入 manifest 允许位置或仓库工作区外，不得借脚本、CMake、Git、Adapter 或 `git add` 绕过。
- manifest 外 top-level directory 一律 hard fail；`legacy-exception` 不是通用写入口。
- PR Review 必须检查 changed files 首路径段；发现未授权 root 或 legacy-exception active content 时不得 Ready/merge。

## Pull Request

- PR 必须引用真实 Issue，并写明范围、非范围、变更文件、验证证据、风险、Owner Gate、base/head。
- 实现任务默认先创建 Draft PR。创建前必须确认该 Issue 没有另一 OPEN delivery PR；若已有，维护原 PR，不得再开 replacement PR。
- Draft→Ready 工具/UI/Connector 故障只允许保持 Draft/HOLD 或切换等价操作通道；**不得因为状态切换失败创建“同代码 replacement PR”**。
- Review FAIL / correction / resume 必须在同一 Work Goal、同一 branch、同一 PR 上追加正常提交并重新绑定 exact-head evidence。只有明确 successor Work Goal、旧 PR 已关闭且 supersedes 事实完整时，才允许新 carrier。
- PR 不自动合并；Coding Agent、Review Agent、普通 Worker 均无合并裁决权。
- 合并动作必须显式使用 `squash` 且携带 `expected_head_sha`。GitHub 仓库/UI 即使同时提供 merge/rebase 选项，也不构成 Huayan 授权。
- 不得以聊天、工具草稿、本地日志或 memory 替代 GitHub 正式回写。

## 审查

PR 审查使用 Registry 的 `review.pr` route，至少覆盖：Issue→diff 范围映射、无关变更、验收与测试、证据分类、文档/Schema/代码/CMake 一致性、安全/依赖/许可证、Qt/QML/CMake，以及以下 Git delivery facts：

- 当前 head 是否仍是被验证/被审查的 exact head；
- 是否存在同 Issue 第二活动 branch 或第二 OPEN PR；
- branch 是否 behind/diverged/conflict，是否发生非快进/历史重写；
- correction 是否仍使用原 branch/PR；
- Ready/merge 是否满足 machine git_policy。

审查者只能给 finding、严重度和建议，不得借审查扩大实现范围、直接修改代码或自行合并。

## 合并后与未合并分支

- 只有授权角色可以裁决合并；正式 merge 路径为 `squash + expected_head_sha`。
- merged source branch：验证 merge/main ancestry 后默认 `safe-delete` remote + local，并 read-back absence；普通收口无需 Human Owner 再确认。
- closed-unmerged / abandoned / superseded branch **不得默认永久 preservation**，必须机械分类为：
  - `safe-delete`：无唯一未合并价值，或内容已由 main/后继 carrier 完整承接；
  - `needs-recovery`：存在唯一未合并价值，需要绑定 canonical Issue/PR 恢复；
  - `retain`：仍被 OPEN PR / active Work Goal 合法占用；
  - `owner-only`：用户分支、release/archive、归属不明或证据冲突。
- 禁止为 abandoned/superseded task branch 创建 preservation Tag。Tag 仅用于明确 release/archive 语义。
- Issue 完成记录必须包含 PR、验证、merge 状态、source branch/worktree 清理或明确 HOLD 结果。

## CI 与验证

- 当前 route 的 validation profile 和任务验收标准决定最小充分验证。
- 私有仓库 CI/Actions/Checks 按根契约处理，不得替代本地验证。
- 失败必须分类为本次回归、既存缺陷、环境问题或基础设施问题并给出可复核证据。
- 未完成要求验证时不得声明 ready-for-merge。
