# 用户协作偏好与制度入口

> lifecycle: active-derived  
> source_type: Project Owner collaboration preference / Rules / Owner preference  
> source_ref: `AGENTS.md`、active Rules、#1242、#1280（工作区收尾纪律，2026-08-06 PO 裁决）  
> reviewed_on: 2026-09-15  
> 本文件只保留未被其他 Rule/正式文档完整承接的稳定协作偏好；其余内容只提供上位入口。

## memory-owned 偏好

### PR 快速审核采用 6 要点

- memory_id：`preference.pr-review-six-point-summary`
- source_type：Project Owner collaboration preference
- source_ref：#1242 审计冻结矩阵；Huayan 长期 PR 评审协作约定
- reviewed_on：2026-08-04
- 内容：面向用户提供 PR 快速审核时，优先用以下 6 要点支撑是否可合并的判断：
  1. 关联；
  2. 做了什么；
  3. 改动面；
  4. 红线自检；
  5. 验证；
  6. 建议。
- 边界：完整 findings、文件/行号、Evidence、Gate 和结论必须写入 GitHub PR；6 要点只是用户快速阅读摘要，不替代 Code Review。

### 工作区收尾纪律（临时文件用完即清）

- memory_id：`preference.workspace-cleanup-discipline`
- source_type：Project Owner collaboration preference
- source_ref：#1275 PO 复核后用户质询裁决（2026-08-06）；Huayan 仓库收尾约定
- reviewed_on：2026-08-06
- 内容：任务完成 ≠ 仅 commit+push。收尾必须：
  1. `git status` 已跟踪文件无未提交改动；
  2. 本次产生的临时文件全部清理；
  3. 历史遗留未跟踪文件逐文件确认后清理；
  4. 交付报告附 `git status` 摘要，主动暴露任何未跟踪/未提交项。
  额外约定：**工作目录就是当前仓库**，不得在任何其它目录/系统目录放置工作临时内容；工作完成后本地临时文件必须清干净——即使被 gitignore 忽略也不应在本地存留；GitHub 为正式权威源，本地草稿/日志/提交信息/正文副本用完即删；仅保留必要基础设施目录（`.codebuddy/`、`.codegraph/`、`.huayan/`、`build/` 编译产物、`__pycache__/`）。禁止 `git add .`/`git add -A`/`git clean`；清理未跟踪文件用逐文件 `delete_file` 且需用户确认。
- 边界：属于跨 Agent 稳定协作偏好；具体本机路径/工具链/代理等敏感细节不进入本层（见下）。

## 上位制度指针

以下内容不由 memory 拥有：

- 项目身份、Authority、Route 和 Preflight：`AGENTS.md`
- Git、分支、合并、安全和测试红线：`.agents/rules/security-rules.md`、`.agents/rules/git-review-rules.md`
- Preflight 后连续推进、不在普通步骤反复停顿：`.agents/rules/autonomous-execution.md`
- 本地 Developer ordinary execution 只接收 generic trigger 并自主 Self Discovery / CAS Claim；仅 bounded capability gap、子 Agent、Plugin 或外部服务 Agent 使用显式 relay：`.agents/rules/ai-collaboration.md`
- memory 权威与整合流程：`.agents/memory/README.md`
- 当前 PR Review finding/结论：`.agents/skills/code-review/SKILL.md`

## 不进入共享 memory 的内容

- 本机仓库绝对路径、临时目录、代理地址和 Token 权限；
- CodeGraph、特定 CLI、某个 Agent 的命令护栏或规则注入机制；
- 固定工具调用偏好、临时脚本限制和会话停顿测试；
- 未由正式质量规则确认的"warning/error 必须为 0"等断言；
- 当前任务、分支、PR、CI 或一次性验证状态。

上述内容分别由本机/Adapter、当前工具、正式 Rule 或 GitHub 动态事实承担。
