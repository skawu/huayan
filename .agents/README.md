# Huayan AI Agent 资产索引

> 状态：规范  
> 语言：中文主体  
> 维护人：Project Owner  
> 最后更新：2026-08-06

根 `AGENTS.md` 是 Huayan AI Agent 的唯一入口和最高项目执行契约。  
`.agents/registry.json` 是任务路由、Rule/Skill 生命周期和验证 profile 的机器事实源。  
本 README 只提供人类可读导航，不维护第二套执行制度。

## 1. 目录职责

```text
.agents/
├── registry.json  任务路由与资产生命周期机器事实源
├── README.md      人类可读索引
├── rules/         长期、工具中立的项目规则
├── skills/        单一职责、可验证、项目本地维护的执行方法
├── memory/        由正式事实派生的跨 Agent 受控共享摘要
├── adapters/      工具专属配置与同步 manifest，全部 canonical=false
├── commands/      可选命令入口，不得覆盖 Skill 和构建规范
├── templates/     GitHub Issue/PR 回写模板
├── examples/      非规范示例
├── external/      带日期的外部评估快照，canonical=false
└── scripts/       manifest 驱动的工具适配同步入口，canonical=false
```

职责边界：

- `rules/` 细化长期约束，不写具体工具运行参数；
- `skills/` 提供工具中立的项目执行方法，不是任务事实源，不得绕过 GitHub Issue/PR；
- `memory/` 只保存由上位事实源派生的稳定摘要，不得覆盖正式文档、机器事实或 GitHub 动态状态；
- `adapters/` 保存 OpenCode、Claude、OMO 等工具专属 mode、temperature、permission、目标路径和同步计划，全部声明 `canonical=false`；
- `templates/` 只规定回写结构，不固定与任务类型无关的命令；
- `commands/`、`examples/` 和 `scripts/` 是辅助入口，不能取得 canonical 权威；
- `external/` 只保存评估日期、来源线索、采用方式、历史 Gate 和待复核风险；旧快照不代表当前许可证、版本、遥测或安全结论；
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
| Agent 治理 | `governance.agent-assets` | AGENTS、Registry、Rule、Skill、memory、adapter、模板和治理脚本 |
| 标准 C++ | `code.cpp` | 无 Qt 的后台、领域与应用代码 |
| Qt/QML | `ui.qml` | Designer、Runtime 和共享 UI |
| 构建 | `build.cmake` | CMake、Preset、安装、打包与依赖入口 |
| 正式文档 | `docs.formal` | 中央正式文档与文档治理 |
| 架构设计 | `architecture.design` | 产品、模型、架构、ADR 和跨域设计 |
| PR 审查 | `review.pr` | 当前 Pull Request 的范围、代码和证据审查 |
| 发布 | `release.delivery` | 受控发布、安装包和交付制品 |

具体必需/条件 Rule、Skill、事实源和停止条件只以 `registry.json` 为准。

WBS 治理：`.agents/rules/wbs-governance.md` 冻结 WBS 语义、四类边界判定（KEEP/MERGE/SPLIT/DEMOTE）、四问 Gate、Existing Artifact Coverage 与同主题责任矩阵；配套模板 `.agents/templates/WBS_ISSUE_TEMPLATE.md` 与 `.agents/templates/WBS_REVIEW_TEMPLATE.md`。`wbs-governance` 已注册为 WBS 治理 Rule；目标生效范围仅为 WBS planning/review。当前 Registry schema v4 尚未提供 rule-level conditional loading，因此 Pack A 不将其无条件加入现有 Route；具体条件装配由 #1461 处理。

`wbs-planner`：`Product Version / Technical Baseline → first-layer WBS/Gate candidate plan`。把已批准产品/技术基线下沉为第一层 WBS/Gate 候选计划；不拆 Atomic Task；负责 create / revise / restructure 与按 review result 修订。作为 conditional skill 接入 `architecture.design`（`plan` phase），不进入 `implement` 默认链。

