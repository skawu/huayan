# Huayan AI 开发规范

> Status: canonical
> Scope: AI 执行者、Project Owner 代理、DeepSeek TUI、Codex、规则 Worker、本地操作者
> Sources: #121, #122, #142, #143, #209-#216, #220-#221, #229, #231, #236, #245, #247, #275, #278, #284, #294, Project Owner latest rulings

本规范从 Huayan 项目既有 Issue、PR 评论、Owner 裁决和执行返工中重新收集、归并、去重而来。后续 AI 执行不得只读某个 Issue 的旧正文，必须以本规范、AGENTS.md、AI Project OS、当前 Issue 最新裁决和 GitHub 实时状态共同判断。

> 协作流程：Batch Pipeline 与 Worker Self-review 规范见
> `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md`。
>
## 1. 项目定义

详见 `AGENTS.md` §「项目定义」。

## 2. 固定技术主线

- Qt 6 / QML / C++ / CMake 是主线。
- Runtime First，Runtime 承载最终产品价值。
- Designer 是工程模型编辑器，不是产品价值的唯一载体。
- ProjectDocument 是工程事实源。
- DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService、RuntimeGraph、ServiceGraph、ProjectGraph 是核心模型方向。
- 禁止 QML 直连协议，协议接入必须经过 ProtocolAdapter / DataSourceNode / Runtime 数据链路。
- 工程文件不得依赖本机绝对路径。

## 3. GitHub 事实源规则

- GitHub Issue / PR 是唯一事实源。
- 聊天不是任务源，只能同步状态、对象、下一步。
- 任务、计划、变更、验证、审查、裁决必须回写 GitHub。
- current-state.md 只作历史参考，以 GitHub 实时状态为准。
- 旧 Issue 正文如被后续裁决覆盖，必须查看“当前有效裁决”区或最新评论。

## 4. Issue 标题、模板与 milestone 规则

Issue 标题统一三段式：

```text
【标准领域】【P0/P1/P2/P3】【目标版本】任务标题
```

第三段版本只能使用项目版本基线中的四级版本号，例如：

```text
V0.0.0.1 / V0.1.0.0 / V0.2.0.0 / V0.3.0.0 / V1.0.0.0 / V2.0.0.0 / V3.0.0.0
```

禁止在标题中使用：

- Codex任务 / AI任务 / 治理清理 / 长期规划 / Roadmap。
- V1.x / V1.1.0.0 / V1.2.0.0 / 后续版本。

Issue 正文必须使用项目现有 Issue 模板字段或等价字段，不得自创不可复核格式。

所有 Issue 必须绑定 milestone。No Milestone 只能作为临时异常池，不能作为正常任务池。

Milestone 规则：

- Issue Intake 时必须检查 milestone。
- 无 milestone 的 Issue 不得领取开发，只能领取治理分派任务。
- 目标版本字段、Issue 标题目标版本和 GitHub milestone 必须一致或有明确裁决说明。
- 批量补 milestone 属于治理类批量任务，必须按不会产生合并冲突的方式执行，并在完成后抽检。
- Project Owner / Project Owner 代理应定期清理 No Milestone 队列。

## 5. Issue Intake 规则

领取前必须检查：

- Issue 是否 open。
- priority / area / type / target 标签是否完整。
- milestone 是否存在。
- target 版本、标题版本和 milestone 是否一致。
- 是否有明确验收标准。
- 是否已有 open PR。
- 是否存在未处理 Owner Gate。
- 是否有 Project Owner 暂停指令。
- 是否通过 Atomic Task Gate。

不满足时必须回写 blocked 或 needs-splitting，不得直接开发。

## 6. 当前有效裁决区

当 Issue 旧正文、旧评论和最新裁决冲突时，应在 Issue 正文顶部或评论中维护当前有效裁决。

建议格式：

```markdown
## 当前有效裁决

> 状态：accepted / partial / rework-required / blocked / scope-change
> 最新裁决来源：<评论链接或时间>
> 摘要：<一句话说明当前有效裁决>
```

新 AI 不得只读旧正文就执行。

## 7. Atomic Task Gate

详见 `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` §2。

## 8. 无合并冲突批量任务规则

