# Huayan AI Agent 唯一根契约

> 本文件是 Huayan 项目所有 AI Agent 的唯一根入口与最高执行契约。

## 1. 项目身份

Huayan 是**模型驱动工业应用平台**，非普通 SCADA/HMI。

任何 Agent 不得在局部任务中自行改变产品定位、流程、模型语义、工程格式、Designer/Runtime 边界、冻结体验设计或已生效架构决策；项目分层、架构目录与事实读取边界见 `.agents/rules/huayan-project-rules.md`。

执行指令优先级（高→低）：Project Owner 明确裁决；根 `AGENTS.md`；`.agents/registry.json` 任务路由与资产生命周期；相关 `.agents/rules/`；当前 GitHub Atomic Task 与 PR；具体 Skill、模板、共享记忆摘要与工具 Adapter。下位资产不得覆盖上位约束。

执行指令优先级不等于产品事实源优先级。产品/工程事实按类型归属正式所有者：产品定义、需求规格、模型体系设计、架构与 ADR、体验设计与冻结基线、Schema/代码/CMake/部署/测试、当前 GitHub Issue/PR。`.agents/memory/` 仅存上述派生的稳定跨 Agent 摘要，非独立权威源；与正式事实或当前 GitHub 冲突时以上位为准并修正 memory；两份已生效事实互斥则列冲突并停设计。

## 3. Registry 驱动的启动协议

启动分**两种模式**，Registry 资产加载顺序共用：

- **Explicit Task Mode**：仅当前请求显式含 Issue/PR；本地 branch/history/machine-state/旧 Claim/PR **零任务权威**；
- **Self-discovery Mode**：generic `执行当前 Ready 工作` / `作为项目高级开发工程师，执行当前工作` 无 Issue/PR 时，启动一个 **Developer work session**。该 session 由若干次 bounded production self-discovery pass 组成：每次 pass 只消费当时的 canonical snapshot；选中并完成一个 Package、发布 canonical Result 并释放 occupancy 后，**必须在同一用户 trigger / 同一 Agent session 内立即重新进入下一次 bounded pass**。只要当前 snapshot 仍存在可 Claim 工作，就不得因为“刚完成一个任务”向用户返回最终答复；只有当前 snapshot 确实无可 Claim 工作时才返回 `WAIT/queue_empty`，或遇到真实 session-global fail-closed gate 才停止。禁止 sleep/poll、后台轮询、定时重试或等待未来 Ready 状态；CLOSED Issue 的 stale `ready/active` 永不恢复。

**启动步骤**（按序）：

1. 读取 `AGENTS.md`；
2. 读取当前 GitHub Issue/PR 确认正式任务源：首选 connector/MCP；失败改本环境**已认证** `gh api`，两条通道都失败才判环境阻断；禁索取 PAT/Token 或以聊天粘贴替代正式事实源；fallback 只换读写通道，不放宽 Owner Gate、权限、安全、Route、Atomic Gate 与 private-CI 约束；
3. 在 `.agents/registry.json` 选唯一 `task_routes[].id`；
4. 读取该 route 必需 Rule/Skill/语义与机器事实源及 validation profile；仅触发条件满足时加载 `conditional_rules`/`conditional_skills` 与 cross-cutting Rule；
5. 按需读 `.agents/README.md`、`docs/README.md`、受影响组件入口与 memory 主题；
6. 完成 Preflight 后才改仓库、配置、分支或外部执行状态。

若 Owner 请求尚未形成 GitHub Issue，只允许 **intake-only**：建/补 Issue、记 Gate 事实并返回 Issue 指针，不改仓库、不建实现分支、不进产品实现，亦不得误入 Self-discovery 做别任务。

无法唯一选 route 或资产缺失/互斥时，停止并回写事实缺口，不得自行拼装执行流程；条件资产不因目录存在默认加载。

## 4. Atomic Task Gate、Owner Gate 与 Preflight

任何仓库文件、配置、外部执行、分支或发布写操作前，须在 Issue/PR 记 Preflight：任务类型、Route ID、Atomic Task Gate、Owner Gate、当前分支、目标与验收标准、允许/禁止修改范围、必读语义与机器事实源、Validation profile、必需 Rule/Skill、命中条件 Rule/Skill、cross-cutting Rule、停止条件、开放 PR/依赖冲突。

