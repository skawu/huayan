# Huayan AI Agent 唯一根契约

> 本文件是 Huayan 项目所有 AI Agent 的唯一根入口和最高项目执行契约。

## 1. 项目身份

Huayan 是**模型驱动工业应用平台**，非普通 SCADA/HMI。

任何 Agent 不得在局部任务中自行改变产品定位、产品流程、模型语义、工程格式、Designer/Runtime 边界、冻结体验设计或已生效架构决策。项目分层、架构目录和产品事实读取边界见 `.agents/rules/huayan-project-rules.md`。

执行指令优先级从高到低：当前 Project Owner 的明确裁决；根 `AGENTS.md`；`.agents/registry.json` 的任务路由和资产生命周期；相关 `.agents/rules/`；当前 GitHub Atomic Task 与 PR；具体 Skill、模板、共享记忆摘要和工具 Adapter。下位资产不得覆盖上位约束。

执行指令优先级不等于产品事实源优先级。产品和工程事实按类型归属正式所有者：产品定义、需求规格、模型体系设计、架构与 ADR、体验设计与冻结基线、Schema/代码/CMake/部署/测试、当前 GitHub Issue/PR。`.agents/memory/` 只保存由上述事实源派生的稳定跨 Agent 摘要，非独立权威源；与正式事实或当前 GitHub 冲突时以上位为准并修正 memory。两份已生效事实互斥时，列出冲突并停止设计。

## 3. Registry 驱动的启动协议

启动分**两种明确模式**，其余 Registry 资产加载顺序两种模式共用：

- **Explicit Task Mode**（默认）：用户/Coordinator 提供明确 Issue/PR 指针，按既有步骤启动，行为不回退；
- **Self-discovery Mode**：用户/Coordinator 只要求“执行当前 Ready 工作”而**不提供** Issue 编号时，Agent 依据 `AGENTS.md` + `tools/ai-governance/self_discovery.py`（Ready Queue Resolver #2275 + Claim/Lease 仲裁 #2276）机械获取唯一 Package，先做 Claim 赢家确认，再建任务 worktree/branch。

**Explicit Task Mode 启动步骤**（每次任务按序启动）：

1. 读取 `AGENTS.md`；
2. 读取当前 GitHub Issue/PR，确认它是正式任务源。首选 GitHub connector/MCP；其因认证、传输或连接失败时，必须改用本环境**已认证**的 `gh api`，两条通道都失败才判定环境阻断。禁止索取 PAT/Token 或以聊天粘贴替代正式 GitHub 事实源；此 fallback 只换读写通道，不放宽 Owner Gate、权限、安全、Route、Atomic Gate 与 private-CI 约束；
3. 在 `.agents/registry.json` 中选择唯一 `task_routes[].id`；
4. 读取该 route 的必需 Rule、Skill、语义与机器事实源和 validation profile；
5. 只在触发条件满足时加载该 route 的 `conditional_rules`、`conditional_skills`；
6. 按触发条件加载 Registry 的 cross-cutting Rule；
7. 按需读取 `.agents/README.md`、`docs/README.md`、受影响组件入口和确需的 memory 主题；
8. 完成 Preflight 后才允许改仓库、配置、分支或外部执行状态。

**Self-discovery Mode Entry Gate**（进入真实自发现前的机械门禁，见 `tools/ai-governance/self_discovery.py`）：

1. 读取仓库 identity，确认 GitHub auth channel（connector/MCP，失败则已认证 `gh api`）；不得保存 Token；
2. `git fetch --prune` 并读取 **remote actual main**，不得使用 stale 本地 head；
3. 用 Ready Queue Resolver 从真实 GitHub open issues 快照求 eligible queue，依赖事实须显式（closed Issue / merged PR 满足，open/missing/inaccessible fail-closed），不得把 open/backlog/defined 当 ready；
4. 向当前 Ready Package 的 Issue 发布真实 `huayan_claim` v1 machine comment，随后从 GitHub **round-trip reread**，调用 round-trip verifier + arbitration 证明当前 Agent 是唯一 winner；
5. **winner 确认前禁止创建 task branch/worktree 或改仓库**；claim 未赢 / owner_gate=pending / 依赖未满足 / 无 eligible ready 时 **clean exit**，不自行把 backlog 标 ready；
6. 多个 eligible Package 时按 Resolver 的确定性顺序（P0>P1>P2>P3 → queue_order 升序 → Issue number 升序）选择第一个；
7. Explicit Task Mode 行为不回退；canonical result/claim 必须以 GitHub comment body 真实回写，禁止把本地 path/`@file` 字符串当结果。

若 Owner 的明确请求尚未形成 GitHub Issue，只允许 **intake-only**：创建或补全 Issue、记录 Gate 所需事实并返回 Issue 指针，不得改仓库、建实现分支或开始产品实现；**intake-only 不得误进入 Self-discovery 去做别的任务**。

无法唯一选择 route，或 route 所需资产缺失、互斥时，须停止并回写事实缺口，不得自行拼装执行流程。条件资产不因目录存在而默认加载。

## 4. Atomic Task Gate、Owner Gate 与 Preflight

任何仓库文件、配置、外部执行、分支或发布写操作前，须在 Issue/PR 记录 Preflight 字段：任务类型：、Route ID：、Atomic Task Gate、Owner Gate、当前分支、目标与验收标准、允许/禁止修改范围、必读语义事实源、机器事实源、Validation profile、必需 Rule/Skill、命中的条件 Rule/Skill、适用 cross-cutting Rule、停止条件、开放 PR/依赖冲突。

