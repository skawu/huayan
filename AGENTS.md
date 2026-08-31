# Huayan AI Agent 唯一根契约

> 本文件是 Huayan 项目所有 AI Agent 的唯一根入口与最高执行契约。

## 1. 项目身份

Huayan 是**模型驱动工业应用平台**，非普通 SCADA/HMI。

任何 Agent 不得在局部任务中自行改变产品定位、流程、模型语义、工程格式、Designer/Runtime 边界、冻结体验设计或已生效架构决策；项目分层、架构目录与事实读取边界见 `.agents/rules/huayan-project-rules.md`。

执行指令优先级（高→低）：Project Owner 明确裁决；根 `AGENTS.md`；`.agents/registry.json` 任务路由与资产生命周期；相关 `.agents/rules/`；当前 GitHub Atomic Task 与 PR；具体 Skill、模板、共享记忆摘要与工具 Adapter。下位资产不得覆盖上位约束。

执行指令优先级不等于产品事实源优先级。产品/工程事实按类型归属正式所有者：产品定义、需求规格、模型体系设计、架构与 ADR、体验设计与冻结基线、Schema/代码/CMake/部署/测试、当前 GitHub Issue/PR。`.agents/memory/` 仅存上述派生的稳定跨 Agent 摘要，非独立权威源；与正式事实或当前 GitHub 冲突时以上位为准并修正 memory；两份已生效事实互斥则列冲突并停设计。

## 3. Registry 驱动的启动协议

启动分**两种模式**，Registry 资产加载顺序共用；两种 writable 模式都必须从实际 remote `main` 进入 Native-v2，不得由本地历史状态决定任务：

- **Explicit Task Mode**：当前请求显式含 Issue/PR；只允许消费该 OPEN Issue 的 `huayan-work-control:v2` 与 live GitHub/Git 事实；本地 branch/history、`machine-state/v1`、Claim-v1、legacy execution block **零普通执行权威**；
- **Self-discovery Mode**：generic `执行当前 Ready 工作` 无 Issue/PR 时，**先运行** `tools/ai-governance/self_discovery.py`，由 remote-main Native-v2 直接扫描 OPEN Issues 的 exactly-one `huayan-work-control:v2`；CLOSED Issue、legacy-only task、stale Claim/Result 永不恢复成可执行任务。

**启动步骤**（按序）：

1. 读取 `AGENTS.md`；
2. 读取当前 GitHub Issue/PR 确认正式任务源：首选 connector/MCP；失败改本环境**已认证** `gh api`，两条通道都失败才判环境阻断；禁索取 PAT/Token 或以聊天粘贴替代正式事实源；fallback 只换读写通道，不放宽 Owner Gate、权限、安全、Route、Atomic Gate 与 private-CI 约束；
3. 在 `.agents/registry.json` 选唯一 `task_routes[].id`；
4. 读取该 route 必需 Rule/Skill/语义与机器事实源及 validation profile；仅触发条件满足时加载 `conditional_rules`/`conditional_skills` 与 cross-cutting Rule；
5. 按需读 `.agents/README.md`、`docs/README.md`、受影响组件入口与 memory 主题；
6. 完成 Preflight、Structural Admission 与 Native-v2 pre/post Claim resolver 后，只有 `EXECUTE` 才可进入隔离 workspace/branch 与后续实现写操作。

若 Owner 请求尚未形成 GitHub Issue，只允许 **intake-only**：建/补 Issue、记 Gate 事实并返回 Issue 指针，不改仓库、不建实现分支、不进产品实现，亦不得误入 Self-discovery 做别任务。

无法唯一选 route 或资产缺失/互斥时，停止并回写事实缺口，不得自行拼装执行流程；条件资产不因目录存在默认加载。

### 3.1 V3 角色触发、全局 Developer 池与单任务占用

规范触发形式唯一为 `作为{角色}，执行当前工作`（HR-01..HR-05、HR-DEV-01，Registry `native_v2_role_triggers`）；HR-00 非自治角色。历史 generic 短语仅为机器标记 deprecated 的别名，只能归一化到同一路径，**不得形成第二队列/Authority**。

**只有一个规范工作事实池**；角色队列只是其派生只读视图。Developer 池**全局**排序（`P0>..>P3 -> queue_order -> Issue`），角色来源不得分区；一个 Developer 实例至多一个活动执行上下文（由 live GitHub 事实推导占用，禁止用本地状态）；Developer 任务须静态声明 `Developer Closure: Result v2 / waiting-review`。

完整规范与判据见 `.agents/rules/autonomous-execution.md` §J。Agent 临时工作区仅为 `<repo>/temp/`（可持久、git-ignored、`authority=false`、可弃；禁止 tracked/staged/committed/PR-diff/发布制品路径；pre-commit/pre-push/pre-Result 必过安全门 `temp_workspace_guard.py`）；验证按风险比例分层（`focused -> impacted-profile` 默认，全量仅经显式 trigger），长时验证必须流式可观测（心跳 ≤30s、禁 ETA）。

## 4. Atomic Task Gate、Owner Gate 与 Preflight

任何仓库文件、配置、外部执行、分支或发布写操作前，须在 Issue/PR 记 Preflight：任务类型、Route ID、Atomic Task Gate、Owner Gate、当前分支、目标与验收标准、允许/禁止修改范围、必读语义与机器事实源、Validation profile、必需 Rule/Skill、命中条件 Rule/Skill、cross-cutting Rule、停止条件、开放 PR/依赖冲突。

满足以下条件方可实现：

- 当前任务是可由一个 PR 完成的 Atomic Task；
- Owner Gate 为 `not-required` 或已有明确批准；
- 当前分支是授权独立任务分支，非 `main`、release、stable 或受保护分支；
- 范围、非范围、验收标准与验证路径明确；
- 前置 PR 已合并，且无同范围开放 PR 冲突。