满足以下条件方可实现：

- 当前任务是可由一个 PR 完成的 Atomic Task；
- Owner Gate 为 `not-required` 或已有明确批准；
- 当前分支是授权独立任务分支，非 `main`、release、stable 或受保护分支；
- 范围、非范围、验收标准与验证路径明确；
- 前置 PR 已合并，且无同范围开放 PR 冲突。

Epic/Parent/`needs-splitting`/blocked/事实缺失任务只规划、拆分或回写阻断，不得直接开发；完成 Preflight 后按 Rule 推进实现与自测闭环，命中停止条件/权限/环境阻断/重大歧义即暂停。

写动作前须经 Runtime Gate 得 ALLOW receipt；BLOCK 即停，见 autonomous-execution.md §E。

## 5. 全局红线

### 5.1 GitHub 与任务

- 聊天只承载 intake 指令与任务指针；任务/计划/验证/复核证据须回写 Issue/PR。
- 每项实现用独立分支和 PR；禁直接改/推/合并 `main`；禁 force-push、自动清理工作区与未确认破坏性历史改写（见 `.agents/rules/security-rules.md`）。
- PR 不自动合并；由 PO Agent/Proxy 或 Owner 裁决。
- 合并后必须删源分支；无法安全删除时建 branch-cleanup Atomic Task。
- Issue/PR/review/验证摘要/commit 以中文为主。
- **私有仓库 CI 状态冻结**：`skawu/huayan` 为 `private` 时，所有 Agent 禁读取/查询/轮询/判断/汇报 CI/Actions/Checks 运行状态及其 artifact/check-run/commit status，不得作 Validation/Review/Ready/Merge/完成/阻断依据，亦不得借其它工具/Agent 绕过；仅允许静态审查 workflow 与本地验证。正式证据写 `CI status not inspected by private-repository policy`；确认 visibility=`public` 后恢复。

- **Owner Pending Intake 强制入口（#2638）**：任何 Owner generic trigger（`作为 HR-01~HR-05 负责人，执行当前工作` 或等价入口）在产生 outbound 动作（planning / 新 Ready / dispatch / merge / 新任务）前，必须先经同源机器入口（`tools/ai-governance/owner_v2.py --role <HR-0x>`）完成 canonical Pending Intake；顺序固定为 `Pending Intake -> Review/Decision/Recovery/Disposition -> pending_intake_after=0 -> outbound work`。
- **禁止截断推断与重复派发（#2638）**：不得因 Issue 评论过长或工具展示截断推断“Agent 未执行/无回执”；须以 `source dispatch/comment id + current dispatch/result` 锚定查找 Developer receipt 与 Result v2。本角色仍有 blocking Pending Intake 时，禁止对同一 dispatch/action 重复派发。
- **mechanical stop 必须形成 canonical Result v2（#2638）**：Developer 因 Claim/continuation/control-plane 机械失败（如 `B-CLAIM-ORCHESTRATION`）停止时，必须在返回前发布 exactly-one current-dispatch Result v2（`failed-mechanical`，pre-PR 不带 PR/head 身份）；只输出自由文本“需要裁决”即停止视为违规。
- **Owner Authority 与 Claim 恢复不变（#2638）**：action Authority 只取 Issue 静态 Primary/Acceptance/Execution ownership，不得从 `agent_id`/`executor_profile` 推导；Claim 冲突恢复沿用既有 Owner FSM，**不改** `earliest active Claim wins` 仲裁语义，不新增第二 Claim DB/queue/scheduler；Claim/Result/Disposition 记录均为 append-only 审计事实，禁止编辑/删除。

Git 分支类型、PR 生命周期、审查与合并后处置见 `.agents/rules/git-review-rules.md`。

### 5.2 跨 Agent 协作