批量任务可以执行，但必须以“不会产生合并冲突”为硬约束。

批量任务只允许在以下条件同时满足时进入执行：

- 每个子任务都能被识别为 Atomic Task 或治理授权项。
- 每个子任务的文件范围或文档段落范围明确。
- 子任务之间不修改同一文件的同一段落。
- 不与当前 open PR 修改同一高风险文件段落。
- 批量任务开始前记录批量清单、文件范围、冲突规避策略。
- 批量任务结束前重新检查 PR mergeable 状态。

允许的无冲突批量任务示例：

- 同一 PR 内分别补充 PR 模板、Issue 模板、DeepSeek Profile、branch-cleanup 文档。
- 批量抽查 closed Issue 评论链后，只更新追溯矩阵的新增行。
- 批量补齐无 milestone Issue 的 milestone，只修改 Issue 元数据，不修改仓库文件。
- 多个 Issue 模板追加相同 Atomic Task Gate 提示，且不改动原字段语义。

禁止的批量任务：

- 多个 Agent 同时修改同一个文档核心段落。
- 同一批次混入业务代码、workflow 权限、文档治理和资源迁移。
- 在未检查 open PR 的情况下批量改动模板、构建脚本或 Runtime 主路径。
- 用“批量任务”绕过 Owner Gate、Atomic Task Gate 或本地验证。

批量任务 PR Body 必须包含：

```markdown
## Non-conflicting batch work

- Batch scope:
- File/section ownership:
- Conflict avoidance:
- Open PR overlap check:
- Mergeability check before merge:
```

## 9. PO 代理与 worker 批量交付规则

PO 代理负责顶层规划、任务拆分、批量交付包、裁决和验收；worker 负责领取被确认的 Atomic Task 批量执行。

目标是降低 PO 协调工作量，而不是让 PO 在聊天中逐条转发任务。

PO 代理交给 worker 的批量任务包必须包含：

- Batch ID 或关联 Issue。
- 本批任务目标。
- 子任务清单。
- 每个子任务的 Issue 编号、目标版本、milestone、范围、不做范围。
- 文件或元数据操作边界。
- 冲突规避策略。
- 本地验证或人工 checklist。
- 完成后通知方式。

worker 完成批量任务后必须：

- 在 GitHub 回写每个子任务执行结果。
- 标记未完成、blocked 或 needs-owner-gate 项。
- 汇总本批次完成情况。
- 通过企业微信通知 PO。

企业微信通知必须包含：项目、Batch ID、完成摘要、失败/阻断项、GitHub 链接和需要 PO 动作。不得包含 Secret、Token 或 Webhook。

## 10. 执行者职责边界

Project Owner / Project Owner 代理：

- 顶层设计、WBS、裁决、排序、验收、合并判断。
- 判断 Actions 失败是否可由本地验证替代。
- 合并后触发源分支删除或创建 branch-cleanup 任务。
- 向 worker 交付不会产生合并冲突的批量任务包。

DeepSeek TUI：

- 执行被确认的 Atomic Task。
- 执行 PO 代理交付的批量任务包。
- 不跟随代理即时工作流。
- 不领取 Epic / Parent / Roadmap / 发布门槛任务。
- 不扩大范围；遇到高风险或边界不清时回写 blocked。
- 批量任务完成后通过企业微信通知 PO。

Codex / 其他 AI：

- 可做代码、文档、预研或规则任务，但必须遵守 Issue Intake、Atomic Task Gate、Owner Gate、本地验证和无合并冲突批量任务规则。

## 11. 分支与 PR 生命周期

- 不得直接推 main。
- 每个开发分支必须关联 Issue 或明确治理任务。
- 分支完成后必须创建 PR。
- PR created / mergeable / approved 都不等于 completed。
- 合并后源分支处理：详见 `.agents/rules/git-review-rules.md` §「合并后」。
- 完成定义：详见 `AGENTS.md` §「完成定义」。



### PR 范围门禁

PR 范围门禁独立于 PR Body 内容要求，是本规范的补充检测层。

详见 `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` 第 9 节「PR 范围门禁」。

核心规则速查：