`wbs-reviewer`：`candidate / existing WBS/Gate → semantic quality review`。独立审核粒度/重复/缺失/层级/责任/语义质量，输出 `wbs-review-result`（revision / owner-gate / approved）；不拆分、不判 claimability、不裁决 Product Version、不做 PR code review。作为 conditional skill 接入 `architecture.design`（`plan` phase）。`wbs-planner` 不代替 reviewer，也不"自己拆、自己审、自己通过"。

`planning`：`approved WBS / Parent Task → Atomic Task DAG`。在 `architecture.design` 中为 conditional skill（仅当需要 scope decomposition 或把已批准 WBS/Parent Task 拆成 Atomic Task DAG 时在 `plan` phase 加载），不再作为默认 required skill。

`architecture.design` 的 GitHub Project 交互统一归入 **`project-planning-operation` execution mode**：仅 projection / 审计已批准 WBS / Parent Goal / FR-FE / DDG-IRG 事实，不拥有 WBS decomposition、review 或 task planning；写操作受 `autonomous-execution.md` 的 Project-only mutation write-guard 约束，父目标再锚定受 Parent Goal Re-anchor Gate 约束。详见 `.agents/rules/wbs-governance.md` §9 与 `.agents/rules/autonomous-execution.md`。

三个 decomposition/review owner 在机器上互斥：`wbs-planner`、`wbs-reviewer`、`planning` 中任意两者在同一 plan context 同时显式选择都会 fail-closed（conflicting ownership）。三者应通过 handoff 串行工作：Planner 创建 candidate → Reviewer 独立 review → 通过后 Planning 拆 Atomic Task DAG；`planning + wbs-planner`、`wbs-reviewer + wbs-planner`、`wbs-reviewer + planning` 均不允许并行。

`wbs-planner` 输出始终标记 `review_required=true`：每个 wbs-plan 必须经过独立 `wbs-reviewer` 复核（revision → wbs-planner、semantic ambiguity → owner-gate、PASS → planning）后才允许进入 `planning`。

## 4. 必需资产与条件资产

- `rules` / `skills`：当前 route 每次必须读取和执行的最小链；
- `conditional_rules` / `conditional_skills`：只有 `when` 条件满足时加载；
- `cross_cutting_rules`：跨 route 触发，如全部任务的 security、实现阶段的 autonomous execution、跨 Agent 协作时的 collaboration。

示例：

- 普通 QML 缺陷不默认加载 UI 设计 Skill；只有视觉、交互或冻结体验变化时才加载 `huayan-ui-ux`；
- 正常实现不默认加载 Qt 调试 Skill；只有复现/诊断 Qt、QML、CMake 故障时才加载；
- Atomic 治理任务不默认加载 Planning；只有 Gate 判为非 Atomic 时才加载；
- 当前 PR review 不默认加载全部 Qt/文档规则，只按 changed files 条件加载。

## 5. Cross-cutting Rule

- `security`：全部任务；
- `autonomous-execution`：实现或长任务在 Preflight 完成后连续推进；
- `ai-collaboration`：调用其他 AI、子 Agent、Plugin 或外部 Agent 时必须显式派发任务；协议已升级为「事实源与转发职责分离」——GitHub Issue/PR 是完整任务事实源，转发只写引用+必要增量（见 `.agents/rules/ai-collaboration.md`）。标准信封模板：`.agents/templates/agent-task-relay.md`（任务转发）、`.agents/templates/agent-result.md`（结果回执）。`目标 Agent：` 字段仅在多 Agent 并行且路由有歧义时使用，单 Agent 流程不强制。

Cross-cutting Rule 只补充 route，不得替代任务分类和上位事实源。

## 6. 生命周期状态

| 状态 | 含义 |
|---|---|
| `active` | 可由对应 route 正常调用 |
| `restricted` | 默认禁止进入默认 phase_skills；唯一被 grandfather 的例外仅 `(release.delivery, deliver, release-executor)` 精确三元组，其余所有 restricted Skill 一律 fail-closed |
| `manual-only` | 按需人工触发，禁止进入任何默认 phase_skills 加载 |
| `redirected` | 兼容入口；必须转到 `replaced_by`，不得继续扩展 |
| `retired` | 禁止活动调用，只保留历史追踪 |
| `needs-review` | 当前保留但未进入默认 Core 路由，等待专项收敛 |