本地 Developer Agent 是同质 Worker。普通开发执行只接收 generic trigger（例如 `作为项目高级开发工程师，执行当前工作`），随后从唯一 Global Ready Queue 自发现、CAS Claim、执行、Result、release，再立即重新自发现；**单个 generic trigger 是一个持续到当前队列无可 Claim 工作的 Developer work session，不是一条“只做一个 Issue”的 task command**。在 canonical Result 已发布且 occupancy 已释放后，如果当前 snapshot 还有可 Claim 工作，Agent **禁止结束本次用户请求或等待用户再次发送“执行当前工作”**。同时禁止通过聊天给某个本地 Agent 复制 task-specific Issue/命令、固定产品/治理 lane 或建立第二派单通道。任务目标、依赖、优先级、Gate、Acceptance 由 GitHub Issue/PR / canonical machine records 承载。

确有外部服务 Agent、Plugin 或当前 Owner 工具无法覆盖的 bounded capability gap 时，协作仍须绑定正式 GitHub 事实与明确范围/红线/验收；不得因此复制第二 Ready Queue / Claim DB / Result Store / Owner FSM。见 `.agents/rules/ai-collaboration.md`。

- **Owner Direct Execution First / Delegation Necessity（#2568）**：HR-01~HR-05 不是只负责派单。Owner Authority 内的决策、设计、规划、Review、验收，以及当前 Owner 工具已经能够直接完成的 GitHub/管理动作，必须由 Owner 自己执行；HR-DEV-01 仅承担有明确本地/工具 capability gap 的有界 mechanical implementation。任何 Developer Ready/dispatch 前必须读取 `.agents/rules/owner-execution-delegation.md` 并取得 `python tools/ai-governance/check_owner_delegation_gate.py ...` 的 `ALLOW [ODG0]` receipt；`work_nature=authority`、`owner_capability=available`、无 evidence 或非 canonical delegation reason 一律 BLOCK。委托 mechanical execution 不转移 Authority，也不得把混合 Authority+implementation 包整体下放给 Developer。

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
- 正式证据在 GitHub Issue/PR；工具临时目录与 memory 不替代回写。

## 7. Definition of Done

任务只有全部满足以下条件才能声明完成：

- 变更严格属 Atomic Task 范围；
- 验收标准逐项满足；
- route 最小充分验证已通过，或 NOT-RUN 明确且禁虚假；
- 代码/Schema/CMake/测试/文档与共享摘要一致；
- PR 正文与评论含范围、非范围、变更文件、验证证据、风险与 Owner Gate 状态；
- 无未裁决 Owner Gate、开放评审阻断与依赖缺口；
- 合并决定由授权角色作出；合并后分支清理与 Issue 回写完成。

## 8. 详细资产入口

资产入口：`.agents/registry.json`、`.agents/README.md`、`.agents/rules/`、`.agents/skills/`、`.agents/templates/`、`.agents/memory/`；治理检查：`tools/ai-governance/`。其它目录不替代根契约、Registry、GitHub Issue/PR 或正式事实源。

### Developer Final Response Gate

一次 generic Developer trigger 内，每个 Package 发布 canonical Result 并释放 occupancy 后，Agent **MUST** 立即基于已经发生变化的 canonical facts 启动下一次 bounded resolver pass；若新 pass 选出另一个 eligible Package，必须在**同一用户 trigger / 同一 Agent session**继续 Claim → Execute → Result，不得先向用户返回“本次任务已完成”。这个循环持续到以下任一结束条件：

1. 当前 canonical snapshot 确实没有可 Claim 工作（包括全部候选均 foreign-occupied / dependency-wait / task-local blocked）→ 返回 `WAIT/queue_empty`；
2. 出现真实 session-global transport/Authority/safety fail-closed gate → 返回明确 block；
3. Human Owner 明确中止本次 work session。

**只有上述结束条件成立，才允许本地 Developer 向用户发送最终答复。** “刚完成一个 Issue / 已发布一个 Result / 已创建一个 PR”本身不是 work-session terminal condition。

这里的重复 bounded pass 只发生在**前一个任务已经产生 canonical state change**之后，不是 polling：禁止 `Start-Sleep`/`sleep`、后台轮询、日志轮询、固定延迟重试、驻留等待未来 Ready，或在当前无可 Claim 工作时继续循环。未来发生的新 Ready/Owner transition 仍由下一次合法 generic trigger处理。Closure/Convergence（Max Rounds<=5）见 `.agents/rules/autonomous-execution.md` A~F。