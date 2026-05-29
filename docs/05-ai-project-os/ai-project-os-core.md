# AI Project OS Core

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #619

本文定义可迁移到其他项目的 AI Project OS 通用内核。它不绑定 Huayan、GitHub、OpenSpec、OpenCode、Oh-My-OpenAgent、Qt、C++ 或任何单一开发语言。

Huayan 是该内核的第一个高可信工业软件样板项目，但不是内核本身。

---

## 1. 核心原则

1. 制度高于工具。
2. 工具只是适配器，不是事实源。
3. 任务必须有入口、规格、计划、变更、验证、审查、裁决和记录。
4. AI 可以执行、整理、审查和提示风险，但不能替代人工做产品方向、架构边界、安全边界和最终验收裁决。
5. 通用流程必须能在不同代码托管平台、任务系统、CI 系统、语言栈和 Agent Runtime 中落地。

---

## 2. 通用对象模型

| 对象 | 作用 | 常见实现 |
|---|---|---|
| Constitution | 项目宪章，定义不可突破的边界 | `AGENTS.md`、项目章程、治理规范 |
| Work Item | 工作入口，描述任务、边界和状态 | GitHub Issue、GitLab Issue、Jira、禅道、TAPD、飞书任务 |
| Spec | 规格，描述为什么做、做什么、不做什么、如何验收 | OpenSpec、Markdown 规格、需求文档 |
| Plan | 执行计划，描述步骤、涉及文件、风险和验证 | Prometheus 计划、OpenCode plan、普通 Markdown 计划 |
| Change | 变更载体，承载代码或文档修改 | PR、MR、Patch、变更单 |
| Validation | 验证证据，证明变更已被检查 | 本地测试、CI、人工 checklist、smoke 记录 |
| Review | 审查结论，检查范围、质量、安全和合规 | PR review、AI review、人工审查 |
| Gate | 裁决点，防止 AI 越权 | Owner Gate、Architecture Gate、Security Gate、Release Gate |
| Record | 过程和结果记录 | 决策记录、验收记录、发布记录、事故记录、复盘 |

---

## 3. 通用流程

```text
Work Item
  -> Spec
  -> Planning Agent
  -> Decision Gate
  -> Execution Agent
  -> Change Request
  -> Validation
  -> Review
  -> Integration
  -> Record
```

该流程中的每个节点都可以被不同工具实现，但节点职责不能被省略。

---

## 4. 权限模型

| 权限 | 允许 | 禁止 |
|---|---|---|
| Read | 读取仓库、任务、文档、日志 | 修改文件或元数据 |
| Plan | 生成计划、风险和验证方案 | 直接改代码 |
| Doc | 修改文档、规格、模板 | 修改业务代码 |
| Patch | 修改代码或配置并提交变更请求 | 直接合并主线 |
| Command | 运行构建、测试和检查命令 | 读取或提交密钥 |
| Release | 执行发布动作 | 未授权发布 |
| Admin | 管理权限、密钥、平台配置 | 默认不得授予 AI |

默认 AI Agent 不应拥有 Release 或 Admin 权限。

---

## 5. Gate 类型

以下 Gate 是通用制度的一部分，具体项目可按风险等级合并或拆分：

- Product Gate：产品定位、目标用户、版本目标变化。
- Architecture Gate：架构边界、核心模型、主要技术路线变化。
- Security Gate：密钥、凭据、网络权限、安全策略变化。
- License Gate：依赖、素材、许可证、商业授权风险。
- Data Gate：用户数据、客户数据、生产数据、隐私边界。
- Release Gate：版本发布、交付物、对外承诺。
- Cost Gate：大规模多 Agent、强模型、超预算执行。

---

## 6. 上下文预算

通用制度必须控制上下文成本：

1. Work Item 保持短，只放任务入口、范围、不做范围、状态和关联 Spec。
2. Spec 存完整需求和验收，不把所有历史聊天塞进任务入口。
3. Plan 存本次执行计划，不重复完整 Spec。
4. Change Request 存变更结果和验证证据，不重复长需求。
5. Record 存关键决策和复盘，不替代当前事实源。

推荐原则：入口短，规格准，计划可执行，记录可审计。

---

## 7. 工具可替换原则

| 抽象节点 | 可用工具示例 |
|---|---|
| Work Item | GitHub Issue、GitLab Issue、Jira、禅道、TAPD、飞书任务 |
| Spec | OpenSpec、Markdown、Confluence、飞书文档 |
| Plan | Prometheus、OpenCode plan、Codex plan、Claude plan、手写计划 |
| Execution | OpenCode、Codex、Claude Code、Cursor、DeepSeek TUI、Trae |
| Review | Oh-My-OpenAgent、PR Review Bot、人工 Review、Checklist |
| Validation | GitHub Actions、GitLab CI、Jenkins、本地脚本、人工验收 |
| Record | PR 描述、决策日志、发布记录、审计报告 |

工具替换时，只能替换实现方式，不能替换制度节点。

---

## 8. 反模式

禁止把以下内容当作通用制度：

- 某一个插件的模式名称。
- 某一个平台的 Issue / PR 实现。
- 某一个 Agent Runtime 的输出格式。
- 某一次聊天中的长文。
- 某个工具自动生成但未经审查的计划或日志。
- 某个项目的语言栈或目录结构。

---

## 9. 与 Huayan 的关系

Huayan 继承本 Core，并通过 `huayan-implementation-profile.md` 绑定当前事实源、技术栈、工具链、Owner Gate 和验证方式。

其他项目复用时，应保留本 Core 的对象模型和 Gate 思想，再编写自己的 Implementation Profile。
