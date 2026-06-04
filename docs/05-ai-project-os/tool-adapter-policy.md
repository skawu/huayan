# Tool Adapter Policy

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #619, #632, #634, #646

本文定义 Huayan AI Project OS 中工具、插件、Agent Runtime、外部 Skill 和自动化服务的适配边界。

核心原则：工具可以增强执行效率，但不得替代制度、事实源、Owner Gate 或验证证据。

`tool-adapter-policy.md` 负责定义准入原则、边界和禁止事项；`tool-adapter-registry.md` 负责登记当前工具如何挂载到 AI Project OS Core 节点；`tool-adapter-operation-playbook.md` 负责说明实际任务中如何选择适配器。Policy 高于 Registry 和 Playbook；Registry 或 Playbook 如与 Policy 冲突，必须通过 PR 修正。

---

## 1. 适配器定义

工具适配器是把 AI Project OS Core 中的抽象节点落到具体工具的实现层。

例如：

| Core 抽象 | 可能适配器 |
|---|---|
| Work Item | GitHub Issue、Jira、禅道、TAPD |
| Spec | OpenSpec、Markdown、Confluence |
| Planning Agent | Prometheus、OpenCode plan、Codex plan |
| Execution Agent | OpenCode、Codex、DeepSeek TUI、Trae |
| Code Intelligence | 人工源码阅读、grep、IDE、clangd、CodeGraph default local adapter |
| Review Agent | Oh-My-OpenAgent、人工 PR Review、规则脚本 |
| Validation | 本地脚本、GitHub Actions、Jenkins、人工 checklist |
| Record | PR 描述、Issue 评论、决策日志、审计报告 |

适配器只实现节点，不拥有项目裁决权。

当前已登记的适配关系见 `tool-adapter-registry.md`。

---

## 2. 适配器准入规则

任何新工具、插件、外部 Skill、MCP 服务、Webhook 或自动化服务进入 Huayan 默认链路前，必须满足：

1. 有明确用途。
2. 有替代方案或降级方案。
3. 不绕过 GitHub Issue / PR / Owner Gate。
4. 不写入敏感配置、客户数据或生产配置。
5. 不改变 Qt / QML / C++ / CMake 技术主线。
6. 不引入 GPL-only 或 Commercial-only 风险依赖。
7. 不制造第二套 canonical 规范源。
8. 高风险工具必须经过 Owner Gate。
9. 先在 `tool-adapter-registry.md` 登记适配节点、权限边界、输出位置、Owner Gate 和降级方案。
10. 具体执行口径必须能被 `tool-adapter-operation-playbook.md` 描述或被 Issue 明确限定。

---

## 3. 候选适配器规则

候选适配器是"可评估但未进入默认链路"的工具。

候选适配器可以被记录到 Registry，但登记不等于启用。进入候选状态后，只允许：

1. 记录用途、边界、风险和降级方案。
2. 说明可能适配的 Core 节点。
3. 说明事实源关系。
4. 说明需要 Owner Gate 的触发条件。
5. 通过单独 Issue / PR 记录试点方案和结果。

候选适配器不得：

1. 自动安装。
2. 写入运行配置。
3. 默认进入 Agent 启动路径。
4. 生成必须提交的索引、缓存或本地状态。
5. 将输出作为验证证据或项目事实源。

CodeGraph 已从候选评估调整为默认本地 Code Intelligence / Impact Analysis 适配器，其边界见第 8 节。

---

## 4. 当前 Huayan 工具状态

| 工具 / 目录 | 当前状态 | 角色 | canonical 否 |
|---|---|---|---|
| `AGENTS.md` | 已启用 | 统一 AI 入口 | 是 |
| `.agents/` | 已启用 | AI 资产主目录 | 是 |
| `.opencode/` | 已存在 | OpenCode 兼容层 | 否 |
| `openspec/` | 已存在 | OpenSpec 规格适配层 | 否，除非被 canonical 文档引用 |
| `.omo/` | 已存在 | Oh-My-OpenAgent 运行状态与计划输出 | 否 |
| CodeGraph | 默认本地启用 | Code Intelligence / Impact Analysis | 否 |
| `.codegraph/` | 本地生成、不得提交 | CodeGraph 本地索引与缓存 | 否 |
| OpenGraph | 未纳入 | 暂无核心研发用途 | 否 |

具体节点挂载关系以 `tool-adapter-registry.md` 为准。

---

## 5. OpenSpec 适配策略

OpenSpec 可用于中大型变更的规格化，但必须遵守：

1. GitHub Issue 仍是任务入口。
2. OpenSpec change 不得替代 Issue 模板字段。
3. OpenSpec tasks 不得绕过 Atomic Task Gate。
4. OpenSpec apply 不得直接推 main。
5. OpenSpec 生成的 `.opencode/commands/` 或 `.opencode/skills/` 只能作为兼容层。
6. `.agents/skills/` 仍是 Huayan 技能源。
7. OpenSpec 适配范围必须遵守 `tool-adapter-registry.md` 中的 OpenSpec Adapter 条目。

---

## 6. OpenCode 适配策略

OpenCode 是可选执行 Runtime。Huayan 对 OpenCode 的要求是：

1. 读取 `AGENTS.md` 和接手索引。
2. 从 GitHub Issue / PR 领取任务。
3. 服从 `.agents/skills/` 和 worker profile。
4. 以分支 + PR 交付。
5. 不直接推 main。
6. 不将 `.opencode/` 变成第二套规范源。
7. OpenCode 适配范围必须遵守 `tool-adapter-registry.md` 中的 OpenCode Adapter 条目。