迁移台账只描述文档重构处置状态，不能替代本 Registry 的运行生命周期。

## 7. Scoped Instruction（V2.1 装配元数据）

Scoped Instruction 是 Registry 对 Rule 的装配元数据，不是第二份规则正文：

- `instruction_scopes` 中的 scope 只引用 `.agents/rules/` 已登记的 Rule ID；
- canonical Rule 正文仍只有 `.agents/rules/**` 一份；
- 所有初始 scope 均为 `shadow`：可由解析器/后续可观测工具显示，但不进入默认执行上下文，因此不改变 V2 当前 Agent 实际加载链；
- shadow scope 不进入正式装配；只有 `active` scope 才进入；
- 解析语义为 additive-only：多个命中 scope 的 Rule 取稳定并集并去重，不支持 override/exclude/priority；命中显式 `conflicts_with` 时失败关闭；
- 上下文可观测入口 `show_agent_context`（AT-04A，`tools/ai-governance/`）是只读确定性解析层，只展示现有 canonical facts 的装配关系与资产体积；shadow 仅作 preview，不进入 effective；工具 Adapter 渲染与同步由后继 AT-04B 承接，本层不生成任何工具私有目标。
- 渐进式 Skill 装载（AT-06，schema v4）：每个 Route 的 `phase_skills` 冻结决定 Skill 在哪些 Phase 作为完整正文装载；当前 Phase 只装载本阶段必需 Skill 与显式选择的合法 conditional Skill，deferred／未选 conditional Skill 只保留 Registry 元数据、不读取正文、不进入 Context／Projection payload。唯一解析入口为 `agent_governance.registry.resolve_phase_skill_plan()`，由 `check_agent_phase_loading.py` 冻结校验 24 项矩阵。

Context CLI 是只读可观测入口，示例（其余参数见 `--help`）：

```bash
python tools/ai-governance/show_agent_context.py \
  --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml
python tools/ai-governance/show_agent_context.py \
  --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml \
  --include-shadow --format json
python tools/ai-governance/check_agent_context.py
```

边界：`show_agent_context` 不联网、不安装、不执行 Shell、不修改仓库或工具私有目标；`check_agent_context.py` 对真实 Registry 运行冻结矩阵并 fail-closed，已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

Projection 层（AT-04B1）在 Context 之上建立只读、确定性、dry-run-only 的 Adapter Projection：把必需正文资产 / 条件候选 / shadow preview 三层分离，物理去重并度量唯一 payload 体积。它只复用 `resolve_agent_context()`，不复制 Route/Scope/path/Hash 逻辑；不生成工具私有语法、不写入工具私有目录、不启用 Adapter（工具格式与同步由 AT-04B2 承接）。默认 JSON 不含正文，仅 `--emit-content` 向 stdout dry-run 输出拼接内容：

```bash
python tools/ai-governance/show_agent_projection.py \
  --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml
python tools/ai-governance/show_agent_projection.py \
  --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml \
  --include-shadow --emit-content --format text
python tools/ai-governance/check_agent_projection.py
```

边界：`show_agent_projection` 只读 stdout、不联网不安装不写文件；`check_agent_projection.py` 对真实 Registry 运行 18 项冻结矩阵并 fail-closed，已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

根契约薄化（AT-05）由 `tools/ai-governance/check_agent_root_contract.py` 冻结校验：根 `AGENTS.md` 体积与七类锚点、Route/Scope/Rule 冻结快照、专项约束唯一归位、八场景 Context 不阻断、以及 checker 零写入与零 bytecode。已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

渐进式 Skill 装载（AT-06）由 `tools/ai-governance/check_agent_phase_loading.py` 冻结校验 24 项矩阵：Registry schema v4、八 Route × 七 Phase 默认 body count ≤ 2、phase union 与原 skills 一致、conditional phases 冻结、deferred／selected conditional 负向矩阵、Context v3／Projection v2 一致性、Adapter receipt 记录 projection schema v2、零写入零 bytecode、以及 AT-05 vs AT-06 payload 对比。已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

