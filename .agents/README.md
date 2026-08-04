# Huayan AI Agent 资产索引

> 状态：规范  
> 语言：中文主体  
> 维护人：Project Owner  
> 最后更新：2026-08-04

根 `AGENTS.md` 是 Huayan AI Agent 的唯一入口和最高项目执行契约。  
`.agents/registry.json` 是任务路由、Rule/Skill 生命周期和验证 profile 的机器事实源。  
本 README 只提供人类可读导航，不维护第二套执行制度。

## 1. 目录职责

```text
.agents/
├── registry.json  任务路由与资产生命周期机器事实源
├── README.md      人类可读索引
├── rules/         长期、工具中立的项目规则
├── skills/        单一职责、可验证的执行方法
├── memory/        由正式事实派生的跨 Agent 受控共享摘要
├── commands/      可选命令入口，不得覆盖 Skill 和构建规范
├── templates/     GitHub Issue/PR 回写模板
├── examples/      非规范示例
├── external/      外部 Skill/Plugin 评估快照
└── scripts/       工具适配与同步脚本，canonical=false
```

职责边界：

- `rules/` 细化长期约束，不写具体工具操作流程；
- `skills/` 提供执行方法，不是任务事实源，不得绕过 GitHub Issue/PR；
- `memory/` 是相对私有 Agent 瞬态记忆的受控共享副本，只保存由上位事实源派生的稳定摘要，不得覆盖正式文档、机器事实或 GitHub 动态状态；
- `templates/` 只规定回写结构，不固定与任务类型无关的命令；
- `commands/`、`examples/`、`scripts/` 和工具目录是辅助层，不能取得 canonical 权威；
- `external/` 只记录评估、来源、批准状态和风险，不表示默认启用；
- `tools/docs/rules.json` 登记的 retired root 禁止恢复为规则、任务或阅读入口。

## 2. 使用方式

1. 从根 `AGENTS.md` 开始；
2. 读取当前 GitHub Issue/PR；
3. 在 `registry.json` 的 `task_routes` 中选择唯一 route；
4. 读取 route 的必需 Rule、Skill、事实源和 validation profile；
5. 只在 `when` 条件满足时加载 `conditional_rules` 和 `conditional_skills`；
6. 按触发条件加载 Registry 的 cross-cutting Rule；
7. 只在任务明确需要时读取相关 memory 主题；
8. 把 Preflight 回写 GitHub 后再执行；
9. 无法唯一路由、资产缺失或事实冲突时停止，不自行拼接流程。

若请求尚未形成 Issue，只能做 intake-only：创建/补全 Issue 并返回指针，不能开始仓库实现、创建实现分支或执行外部安装。

禁止批量加载全部 Skill、Rule 或 memory 来代替任务分类。条件资产不因目录存在而默认加载；Registry 的 `needs-review`、`manual-only`、`restricted` 和 `redirected` 资产不得被当作默认执行链。

## 3. 当前任务路由

| 任务类型 | Route ID | 主要用途 |
|---|---|---|
| Agent 治理 | `governance.agent-assets` | AGENTS、Registry、Rule、Skill、memory、模板和治理脚本 |
| 标准 C++ | `code.cpp` | 无 Qt 的后台、领域与应用代码 |
| Qt/QML | `ui.qml` | Designer、Runtime 和共享 UI |
| 构建 | `build.cmake` | CMake、Preset、安装、打包与依赖入口 |
| 正式文档 | `docs.formal` | 中央正式文档与文档治理 |
| 架构设计 | `architecture.design` | 产品、模型、架构、ADR 和跨域设计 |
| PR 审查 | `review.pr` | 当前 Pull Request 的范围、代码和证据审查 |
| 发布 | `release.delivery` | 受控发布、安装包和交付制品 |

具体必需/条件 Rule、Skill、事实源和停止条件只以 `registry.json` 为准。

## 4. 必需资产与条件资产

- `rules` / `skills`：当前 route 每次都必须读取和执行的最小链；
- `conditional_rules` / `conditional_skills`：只有 `when` 条件满足时才加载；
- `cross_cutting_rules`：跨 route 触发，如全部任务的 security、实现阶段的 autonomous execution、跨 Agent 协作时的 collaboration。