满足以下条件方可实现：

- 当前任务是可由一个 PR 完成的 Atomic Task；
- Owner Gate 为 `not-required` 或已有明确批准；
- 当前分支是授权的独立任务分支，非 `main`、release、stable 或受保护分支；
- 范围、非范围、验收标准和验证路径明确；
- 前置 PR 已合并，且无同范围开放 PR 冲突。

Epic/Parent/`needs-splitting`/blocked/事实缺失任务只规划、拆分或回写阻断，不得直接开发。完成 Preflight 后按该 Rule 推进到实现与自测闭环；命中停止条件/权限或环境阻断/重大歧义即暂停。

## 5. 全局红线

### 5.1 GitHub 与任务

- 聊天只承载 intake 指令与任务指针；任务/计划/验证/复核证据须回写 Issue/PR。
- 每项实现使用独立分支和 PR；禁止直接修改、推送或合并 `main`；禁止 force-push、自动清理工作区和未经确认的破坏性历史改写（见 `.agents/rules/security-rules.md`）。
- PR 不自动合并；由 PO Agent/Proxy 或 Owner 裁决。
- 合并后必须删除源分支；无法安全删除时建 branch-cleanup Atomic Task。
- Issue/PR/review/验证摘要/commit 以中文为主。
- **私有仓库 CI 状态冻结**：`skawu/huayan` 为 `private` 时，所有 Agent 禁止读取、查询、轮询、判断或汇报 CI/Actions/Checks 运行状态（含 run/job/step/log/artifact/check-run/commit status），不得以其作为 Validation、Review、Ready、Merge、完成或阻断依据，也不得借其它工具/Agent 绕过；仅允许静态审查 workflow 文件和执行本地验证。正式证据写 `CI status not inspected by private-repository policy`。仅确认 visibility=`public` 后恢复；private 期间下位 CI 检查指令无效。

Git 分支类型、PR 生命周期、审查与合并后处置见 `.agents/rules/git-review-rules.md`。

### 5.2 跨 Agent 协作

需要其他 AI、子 Agent、Plugin 或外部服务 Agent 协助时，必须在对方执行上下文中给出显式任务指令。Issue/PR 是正式任务和审计事实源，但“写入 Issue/PR”不等于已向特定 Agent 派发任务。显式指令必须含目标、输入、上下文、范围、红线、交付和验收；结果仍需回写。见 `.agents/rules/ai-collaboration.md`。

### 5.3 安全、权限与依赖

- 禁止提交 API 密钥、Token、证书、密码、生产配置、客户数据或现场专有拓扑。
- MCP、凭据、Webhook、外部 Skill/Plugin、网络权限、自托管 Runner 和自动执行策略须经 Owner Gate。
- 禁止删除日志、测试、断言或错误处理来掩盖失败；禁止引入 GPL-only 或 Commercial-only 依赖。
- 第三方依赖须经受控 wrapper、submodule、vendored source 或显式离线制品进入；不得默认联网下载。

### 5.4 架构边界

已生效的架构分层、Qt 边界、服务与目录职责见 `.agents/rules/huayan-project-rules.md`。不得在局部任务中自行改变架构边界或跨模块、跨服务契约，不得让核心领域层依赖 Qt。

### 5.5 Qt/QML、CMake 与构建

Qt/QML、CMake 与统一构建的操作步骤和工具链要求见 `.agents/rules/qt-cmake-qml-rules.md`。工具链缺失时输出诊断并失败；禁止静默切换 Qt、编译器、生成器或构建方法。

### 5.6 文档与共享记忆

正式文档治理的中央事实源、YAML、文控表、正文外壳、retired roots 等细节见 `.agents/rules/documentation-governance.md`。`.agents/memory/` 不得保存当前分支、进行中任务、单次验证或第二份产品/架构正文；此类事实分归 GitHub、机器事实和正式文档。

## 6. 验证与证据

- 使用 route 指定的 `validation_profile`，按改动范围补充最小充分验证。
- 保留命令、环境、退出码、结果、制品位置和已知限制。
- 失败须分类为本回归/既存缺陷/环境或基础设施问题并给证据，不得笼统归因为无关。
- 无法执行的验证标记 `NOT-RUN` 及原因；不得伪造通过。
- 未完成要求验证时，不得声明完成或 ready-for-merge。
- 正式证据位置是当前 GitHub Issue/PR；工具临时目录和 memory 不替代回写。

## 7. Definition of Done

任务只有全部满足以下条件才能声明完成：

- 变更严格属于 Atomic Task 范围；
- 验收标准逐项满足；
- route 最小充分验证已通过，或 NOT-RUN 明确且禁止虚假；
- 代码/Schema/CMake/测试/文档与共享摘要一致；
- PR 正文和评论含范围、非范围、变更文件、验证证据、风险和 Owner Gate 状态；
- 无未裁决 Owner Gate、开放评审阻断和依赖缺口；
- 合并决定由授权角色作出；合并后分支清理和 Issue 回写完成。

## 8. 详细资产入口

资产入口：`.agents/registry.json`、`.agents/README.md`、`.agents/rules/`、`.agents/skills/`、`.agents/templates/`、`.agents/memory/`；治理检查：`tools/ai-governance/`。其它目录不替代根契约、Registry、GitHub Issue/PR 或正式事实源。


工作收口是 Atomic Task 硬约束，见 `.agents/rules/autonomous-execution.md` A~D：收敛到单一可验证 Round（Max Rounds<=5），命中 DoD hard-stop 即停；范围漂移/越权须回写并停止。