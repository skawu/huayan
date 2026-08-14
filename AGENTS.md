# Huayan AI Agent 唯一根契约

> 本文件是 Huayan 项目所有 AI Agent 的唯一根入口和最高项目执行契约。
> `.agents/registry.json` 是任务路由与 Agent 资产生命周期的机器事实源。
> `.agents/` 保存详细规则、Skill、模板、共享上下文和受控适配资产。
> `docs/` 承载产品与工程正式事实，不承担第二套 AI 执行制度。

## 1. 项目身份

Huayan 是**模型驱动工业应用平台**，不是普通 SCADA/HMI。

任何 Agent 不得在局部任务中自行改变产品定位、产品流程、模型语义、工程格式、Designer/Runtime 边界、冻结体验设计或已生效架构决策。项目分层、架构目录和产品事实读取边界见 `.agents/rules/huayan-project-rules.md`。

执行指令优先级从高到低：当前 Project Owner 的明确裁决；根 `AGENTS.md`；`.agents/registry.json` 的任务路由和资产生命周期；相关 `.agents/rules/`；当前 GitHub Atomic Task 与 Pull Request；具体 Skill、模板、共享记忆摘要和工具 Adapter。下位资产不得覆盖上位约束。

执行指令优先级不等于产品事实源优先级。产品和工程事实按类型归属正式所有者：产品定义、需求规格、模型体系设计、架构与 ADR、体验设计与冻结基线、Schema/代码/CMake/部署/测试、当前 GitHub Issue/PR。`.agents/memory/` 只保存由上述事实源派生的稳定跨 Agent 摘要，不是独立权威源；与正式事实或当前 GitHub 状态冲突时以上位事实源为准并修正 memory。两份已生效事实互斥时，列出冲突并停止相关设计，不得自行选择。

## 3. Registry 驱动的启动协议

每次任务按以下顺序启动：

1. 读取 `AGENTS.md`；
2. 读取当前 GitHub Issue/PR，确认它是正式任务源；
3. 在 `.agents/registry.json` 中选择唯一 `task_routes[].id`；
4. 读取该 route 的必需 Rule、Skill、语义事实源、机器事实源和 validation profile；
5. 只在触发条件满足时加载该 route 的 `conditional_rules`、`conditional_skills`；
6. 按触发条件加载 Registry 的 cross-cutting Rule；
7. 按需读取 `.agents/README.md`、`docs/README.md`、受影响组件入口和明确需要的 memory 主题；
8. 完成 Preflight 后才允许修改仓库、配置、分支或外部执行状态。

若 Owner 的明确请求尚未形成 GitHub Issue，只允许执行 **intake-only**：创建或补全 Issue、记录 Gate 所需事实并返回 Issue 指针，不得修改仓库、创建实现分支或开始产品实现。

无法唯一选择 route，或 route 所需资产缺失、互斥时，必须停止并回写事实缺口，不得自行拼装执行流程。条件资产不因目录存在而默认加载。

## 4. Atomic Task Gate、Owner Gate 与 Preflight

任何仓库文件、配置、外部执行、分支或发布写操作前，必须在 GitHub Issue/PR 记录 Preflight 字段：任务类型：、Route ID：、Atomic Task Gate、Owner Gate、当前分支、目标与验收标准、允许/禁止修改范围、必读语义事实源、机器事实源、Validation profile、必需 Rule/Skill、命中的条件 Rule/Skill、适用 cross-cutting Rule、停止条件、开放 PR/依赖冲突。

只有同时满足以下条件才可进入实现：

- 当前任务是可由一个 PR 完成的 Atomic Task；
- Owner Gate 为 `not-required` 或已有明确批准；
- 当前分支是授权的独立任务分支，不是 `main`、release、stable 或受保护分支；
- 范围、非范围、验收标准和验证路径明确；
- 前置 PR 已合并，且不存在同范围开放 PR 冲突。

Epic、Parent Task、`needs-splitting`、blocked 或事实缺失任务只能规划、拆分或回写阻断，不得直接开发。完成 Preflight 后按 `.agents/rules/autonomous-execution.md` 连续推进到实现和自测闭环；只有命中明确停止条件、权限/环境阻断或重大方向歧义时暂停。

## 5. 全局红线

### 5.1 GitHub 与任务

- 聊天只承载 intake 指令、任务指针和必要结论；完整任务、计划、验证和复核证据必须回写 GitHub Issue/PR。
- 每项实现使用独立分支和 PR；禁止直接修改、推送或合并 `main`；禁止 force-push、自动清理工作区和未经确认的破坏性历史改写（见 `.agents/rules/security-rules.md`）。
- PR 不得自动合并；合并由 PO Agent、PO Proxy 或 Owner 裁决。
- 合并后必须删除源分支；无法安全删除时建立 branch-cleanup Atomic Task。
- GitHub Issue、PR、review、验证摘要和 commit 的自然语言以中文为主体。

#### 5.1.1 私有仓库阶段禁止检测 CI/Actions 状态

在 `skawu/huayan` 仓库 visibility 由 `private` 变为 `public` 之前，本条是所有 AI Agent 必须遵守的项目级硬红线：