| 门禁 | 要求 |
|------|------|
| 变更文件自检 | `git diff origin/main...HEAD --name-only` |
| changed files 口径 | 以 GitHub PR `Files changed` 为准 |
| allowed files | 仅 Issue scope 范围内的文件 |
| forbidden files | 功能类 PR 禁止：AGENTS.md / docs/05-ai-project-os/ / canonical 架构文档 / workflow；治理或规范任务需 Issue 明确授权 |
| 批次内 rebase | 前序 PR 合并后 rebase latest main |
| 验证口径 | PR body 数据必须与实际 ctest 结果一致 |
| docs/code 隔离 | PR 范围不混入 code 和 docs 变更 |

## 12. PR Body 必填内容

PR body 至少包含：

- Summary。
- 关联 Issue。
- 变更范围。
- 不做范围。
- Atomic Task Gate 结论。
- Non-conflicting batch work 结论（如为批量任务）。
- 本地验证命令。
- 本地验证结果。
- Actions 失败分类（如有）。
- Owner Review Gate 判断。
- merged-main 状态。
- 源分支收口说明。

## 13. 本地验证优先

在 Huayan 未定版开源前，GitHub Actions 受私有仓库额度限制，不能作为唯一硬门禁。

验收优先级：

1. 本地代码构建。
2. 本地 CTest / 单元测试。
3. Runtime smoke / 示例工程验证。
4. 人工 diff / 文档 checklist。
5. GitHub Actions。

Actions 失败必须分类：

- quota-limited。
- ci-baseline-failure。
- environment-failure。
- code-failure。

只有 code-failure 可直接阻止代码合并。其它失败需结合本地验证和 PO / PO 代理裁决。

如果本地 Qt / CMake / Secret / 设备环境不可用，必须写 blocked 或 skip-real-send，不得伪造通过。

## 14. Owner Gate

以下必须 Owner Gate：

- 产品方向变化。
- 关键技术路线变化。
- Runtime / Designer 主路径高风险变更。
- workflow 权限变化。
- 凭据、Webhook、Secret。
- 删除未合并分支或批量删除分支。
- 批量关闭 Issue。
- 修改 milestone / 版本体系。
- 发布阻塞。
- 最终验收。

企业微信是正式通知通道之一，但不得只依赖 GitHub Actions。必须保留本地/DeepSeek TUI 可执行的通知路径，真实发送只能从环境变量读取 webhook，禁止写入仓库。

## 15. 治理类任务替代流程

不修改仓库文件、只修改 GitHub Issue 元数据的治理任务，可不走代码 PR，但必须走替代流程：

```text
Intake → Atomic Task Gate 或治理授权 → 执行计划 → 操作清单 → 执行 → 结果回写 → 抽检清单 → PO 代理复核
```

不可混入业务代码。需要代码修改时，必须重新走标准 PR 流程。

## 16. 资产、依赖与开源边界

- 禁止提交未授权第三方商业素材。
- 素材必须登记来源、授权、用途和是否可开源。
- 第三方依赖必须登记 license、版本和接入方式。
- 开源核心、行业应用包、私有资产必须区分。
- 私有素材不得混入开源核心目录。

## 17. 预研任务规则

预研任务不得伪装成实现完成。

预研 Issue 完成时必须提交：

- 可复核结论。
- 验证证据或参考来源。
- 风险清单。
- 后续拆分建议。
- 是否进入实现的 Owner Gate 判断。

## 18. 风险与回滚

AI 发现以下问题必须登记或回写风险：

- 多执行者任务漂移。
- 标题正文错位。
- 旧 Roadmap 污染。
- CI 额度或基线失效。
- Runtime 闭环不足。
- 未授权素材或依赖。
- 分支堆积。
- 文档多于可运行能力。
- 批量任务未做冲突规避。
- No Milestone Issue 堆积。
- worker 完成批量任务后未通知 PO。

## 19. 最小聊天格式

聊天只输出：

```text
状态：continuing / ready-for-review / blocked / completed
对象：Issue #x / PR #x
下一步：...
```

详细计划、日志、验证和结论必须写 GitHub。

---

## 20. 项目推进加速规则

以下规则从 V1.1.0.0 起适用，补充 AI 执行效率和交付质量。

### 20.1 完成状态枚举

任何任务只能使用以下状态：

