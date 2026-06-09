## Why

V0.1.1.0 版本路线图定义了 6 项开发基础设施能力（见 `openspec/specs/roadmap/spec.md` §V0.1.1.0）。其中 OpenSpec 规范体系和 Worker Profile & Skill 机制已基本完成，但 CodeGraph 代码索引、CI/CD 策略、Atomic Task Gate、Batch Pipeline 和 PO Agent 这 5 项缺口尚未补齐。本项目补齐上述缺口，使 V0.1.1.0 达到可交付状态，为 AI 协作开发提供制度化和工具化支撑。

Related Issues: #275 (CI/CD), #466 (Worker Profile -> Agent infrastructure), #284 (Atomic Task Gate), #345 (SBOM — 本版本不包含，见 V0.1.2.0)

## What Changes

### Scope IN

以下 5 项新能力将通过 OpenSpec 规范驱动方式完成（proposal -> design -> spec -> tasks -> doc/skill 实现）：

1. **codegraph-index** — CodeGraph 代码索引能力，支持 AI Agent 按符号、文件依赖关系和引用关系进行代码库查询
2. **ci-cd-strategy** — CI/CD 管线策略文档，定义构建/测试/发布的职责矩阵、门禁条件和分支策略
3. **atomic-task-gate** — Atomic Task Gate 门禁制度，定义原子任务粒度标准、checklist 和验证证据要求
4. **batch-pipeline** — Batch Pipeline 批量执行管线，定义 AI Agent 任务调度、并行执行和结果归集规范
5. **po-agent** — PO Agent 产品负责人代理角色，定义职责边界、审批权限和工作流节点

每项能力交付物：
- 规范文件：`openspec/changes/v0-1-1-0-supplement/specs/<name>/spec.md`
- 文档文件：`docs/05-ai-project-os/<name>.md`
- 代码索引附加：`.opencode/skills/codegraph/SKILL.md`（仅 `codegraph-index`）
- CI/CD 附加：`.github/workflows/` 微调以对齐策略文档（仅 `ci-cd-strategy`）

### Scope OUT

- **OpenSpec 规范体系本身** — 已完成，不在本变更范围内
- **Worker Profile & Skill 体系** — 已完成，不在本变更范围内
- **运行时功能开发** — 属于后续 V0.2.x+ 版本
- **SBOM 规范** — 属于 V0.1.2.0（Issue #345）
- **新编程语言或第三方服务** — 不引入
- **新 GitHub Issues** — 仅文档化和实现已有 Issue 决议
- **GitHub Actions 配额扩容** — 仅文档化策略，不涉及基础设施变更

## Capabilities

### New Capabilities

- `codegraph-index`: 定义 AI Agent 如何通过 AST 解析（`ast_grep_search`）、符号检索（`lsp_symbols`）和引用查找（`lsp_find_references`）对 C++20/QML 代码库进行结构化查询，并据此生成 `.opencode/skills/codegraph/SKILL.md` 技能文件和 `docs/05-ai-project-os/codegraph-index.md` 文档
- `ci-cd-strategy`: 定义 Huayan 项目的 CI/CD 管线策略，包括构建/测试/发布的职责矩阵、门禁条件（哪些检查必须通过才能合并）、分支策略与 workflow 对应关系、回滚策略和 workflow 命名规范；输出 `docs/05-ai-project-os/ci-cd-strategy.md` 文档并与 `.github/workflows/` 对齐
- `atomic-task-gate`: 定义原子任务门禁制度，包括 Atomic Task 定义标准（粒度、独立性、可验证性）、门禁 checklist、验证证据要求（构建、测试、编码检查）、Issue 拆分规则和审批流程；输出 `docs/05-ai-project-os/atomic-task-gate.md` 文档
- `batch-pipeline`: 定义 AI Agent 批量执行管线，包括任务调度模型、并行执行规范（任务分组、依赖管理）、结果归集和验证流程、错误处理和重试策略；输出 `docs/05-ai-project-os/batch-pipeline.md` 文档
- `po-agent`: 定义 Product Owner Agent 角色，包括职责边界（能做/不能做什么）、审批权限（哪些决策需要 PO 代理）、工作流节点（Issue 评审、PR 审批、Owner Gate）、与人工 PO 的协作模式；输出 `docs/05-ai-project-os/po-agent.md` 文档

### Modified Capabilities

- *无* — 本变更不修改已有能力的 REQUIREMENTS

## Impact

| 领域 | 影响 |
|---|---|
| 文档 | 新增 5 篇文档于 `docs/05-ai-project-os/`，总文件增加约 5 个 |
| Skills | 新增 `.opencode/skills/codegraph/SKILL.md` 技能文件 |
| CI/CD | `.github/workflows/` 中 9 个 workflow 文件可能微调命名与触发条件以对齐策略，不改变现有 CI 行为 |
| OpenSpec 变更 | 增加 1 个活跃变更（含 proposal, design, 5 specs, tasks） |
| 构建系统 | 无变更 |
| 运行时 | 无变更 |
| 依赖 | 无新增 |
