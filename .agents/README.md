# Huayan AI Agent 资产入口

`.agents/README.md` 是 Huayan AI Agent 资产入口与快速索引，用于帮助 Agent 快速定位本地规则、Skills、命令模板和辅助材料。

正式 Skills 基线以 `docs/05-ai-project-os/skills/skills-registry.md` 为准。本文只提供入口索引与执行边界，不替代 Registry、GitHub Issue、GitHub PR 或 Owner Gate 记录。

## 文档定位

`.agents/` 保存 Huayan AI Agent 执行所需的本地资产，包括规则、Skills、命令模板、示例和工具适配材料。

- `AGENTS.md` 是项目 AI Agent 的唯一根入口。
- `.agents/README.md` 是 `.agents/` 资产快速索引。
- `.agents/rules/` 保存本地规则入口。
- `.agents/skills/` 保存可复用 Skills。
- `docs/05-ai-project-os/skills/skills-registry.md` 定义 Skills 正式基线、默认执行链和按需辅助 Skills。
- GitHub Issue / PR 是任务事实、验证证据和交付结论的正式事实源。

## 默认执行链

默认执行链用于日常 Huayan AI 任务，从接手、计划、分支、实现、验证、PR 到复核形成闭环。

| Skill | 职责 |
|---|---|
| `task-intake` | 判断 Issue 是否清楚、可执行、可验证，识别拆分需求、Owner Gate 需求和 OpenCode 适配性。 |
| `owner-gate` | 处理安全、许可、外部依赖、架构、发布、凭据、保护分支等人工裁决事项。 |
| `planning` | 明确任务范围、不做范围、依赖关系、验证路径、风险点和 PR 交付标准。 |
| `git-flow` | 管理任务分支、工作区状态、暂存差异、commit、push、sync、冲突和分支清理交接。 |
| `coding` | 在授权 Issue / PR 范围内完成代码、文档、配置或构建文件修改。 |
| `validation` | 执行本地验证、分类失败原因、记录 NOT-RUN 原因并形成验证证据。 |
| `github-pr-flow` | 创建或更新 PR，维护 PR body，关联 Issue，回写变更摘要、验证证据、风险和阻塞状态。 |
| `code-review` | 对 PR 范围进行合并前复核，覆盖正确性、安全、Qt/QML/CMake、CI workflow 和验收标准。 |
| `qt-cmake-qml-debug` | 在 Qt、QML、CMake、resources.qrc、qmldir、启动链路或运行时加载问题出现时介入。 |
| `context-pruning` | 在上下文过大、事实源混乱或任务跨越多个记录时介入，保留必要事实源和验证证据。 |

## 按需辅助 Skills

按需辅助 Skills 不进入默认执行链，只在 GitHub Issue / PR 明确需要或当前任务自然触发时使用。

| Skill | 触发场景 |
|---|---|
| `audit` | 需要对交付结果、流程边界、风险、验证证据或 CI/CD 配置做审计式检查。 |
| `issue-gardener` | 需要检查或维护 Issue 标签、里程碑、负责人、状态和可执行性记录。 |
| `light-omo-workflow` | 需要轻量组织 OpenSpec、OpenCode、Oh-My-OpenAgent / OMO 协作流程。 |
| `omo-review` | 需要 OMO 多角色辅助复核 PR 或方案，但不授予合并、关闭或 Owner Gate 权限。 |
| `release-executor` | 需要执行发布检查清单、发布证据整理或人工发布准备。 |
| `repo-cartographer` | 需要梳理仓库结构、CMake target、QML/qrc 关系或架构层级。 |
| `spec-aligner` | 需要对齐规格、Issue、验收标准和实现范围。 |
| `docs-migration` | 需要执行明确范围内的文档移动、索引调整或链接修正。 |
| `ui-ux-pro-max` | 需要 Huayan 工业 Qt/QML UI/UX 设计、评审或高保真交互方案。 |
| `evidence-capture` | 需要采集截图、录屏、UI 证明、演示材料或可视化验收证据。 |

## 通用边界

所有 Skills 与 Agent 执行均必须遵守以下边界：

- 不直接写 `main`。
- 不自动合并 PR。
- 不自动关闭 Issue。
- 不伪造验证结果。
- 不绕过 Owner Gate。
- 不把聊天记录当作正式事实源。
- 不把 `.omo` 过程输出当作长期事实源。
- 不扩大 Issue / PR 范围。
- 不提交 API 密钥、token、证书、密码、生产配置或客户数据。
- 不删除日志、测试、断言或错误处理来掩盖失败。

## 使用顺序

最终态执行链如下：

```text
task-intake
-> owner-gate
-> planning
-> git-flow
-> coding
-> validation
-> github-pr-flow
-> code-review
-> merge by Owner / Maintainer
```

`qt-cmake-qml-debug` 在 Qt、QML、CMake、资源注册、启动链路或运行时加载问题出现时介入。

`context-pruning` 在上下文过大、事实源混乱、历史记录过多或验证证据分散时介入。

## 事实源与验证证据

- 任务目标、验收标准、Owner Gate 状态和阻塞结论以 GitHub Issue / PR 为准。
- PR body 必须记录变更范围、不做范围、验证结果、风险和后续限制。
- 本地验证必须记录命令、结果和失败分类；未运行项必须写明 NOT-RUN 原因。
- Skills 可约束执行方式，但不授予越权操作权限。

## 3O 工作体系

Huayan Skills 面向 3O 工作体系：

- OpenSpec：用于需求澄清、规格表达、任务拆分和验收标准输入。
- OpenCode：用于授权任务分支上的代码、文档和配置修改。
- Oh-My-OpenAgent / OMO：用于流程组织、复核、上下文管理和 GitHub 回写。

3O 工作体系下，默认执行链只加载必要 Skill；按需辅助 Skills 仅在任务明确需要时介入。