启用 Oh-My-OpenAgent 后，不要求继续使用 OpenCode 原生 plan/build 作为用户可见入口，但 Planning / Execution 两个抽象节点仍必须存在。

---

## 7. Oh-My-OpenAgent 适配策略

Oh-My-OpenAgent 是 OpenCode 的协作增强层。Huayan 允许其用于：

- 规划。
- 长任务拆分。
- 文档治理。
- PR 自审。
- 安全、架构、Qt/QML 专项 review。

限制：

1. `.omo/plans/` 是计划输出，不是规范源。
2. `.omo/boulder.json` 是运行状态，不是项目事实源。
3. Team Mode、Ultrawork、受控 Hephaestus 对高风险任务必须触发 Owner Gate。
4. Oh-My-OpenAgent 不得自动合并 PR。
5. Oh-My-OpenAgent 不得自动关闭 Issue。
6. Oh-My-OpenAgent 不得扩大 Issue 范围。
7. Oh-My-OpenAgent 适配范围必须遵守 `tool-adapter-registry.md` 中的 Oh-My-OpenAgent Adapter 条目。

---

## 8. CodeGraph 默认本地适配策略

CodeGraph 默认作为 Huayan 的本地 Code Intelligence / Impact Analysis Adapter 启用。

默认启用含义：

1. 开发人员 clone 后应安装 CodeGraph CLI。
2. 在仓库根目录执行本地索引初始化，例如 `codegraph init -i`。
3. `.codegraph/` 只保留在本地，必须被 `.gitignore` 忽略，不得提交。
4. Agent 可使用 CodeGraph 辅助理解 C++ / C / CMake / Runtime / Designer 跨文件关系和影响面。
5. CodeGraph 输出只能作为辅助线索，必须回到源码、构建、测试、Issue / PR 复核。

默认启用不包括：

1. 不允许 CodeGraph 自动修改代码。
2. 不允许 CodeGraph 自动提交、自动合并或自动关闭 Issue。
3. 不允许把 CodeGraph 输出当验证证据或项目事实源。
4. 不允许提交 `.codegraph/`、索引、缓存或本地路径状态。
5. 不假设其已完整理解 QML import、binding、signal handler、qrc 路径或 Qt runtime 行为。
6. 不因 CodeGraph 默认启用而放开 MCP、hooks、webhook、外部服务、凭据或网络权限。

Owner Gate 触发条件：

1. 启用或修改 MCP 服务配置。
2. 写入工具配置或 hooks / webhook。
3. 连接外部服务、远端代码库、客户数据或生产环境。
4. 将 CodeGraph 结果作为发布、安全、许可证、架构最终裁决依据。
5. 变更 CodeGraph 默认权限边界。

---

## 9. OpenGraph 当前处理

OpenGraph 当前没有进入 Huayan 核心研发闭环的必要性。

因此：

1. 不把 OpenGraph 写入 AI Project OS 核心流程。
2. 不把 OpenGraph 与 OpenSpec、OpenCode、Oh-My-OpenAgent 平级描述为研发工具链。
3. 不为凑组合新增 OpenGraph 配置。
4. 如后续官网、文档站、发布页、链接预览需要，再通过单独 Issue 评估。

后续如启用，只能作为 Publishing / Branding Adapter，并先登记到 `tool-adapter-registry.md`。

---

## 10. 工具输出治理

工具输出包括 Agent 计划、自动生成日志、`.omo/` 状态文件、OpenSpec 临时 change、自动 review 摘要、AI 生成的任务拆分、代码图谱查询结果和工具评估记录。

这些内容必须经过以下处理后才能成为项目规范：

1. 人工或 PO 代理复核。
2. 写入 canonical 文档或 GitHub Issue / PR。
3. 通过 PR 合并。
4. 明确状态为 canonical 或 canonical-draft。

未经上述流程，工具输出只能作为参考或过程记录。

---

## 11. 编码与可读性要求

所有纳入仓库的文本型工具输出必须：

1. 使用 UTF-8。
2. 不含明显乱码。
3. 不含本机绝对路径作为事实源。
4. 不含敏感配置或客户数据。
5. 通过文本编码检查或给出明确 blocked 原因。

发现乱码工具输出时，不应继续把该输出作为任务依据；应先回到 GitHub Issue / canonical 文档重新确认。

---

## 12. 降级策略

| 工具不可用 | 降级方案 |
|---|---|
| OpenSpec 不可用 | Markdown Spec 模板 |
| OpenCode 不可用 | Codex、DeepSeek TUI、Trae、人工 patch |
| Oh-My-OpenAgent 不可用 | 单 Agent + Review Checklist |
| CodeGraph 不可用 | 人工源码阅读、grep、IDE、clangd、Qt Creator、普通 PR review；需在 PR 中说明 CodeGraph 不可用原因 |
| GitHub Actions 不可用 | 本地构建、CTest、smoke、人工 checklist |
| GitHub 不可用 | 需要临时替代 Work Item 系统，并在恢复后回写 |
| OpenGraph 不可用 | 无影响；当前未纳入核心流程 |

更细的工具级降级方案见 `tool-adapter-registry.md`。

---

## 13. 适配器变更要求

新增、删除或升级适配器必须说明：

1. 要解决的问题。
2. 适配到哪个 Core 节点。
3. 是否改变事实源。
4. 是否改变权限边界。
5. 是否影响 token-budget。
6. 是否需要 Owner Gate。
7. 降级方案。
8. 验证方式。
9. 是否需要更新 `tool-adapter-registry.md`。
10. 是否需要更新 `tool-adapter-operation-playbook.md`。

不得用"工具更先进"作为引入理由。