Skill 生命周期收敛（AT-08）由 `tools/ai-governance/check_agent_skill_lifecycle.py` 冻结校验 12 项 Machine gate：Skill `needs-review` 必须为 0、status 只能用既有枚举、redirect 必须有合法 `replaced_by` 且 replacement 非 redirected/retired/needs-review、retired 不得被 Route 引用、restricted（无 owner-gate）/manual-only 不得进入默认 phase_skills、不得新增 Skill ID、Core Skill 与八 Route/Phase/Profile/Scope/Rule/Adapter 结构不漂移、governance 检查集仅唯一新增本 checker、CLI 确定性零写入零 bytecode。`industry-suite` / `spec-aligner` 已按证据收敛为 `manual-only`。已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

## 8. Core Skill Pack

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

专项 Skill 只在 route 明确引用时加载。`huayan-ui-ux` 是 Huayan 本地维护的 Qt/QML UI/UX 专项 Skill；外部品牌兼容 ID `ui-ux-pro-max` 只做 redirect。`release-executor`、`branch-cleanup` 等受限 Skill 不得因目录存在而自动执行。

### 8.1 Core Skill Contract（AT-07A）

`atomic-task-gate`、`planning`、`coding`、`validation` 四个 active Core Skill 通过 YAML front matter 声明机器可验证的职责契约（单一 Owner、明确输入/输出产物、精确 Handoff），正文 `Contract`/`Handoff` 章节与 front matter 保持一致：

| Skill | ownership | produces | handoff_to |
|---|---|---|---|
| `atomic-task-gate` | execution-eligibility | gate-record | planning / branch-lifecycle / owner-gate |
| `planning` | task-decomposition | decomposition-plan | atomic-task-gate |
| `coding` | scoped-implementation | change-set-handoff | validation |
| `validation` | final-verification | validation-evidence | coding / code-review / pr / owner-gate |

契约链：

```text
Issue / Registry facts → atomic-task-gate → gate-record
  ├─ non-atomic → planning → decomposition-plan → child Issue → atomic-task-gate
  ├─ claimable  → branch-lifecycle → coding → change-set-handoff → validation
  │     → validation-evidence → coding / code-review / pr / owner-gate
  └─ pending decision → owner-gate
```

`ownership` 与 `produces` 在四 Skill 中唯一；`consumes`/`handoff_to` 按 Issue #1303 顺序冻结。三个 redirect 兼容入口 `issue-triage` → `atomic-task-gate`、`issue-splitter` → `planning`、`local-validation` → `validation` 只做 redirect，不复制上述职责。契约由 `tools/ai-governance/check_core_skill_boundaries.py` 冻结校验 18 项矩阵，已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

### 8.2 Git Delivery Skill Contract（AT-07B）

`branch-lifecycle`、`git-commit`、`pr`、`code-review`、`owner-gate` 五个 active delivery Skill 通过 YAML front matter 声明机器可验证的职责契约（单一 Owner、明确输入/输出产物、精确 Handoff），正文 `Contract`/`Handoff` 章节与 front matter 保持一致：

| Skill | ownership | produces | handoff_to |
|---|---|---|---|
| `branch-lifecycle` | branch-state-lifecycle | branch-state | coding / git-commit / pr / branch-cleanup / owner-gate |
| `git-commit` | commit-formation | commit-record | pr / coding / owner-gate |
| `pr` | pr-delivery-lifecycle | pr-record | code-review / owner-gate / branch-lifecycle / branch-cleanup |
| `code-review` | pr-review-findings | review-record | coding / validation / pr / owner-gate |
| `owner-gate` | owner-decision-recording | owner-gate-record | atomic-task-gate / branch-lifecycle / coding / validation / pr / release-executor |

`ownership` 与 `produces` 在五 Skill 中唯一，且不与 AT-07A 四个 Core Skill 的 `produces` 冲突。`consumes`/`handoff_to` 按 Issue #1307 顺序冻结。三个 review redirect 兼容入口 `pr-review` → `code-review`、`ci-workflow-review` → `code-review`、`security-buddy` → `code-review` 只做 redirect，不复制职责；`branch-cleanup` 保持 `restricted`。Registry `governance_policies.git_policy` 冻结分支命名、保护与合并规则。契约由 `tools/ai-governance/check_git_delivery_boundaries.py` 冻结校验 18 项矩阵，已纳入 governance validation profile 与 `ai-governance-smoke.yml`。