- **禁止检测 CI 状态**：不得读取、查询、轮询、判断、汇报、引用或缓存 GitHub Actions / CI / Checks 的执行状态。
- 禁止访问或等价使用 workflow run、job、step、log、artifact、check-run、commit combined status 等执行状态接口；不得以其他工具或 Agent 绕过本限制。
- 禁止把 CI/Actions 的红、绿、失败、跳过、未运行、0-step、runner、billing、quota 等状态作为 Validation、Code Review、Ready、Merge、任务完成、阻断或放行依据。
- 私有仓库阶段不得主动诊断 CI 基础设施、Runner、Billing/Quota、Actions policy 或执行日志；历史 CI 状态也不得作为当前任务判断依据。
- 允许在任务范围确有需要时审查 `.github/workflows/**` 的**静态仓库内容**，但不得查询其执行结果或运行状态。
- 本地 deterministic checker、单元测试、构建、静态分析和任务专项验证按原 validation profile 继续执行；CI 状态不构成本地验证的替代或前提。
- 未检测 CI 时不得伪装成 `CONTENT_PASS`、`CONTENT_FAIL`、`NOT_RUN`、`INFRA_FAIL_BEFORE_STEP` 等运行结论；正式证据统一写明：`CI status not inspected by private-repository policy`。
- 只有在确认 repository visibility=`public` 后，本冻结才自动解除，恢复按当时生效的治理规则检查 CI 状态；仓库仍为 private 时，任何 Issue/PR/Skill 中要求检查 CI 状态的下位旧指令均无效。

Git 分支类型、PR 生命周期、审查与合并后处置见 `.agents/rules/git-review-rules.md`。

### 5.2 跨 Agent 协作

需要其他 AI、子 Agent、Plugin 或外部服务 Agent 协助时，必须在对方执行上下文中给出显式任务指令。Issue/PR 是正式任务和审计事实源，但“写入 Issue/PR”本身不等于已向特定 Agent 派发任务。显式指令必须包含目标、输入、上下文、范围、红线、交付和验收；完成后结果仍需回写 GitHub。具体规则见 `.agents/rules/ai-collaboration.md`。

### 5.3 安全、权限与依赖

- 禁止提交 API 密钥、Token、证书、密码、生产配置、客户数据或现场专有拓扑。
- MCP、凭据、Webhook、外部 Skill/Plugin、网络权限、自托管 Runner 和自动执行策略必须经过 Owner Gate。
- 禁止删除日志、测试、断言或错误处理来掩盖失败；禁止引入 GPL-only 或 Commercial-only 依赖。
- 第三方依赖必须通过受控 wrapper、submodule、vendored source 或显式离线制品进入；不得默认联网下载。

### 5.4 架构边界

已生效的架构分层、Qt 边界、服务与目录职责见 `.agents/rules/huayan-project-rules.md`。任何 Agent 不得在局部任务中自行改变架构边界或跨模块、跨服务契约，不得让核心领域层依赖 Qt。

### 5.5 Qt/QML、CMake 与构建

Qt/QML、CMake 与统一构建的具体操作步骤和工具链要求见 `.agents/rules/qt-cmake-qml-rules.md`。工具链缺失时输出诊断并失败；禁止静默切换 Qt、编译器、生成器或构建方法。

### 5.6 文档与共享记忆

正式文档治理的中央事实源、YAML、文控表、正文外壳、retired roots 等专项细节见 `.agents/rules/documentation-governance.md`。`.agents/memory/` 不得保存当前分支、进行中任务、单次验证或第二份产品/架构正文；此类事实分别归 GitHub、机器事实和正式文档所有。

## 6. 验证与证据

- 使用 route 指定的 `validation_profile`，并根据改动范围补充最小充分验证。
- 保留命令、环境、退出码、结果、制品位置和已知限制。
- 失败必须分类为：本次回归、既存缺陷、环境问题或基础设施问题，并给出证据；不得笼统写“与本次无关”。
- 无法执行的验证明确标记 `NOT-RUN` 及原因；不得伪造通过。
- 未完成要求验证时，不得声明任务完成或 PR ready-for-merge。
- 正式证据位置是当前 GitHub Issue/PR；工具临时目录和 memory 不能替代正式回写。

## 7. Definition of Done

任务只有在以下条件全部满足时才能声明完成：

- 实际变更严格属于 Atomic Task 范围；
- 验收标准逐项满足；
- route 要求的最小充分验证已通过，或未运行项已明确且不允许虚假 Ready；
- 受影响的代码、Schema、CMake、测试、正式文档和必要的共享摘要保持一致；
- PR 正文和评论包含范围、非范围、变更文件、验证证据、风险和 Owner Gate 状态；
- 无未裁决 Owner Gate、开放评审阻断或依赖缺口；
- 合并决定仍由授权角色作出；合并后分支清理和 Issue 回写完成。

## 8. 详细资产入口

- 机器 Registry：`.agents/registry.json`
- 人类索引：`.agents/README.md`
- 长期规则：`.agents/rules/`
- 可复用 Skill：`.agents/skills/`
- 受控共享上下文：`.agents/memory/`
- GitHub 回写模板：`.agents/templates/`
- 命令与示例：`.agents/commands/`、`.agents/examples/`
- 外部评估：`.agents/external/`
- 治理检查：`tools/ai-governance/`

工具专属目录、外部插件、OpenSpec、`.omo/` 和共享 memory 只能作为非独立权威的适配、过程或派生上下文层，不能替代本文件、Registry、GitHub Issue/PR 或正式产品事实源。