| 状态 | 定义 | 是否完成 |
|------|------|----------|
| drafted | 已写本地或分支，未创建 PR | 否 |
| reviewing | 已创建 PR，等待 CI 或审查 | 否 |
| ready-to-merge | CI success、behind 0、可合并 | 否 |
| merged-main | 已合并 main | 是 |
| closed | 关闭不做或被替代 | 是，但必须说明原因 |

硬规则：只有 merged-main 才能称为完成。禁止把 drafted、reviewing、ready-to-merge 说成"完成"。

### 20.2 PR WIP 限制

同时 open PR 建议不超过 2 个。同一 Epic 同时 active PR 不超过 1 个。open PR 超过 2 个时，默认暂停新功能开发，先做 PR Batch Review。

docs / governance PR 合并前，不启动新的 docs / governance PR。

### 20.3 PR 生命周期

每个 PR 必须在描述中写明：

```text
状态：drafted / reviewing / ready-to-merge / merged-main / closed
目标版本：Vx.x.x.x
Epic：
是否修改 Qt/QML：yes/no
是否需要 GUI 宿主机验收：yes/no
合并后下一步：
```

PR 长期未推进时：

| 条件 | 处理 |
|------|------|
| CI failure 超过 24 小时 | 修复或关闭 |
| behind main 超过 48 小时 | Owner 自行 rebase 或关闭 |
| open 超过 7 天无更新 | 标记 stale-review |
| open 超过 14 天无更新 | 关闭或拆分 |

### 20.4 Rebase 责任

分支落后 main 时，Owner 必须自行 rebase 或执行等效的基于最新 main 重建分支。不允许把"等待负责人处理 rebase"作为阻塞理由。rebase 后必须重新等待 CI 终态，并确认 changed files 未扩大。

### 20.5 任务粒度

禁止继续拆成单文件任务、单按钮任务、单 rebase 任务、单注释任务、单状态查询任务。默认以 Epic、Batch、Milestone、可合并 PR、可验收闭环为单位交付。

### 20.6 新概念冻结规则

当前阶段禁止继续引入新的战略概念。只围绕已确定主线推进：DataFlow、EventFlow、RuntimeGraph、Industrial Design System、ProtocolAdapter、AlarmState、TrendService。

在以下事项完成前，不再扩散新的项目治理概念：
1. 当前 open PR 收敛。
2. stale branch review 清理完成。
3. README 中文主入口修正。
4. V1.1.0.0 主线恢复。

### 20.7 中文第一执行规则

Issue、PR、文档、汇报、任务交付均为中文为主。允许英文用于代码标识符、API、命令、文件名、模型/技术术语、国际化补充。

### 20.8 GUI 证据规则

允许提交纯 Huayan 界面截图，不包含私人信息的 Designer / Runtime 截图，不包含宿主机隐私信息的验收图。禁止提交包含宿主机桌面、本地路径、浏览器标签、聊天窗口、账号信息的截图。

### 20.9 正式视觉资产入库规则

允许入库：SVG 图标、工业状态图、HUD 叠加元素、告警状态视觉、高保真组件图、必要 PNG 正式 UI 资源。禁止入库：宿主机环境截图、个人敏感信息、桌面/任务栏/浏览器标签、无关图片、临时测试截图。

正式资产目录建议：`assets/ui/industrial/`、`assets/ui/icons/`、`assets/ui/status/`。

格式规则：优先 SVG；PNG 仅用于特殊纹理、背景、HUD 特效或不适合矢量化内容。任何视觉资产 PR 必须说明资产用途、资产目录、是否含敏感信息。

### 20.10 恢复开发条件

恢复 V1.1.0.0 新功能开发前必须满足：open PR ≤ 2、branch review 清理完成。满足后主线优先顺序：DataFlow → EventFlow → Industrial UI → ProtocolAdapter → AlarmState → TrendService。

### 20.11 PR Batch Review 固定格式

当 open PR 超过 2 个，必须先输出 PR Batch Review：

```text
- PR:
- Branch:
- Compare main: ahead <n> / behind <n>
- CI conclusion:
- GUI host verification:
- Changed files:
- Epic:
- Task status: drafted / reviewing / ready-to-merge / merged-main / closed
- Decision: merge / rebase / close / split / request changes
```
