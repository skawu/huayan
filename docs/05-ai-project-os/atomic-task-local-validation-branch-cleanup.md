# Atomic Task、Local Validation 与 Branch Cleanup 规范

> Status: canonical
> Scope: Huayan AI Project OS

本文件固化 Project Owner 最新裁决：在 Huayan 未定版开源前，不依赖 GitHub Actions 作为硬门禁；AI 执行必须以原子任务、本地构建验证和合并后源分支删除为核心规则。

## 1. 项目上位定义

Huayan 是模型驱动工业应用平台。

SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

## 2. Atomic Task Gate

AI 领取 Issue 前必须先判断任务类型：

- Epic：只描述方向，不允许直接开发。
- Parent Task：承接链路，不允许直接开发，除非 Project Owner / Project Owner 代理明确指定。
- Atomic Task：一个 PR 可完成，可以领取。
- needs-splitting：粒度过大，必须先拆分。

Atomic Task 必须满足：

- 一个目标。
- 一个主模块或明确文件组。
- 前置依赖明确；无依赖写 `none`。
- 一个 PR 可完成。
- 明确不做范围。
- 有本地验证命令或人工 checklist。
- 有完成口径。
- 不跨模型、Runtime、UI、协议、部署多个层级。

不满足时，AI 必须回写 `needs-splitting`，不得猜测或扩大范围。

### Batch Task vs Atomic Task 命名规则

- **Atomic Task**（原子任务）：单一目标、单一主模块或明确文件组、一个 PR 可完成、可独立验收。
- **Batch Task**（批量任务）：包含多个明确 Atomic Items 的有界集合。必须列出 item 清单、执行顺序、并行约束、共同不做范围、每个 item 的完成口径。
- **命名约束**：如果只包含一个可执行 item，必须命名为 Atomic Task，不得叫 Batch Task。Batch Task 名称不得作为 worker 扩大 scope 的理由。
- **完成定义**：Batch Task 的每个 item 仍须按 Huayan completed 定义处理：PR merged-main + source branch deleted + result written back。

## 3. 本地验证优先

在 Huayan 未定版开源前，GitHub Actions 受私有仓库额度限制，默认不作为唯一硬门禁。

PR 验收优先级：

1. 本地代码构建结果。
2. 本地 CTest / 单元测试结果。
3. 本地 smoke / Runtime 验证结果。
4. 人工 diff / 文档 checklist。
5. GitHub Actions 结果。

GitHub Actions 失败必须分类：

- `quota-limited`：额度不足或 Runner 不可用。
- `ci-baseline-failure`：CI workflow / 脚本自身基线问题。
- `environment-failure`：环境、网络或第三方依赖失败。
- `code-failure`：代码、测试或构建真实失败。

只有 `code-failure` 可直接阻止代码合并。`quota-limited`、`ci-baseline-failure`、`environment-failure` 需要结合本地验证结果和 Project Owner / Project Owner 代理复核判断。

## 4. PR 合并规则

PR 合并前必须至少具备：

- 范围与不做范围清楚。
- 无未解决 review thread。
- 无已知真实代码缺陷。
- 本地验证结果已回写。
- 如 Actions 失败，失败类型已分类。
- Project Owner / Project Owner 代理已给出合并裁决。

当前阶段不得因为私有仓库 Actions 额度问题无限阻塞治理文档、规则、规划或本地已验证的代码 PR。

## 5. 源分支删除必选规则

PR merged-main 后，源分支必须删除。

这是 AI 开发规范必选项，用于防止分支满天飞。

执行规则：

1. PO / Project Owner 代理合并 PR 后，必须立即删除源分支。
2. 如果 PO / Project Owner 代理没有删除权限，必须立即创建 branch-cleanup Atomic Task。
3. branch-cleanup 任务必须写明：PR 编号、源分支名、merge commit、删除责任人、完成时限。
4. Issue 不得标记 completed，除非 PR 已 merged-main 且源分支已删除。
5. 原则上不允许保留已合并源分支；确需保留时必须由 Project Owner 写明例外原因和清理日期。

## 6. Branch Cleanup Task 模板

```markdown
## Branch Cleanup Task

- Source PR：#<number>
- Source branch：<branch-name>
- Merge commit：<sha>
- Required action：delete source branch
- Reason：PR merged-main; source branch cleanup is mandatory
- Completion：branch deleted and result written back to source PR / Issue
```

## 7. 职责边界

Project Owner / Project Owner 代理：

- 负责合并裁决。
- 负责触发或创建源分支清理任务。
- 负责判断 Actions 失败是否可被本地验证替代。

AI 执行者：

- 只领取 Atomic Task。
- 必须提供本地验证结果。
- 合并后如被指派 branch-cleanup，必须删除源分支并回写结果。

DeepSeek TUI：

- 不跟随代理即时工作流。
- 按项目规划和被确认的 Atomic Task 脚踏实地落地。
- 不得直接领取 Epic / Parent / Roadmap / 发布门槛任务。

## 8. 完成定义

`Issue completed = PR merged-main + source branch deleted + result written back`

缺少源分支删除，不得 completed。


## 9. PR 范围门禁

### 变更文件自检

Worker 在 PR ready-for-review 前必须执行以下文件范围检查：

```bash
git diff origin/main...HEAD --name-only
```

以 GitHub PR 页面的 `Files changed` 为准，不只看本地 git diff。

### allowed changed files

PR 的变更文件必须与 Issue scope 一致。超出范围的文件必须移除。

### forbidden changed files

功能类 PR 禁止修改以下文件。治理或规范任务需 Issue 明确授权：

- `AGENTS.md`
- `docs/05-ai-project-os/`
- `docs/01-product/business-architecture.md`、`docs/03-architecture/technical-architecture.md`、`docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
- 任何 workflow 文件（`.github/workflows/*.yml`）
- 任何业务代码 `runtime/`、`designer/`、`shared/core/` 不可作为治理类任务范围

### 批次内按 merge 顺序 rebase

批次任务中，每个 PR 应在前面 PR 合并后 rebase latest main 再请求复核。等待中的 PR 应在依赖 PR 合并后 rebase 以消除已合入 diff。

### PR body 验证口径一致

- PR body 验证结果必须与实际执行结果一致（如 ctest 实际通过/失败数）。
- 不得写 `8/8 passed` 而实际只有 `7/8`。
- 失败测试必须说明原因、是否为 pre-existing、后续追踪 Issue。

### docs/code 并行但 PR 范围隔离

- docs 治理 PR 和 code 功能 PR 可以并行执行，但 PR 本身必须范围隔离。
- code PR 不能混入 docs 治理变更（如旧目录状态头修改）。
- docs PR 不能修改业务代码。