示例：

- 普通 QML 缺陷不默认加载 UI 设计 Skill；只有视觉、交互或冻结体验变化时才加载；
- 正常实现不默认加载 Qt 调试 Skill；只有复现/诊断 Qt、QML、CMake 故障时才加载；
- Atomic 治理任务不默认加载 Planning；只有 Gate 判为非 Atomic 时才加载；
- 当前 PR review 不默认加载全部 Qt/文档规则，只按 changed files 条件加载。

## 5. Cross-cutting Rule

- `security`：全部任务；
- `autonomous-execution`：实现或长任务在 Preflight 完成后连续推进；
- `ai-collaboration`：调用其他 AI、子 Agent、Plugin 或外部 Agent 时必须显式派发任务。

Cross-cutting Rule 只补充 route，不得替代任务分类和上位事实源。

## 6. 生命周期状态

| 状态 | 含义 |
|---|---|
| `active` | 可由对应 route 正常调用 |
| `restricted` | 只有明确任务范围或 Gate 满足时可使用 |
| `manual-only` | 按需人工触发，不进入默认执行链 |
| `redirected` | 兼容入口；必须转到 `replaced_by`，不得继续扩展 |
| `retired` | 禁止活动调用，只保留历史追踪 |
| `needs-review` | 当前保留但未进入默认 Core 路由，等待专项收敛 |

迁移台账只描述文档重构处置状态，不能替代本 Registry 的运行生命周期。

## 7. Core Skill Pack

当前核心能力由 Registry 控制：

- `atomic-task-gate`
- `owner-gate`
- `branch-lifecycle`
- `planning`
- `coding`
- `validation`
- `git-commit`
- `pr`
- `code-review`

“Core”表示项目级基础能力，不表示每个 route 都应全量加载。实际执行只读取 route 的必需 Skill 和命中的条件 Skill。

专项 Skill 只在 route 明确引用时加载。`release-executor`、`branch-cleanup` 等受限 Skill 不得因目录存在而自动执行。

## 8. 产品事实、机器事实与共享 memory

Rule/Skill 只管理执行方式，不能覆盖产品事实。产品语义仍按根契约规定的链路读取：

```text
产品定义与边界
→ 正式需求
→ 统一模型体系
→ 架构、ADR 与体验设计
→ 软件设计、开发指南和测试验收
→ Schema、代码、CMake、部署与测试证据
```

动态任务、计划、验证、Owner Gate 和完成证据必须进入当前 GitHub Issue/PR。

`.agents/memory/` 只对私有 Agent 瞬态记忆提供跨 Agent 共享副本：

- 可记录由正式事实源派生的稳定偏好、环境提示、已确认缺陷和工具陷阱；
- 不得记录当前分支、进行中任务、单次验证或第二份产品/架构正文；
- 与正式文档、机器事实或 GitHub 状态冲突时，以上位事实源为准并修正 memory；
- `index.md` 的“唯一事实”仅指 memory 层内部去重，不表示取代项目正式事实所有者。

## 9. 资产变更规则

- 新增、修改、重定向、降级或删除 Rule/Skill/memory 主题必须通过独立治理任务和 PR；
- 任何新增 Skill 必须登记 Registry，声明状态、类别、风险和 Owner Gate；
- 新增 Rule 必须登记 Registry，并声明是否为 route Rule 或 cross-cutting Rule；
- redirect 必须有有效 `replaced_by`，不得形成环；
- 工具适配副本不得反向覆盖 `.agents/`；
- 普通业务 PR 不得顺手修改 Agent 治理资产；
- 变更后至少运行 Registry/资产检查、文本编码检查和任务要求的 validation profile。

## 10. 文档治理入口

涉及正式文档时，route 必须包含：

- `.agents/rules/documentation-governance.md`
- `docs/README.md`
- `docs/manifest.yaml`
- `tools/docs/rules.json`
- 当前文档任务和被治理文档的上位事实源

文档格式修复不得顺带修改产品语义。