## 9. Adapter 与同步规则

`.agents/adapters/manifest.json` 是工具副本同步计划的唯一来源。当前规则：

- 只同步 manifest 明确登记的 source/target，不扫描并复制全部 Skill；
- `.agents/scripts/sync_agent_assets.py --check` 只读检查 missing、stale 和 marker-managed orphan；
- `--write` 只覆盖或创建登记目标；默认不删除未知文件或 orphan；
- `.sh` / `.ps1` 只是薄 wrapper，必须调用同一个 Python 实现并转发退出码；
- optional 工具根不存在时可跳过；required 目标缺失才阻断；
- 同步器离线运行，不安装工具、不访问网络、不读取凭据；
- 工具目录中的副本不得反向覆盖 `.agents/`，也不得成为 Rule/Skill/产品事实源；
- 实际安装、启用、网络、遥测、凭据或外部能力变更仍需独立 Owner Gate。

### 9.1 Projection 投影 Adapter

`.agents/adapters/manifest.json` 的 `projection_adapters` 区域登记**显式启用**的投影 Adapter：把 `AgentProjection`（AT-04B1）冻结 payload 通过模板渲染为工具 agent 文件。渲染只读取该区域，不改动 `adapters` 静态同步语义。

- 渲染入口 `tools/ai-governance/render_agent_adapter.py`，三种互斥模式：`--stdout`（只输出，不写文件）、`--check`（分类固定目标状态，非零退出）、`--write`（仅原子写 manifest 固定目标，显式操作）；
- 冻结矩阵校验 `tools/ai-governance/check_agent_adapter_render.py`；
- 模板不是事实源，只含 front matter、managed marker、generated-file 警告、receipt 占位与 payload 插入位，占位符 `{{MANAGED_MARKER}}`/`{{RECEIPT_JSON}}`/`{{PROJECTION_PAYLOAD}}` 各恰好一次；
- 只接受 manifest 登记的固定 template/target，不接受任意输出路径、Shell、URL；`--write` 不执行 Git、不提交 `.opencode/**`、不修改 `.gitignore`；
- 渲染目标不自动成为默认 Agent，activation 显式；实际启用仍需独立 Owner Gate。

## 10. 外部评估快照

- `.agents/external/` 是 non-canonical 历史快照，不是当前供应链事实源；
- 每次实际采用前必须固定 source ref，重新核验 LICENSE、NOTICE、数据流、权限、遥测和采用方式；
- `NOASSERTION` 或 `not-verified` 只表示证据不足，不自动等于允许或拒绝；
- 历史“允许方法论参考”不等于允许安装、vendor 或启用；
- README 不复述具体外部工具结论，具体快照与证据方法只在 `external/` 中维护。

## 11. 产品事实、机器事实与共享 memory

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

## 12. 资产变更规则

- 新增、修改、重定向、降级或删除 Rule/Skill/memory/adapter 必须通过独立治理任务和 PR；
- 新增 Skill 必须登记 Registry，声明状态、类别、风险和 Owner Gate；
- 新增 Rule 必须登记 Registry，并声明是否为 route Rule 或 cross-cutting Rule；
- redirect 必须有有效 `replaced_by`，不得形成环；
- Adapter 必须登记 manifest/Registry、声明 `canonical=false`，工具副本不得反向覆盖源；
- 普通业务 PR 不得顺手修改 Agent 治理资产；
- 变更后至少运行 Registry/资产检查、文本编码检查和任务要求的 validation profile。

## 13. 文档治理入口

涉及正式文档时，route 必须包含：

- `.agents/rules/documentation-governance.md`
- `docs/README.md`
- `docs/manifest.yaml`
- `tools/docs/rules.json`
- 当前文档任务和被治理文档的上位事实源

文档格式修复不得顺带修改产品语义。