Epic/Parent/`needs-splitting`/blocked/事实缺失任务只规划、拆分或回写阻断，不得直接开发；完成 Preflight 后按 Rule 推进实现与自测闭环，命中停止条件/权限/环境阻断/重大歧义即暂停。

写动作前须同时满足 Native-v2 当前 generation 的 Claim winner、post-Claim resolver `EXECUTE` 与 workspace/branch Gate；任一 `BLOCK/WAIT/SKIP` 都不得进行实现 mutation，见 `autonomous-execution.md`。

## 5. 全局红线

### 5.1 GitHub 与任务

- 聊天只承载 intake 指令与任务指针；任务/计划/验证/复核证据须回写 Issue/PR。
- 每项实现用独立分支和 PR；禁直接改/推/合并 `main`；禁 force-push、自动清理工作区与未确认破坏性历史改写（见 `.agents/rules/security-rules.md`）。
- PR 不自动合并；由 PO Agent/Proxy 或 Owner 裁决。
- 合并后必须删源分支；无法安全删除时建 branch-cleanup Atomic Task。
- Issue/PR/review/验证摘要/commit 以中文为主。
- **私有仓库 CI 状态冻结**：`skawu/huayan` 为 `private` 时，所有 Agent 禁读取/查询/轮询/判断/汇报 CI/Actions/Checks 运行状态及其 artifact/check-run/commit status，不得作 Validation/Review/Ready/Merge/完成/阻断依据，亦不得借其它工具/Agent 绕过；仅允许静态审查 workflow 与本地验证。正式证据写 `CI status not inspected by private-repository policy`；确认 visibility=`public` 后恢复。

Git 分支类型、PR 生命周期、审查与合并后处置见 `.agents/rules/git-review-rules.md`。

### 5.2 跨 Agent 协作

需其他 AI、子 Agent、Plugin 或外部服务 Agent 协助时，须在对方执行上下文中给显式任务指令。Issue/PR 是正式任务与审计事实源，但“写入 Issue/PR”不等于已派发任务；显式指令须含目标、输入、上下文、范围、红线、交付与验收，结果仍回写。见 `.agents/rules/ai-collaboration.md`。

### 5.3 安全、权限与依赖

- 禁止提交 API 密钥、Token、证书、密码、生产配置、客户数据或现场专有拓扑。
- MCP、凭据、Webhook、外部 Skill/Plugin、网络权限、自托管 Runner 与自动执行策略须经 Owner Gate。
- 禁止删日志/测试/断言/错误处理掩盖失败；禁止引入 GPL-only 或 Commercial-only 依赖。
- 第三方依赖须受控 wrapper、submodule、vendored source 或离线制品进入；不得默认联网下载。

### 5.4 架构边界

架构分层、Qt 边界、服务与目录职责见 `.agents/rules/huayan-project-rules.md`；不得自行改架构边界或跨模块/跨服务契约，核心领域层不得依赖 Qt。

### 5.5 Qt/QML、CMake 与构建

Qt/QML、CMake 与统一构建工具链要求见 `.agents/rules/qt-cmake-qml-rules.md`；工具链缺失即诊断失败，禁静默切换 Qt、编译器、生成器或构建方法。

### 5.6 文档与共享记忆

文档治理中央事实源、YAML、文控表、retired roots 见 `.agents/rules/documentation-governance.md`；`.agents/memory/` 不得存当前分支、进行中任务、单次验证或第二份产品/架构正文，事实分归 GitHub、机器事实与正式文档。

## 6. 验证与证据

- 用 route 指定 `validation_profile`，按改动补最小充分验证。
- 保留命令、环境、退出码、结果、制品位置与已知限制。
- 失败须分类为本回归/既存缺陷/环境或基础设施问题并给证据，不得笼统归因。
- 无法执行的验证标 `NOT-RUN` 及原因；不得伪造通过。
- 未完成要求验证时，不得声明完成或 ready-for-merge。
- Developer 完成实现必须发布 immutable、dispatch-bound 的 Result v2 并绑定当前 PR / exact 40-hex head / validation evidence；Draft PR 或自由文本回执不能替代 Result v2。
- 正式证据在 GitHub Issue/PR；工具临时目录与 memory 不替代回写。

## 7. Definition of Done

任务只有全部满足以下条件才能声明完成：

- 变更严格属 Atomic Task 范围；
- 验收标准逐项满足；
- route 最小充分验证已通过，或 NOT-RUN 明确且禁虚假；
- 代码/Schema/CMake/测试/文档与共享摘要一致；
- PR 正文与评论含范围、非范围、变更文件、验证证据、风险与 Owner Gate 状态；
- 无未裁决 Owner Gate、开放评审阻断与依赖缺口；
- 合并决定由授权角色作出；合并后由 Owner 将同一 Work Control 置 `completed`、exact read-back，再完成 Issue/branch/worktree 收口。

## 8. 详细资产入口

资产入口：`.agents/registry.json`、`.agents/README.md`、`.agents/rules/`、`.agents/skills/`、`.agents/templates/`、`.agents/memory/`；治理检查：`tools/ai-governance/`。其它目录不替代根契约、Registry、GitHub Issue/PR 或正式事实源。

Self-discovery/Explicit execution 都只消费 Native-v2。每个 Package 到 Result v2 `waiting-review` 后由 Owner Control Loop exact-head Review：PASS→merge/completed/close；FAIL→同一 Work Control correction generation；48h 首次超时→同一 Control reclaim，第二次超时→task-health-review/block。Queue empty 时 clean-exit，**不得回退 v1、不得消费 Owner admission actuator**。Closure/Convergence 见 `.agents/rules/autonomous-execution.md`。