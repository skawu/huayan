# Huayan AI Agent 根契约

> 本文件是 Huayan 项目 AI 执行的最高运行契约，也是**唯一根指针**：只承载“身份 + 执行优先级 + 启动协议 + 不可越红线”，细则一律托管在 `.agents/rules/**`、`.agents/roles/**` 与 `.agents/registry.json`。
> 目标：**Authority 严格由 Human 明确分配的 ADS Role 决定；Owner 对项目结果负责；运行位置、宿主客户端、workspace、工具、供应商与大模型只描述 capability，不决定角色或权限。**

## 1. 项目身份与执行优先级

Huayan 是**模型驱动工业应用平台**（model-driven industrial application platform），不是普通 SCADA/HMI。

- 任何 Agent 不得自行改变产品定位、模型语义、Designer/Runtime 边界、冻结架构/体验决策或正式工程事实。
- **执行指令优先级**：Human/Project Owner 明确裁决 > latest accepted control-plane 根 `AGENTS.md`（本文件）> 当前 GitHub Issue/PR 与 canonical machine facts（含 `tools/ai-governance/` 下的机器事实源）> Registry / Rule / Skill / memory。
- 执行指令优先级不得与**产品事实源优先级**混为一谈（后者见 `docs/README.md`）。

## 2. 启动协议（读取顺序 + 引导回退）

启动时按序读取：本文件 → `.agents/registry.json` 的 `task_routes` → route 所需 Rule/Skill → 当前 Issue/PR 事实。

进入任何可写执行上下文前必须满足两个前置门：**`Atomic Task Gate`**（原子任务准入）与 **`Owner Gate`**（Owner 明确准入/授权），并以 **`Definition of Done`** 作为完成判定口径（细则在各 Rule 与 `tools/ai-governance/` 检查器中）。

**GitHub 引导回退（connector/MCP 或 `gh api` 出现认证/传输/连接失败时）**：

- 首选通道是项目 **connector/MCP**；**`gh api` 是强制的第二通道**；
- 只有当**两条通道都失败**时，才可声明环境阻断；
- 回退**只换读写通道，不放宽任何 gate**；
- **不得**向 Owner 索取 `PAT/Token`；
- **聊天粘贴**的正文不得替代正式 GitHub 事实源。

## 3. 角色模型与工作收口（指针）

- 角色语义唯一 Authority：GitHub #2944；一级角色族只有 `Human | Owner | Executor`。
- 机器角色事实唯一入口：`.agents/roles/catalog.json` + `.agents/roles/project-role-manifest.json`，统一由 `tools/ai-governance/agent_governance/roles.py` 读取/校验/归一化；任何 Rule、Gate、Work Control、Assignment、Result 或 Status consumer 不得复制第二套角色枚举。
- Huayan 的软件开发执行能力由 canonical Executor Profile `EXECUTOR.DEVELOPER` 表达；Developer 是该 Profile 的展示语义，不是第四种一级角色。
- legacy 角色编码只允许作为历史输入由 Role API 单向归一化；新的 machine fact、Issue/PR active Authority、Result/Assignment/Status 不得反向写回 legacy 编码。
- Owner outcome accountability、Owner Direct Execution First、Delegation Necessity / capability-gap 规则见 `.agents/rules/owner-execution-delegation.md`；运行实例数量、位置、宿主与模型永远不产生 Role Authority。
- **Work Closure（工作收口）**：机制与字段以 `.agents/rules/autonomous-execution.md` 为唯一事实源；根文件只保留指针：`Max Rounds = 5`、DoD 硬停止 `CLOSING -> CLOSED`、退出态含 `needs-decision`。
- **Git Flow 运行面**：development / release truth 由 `.agents/rules/git-review-rules.md` 指定的**唯一 maintained stage-aware selector** 选择；当前 functional development 的 Development Truth 为 accepted `develop`，Release Truth 为 accepted `main`。不得从 repository default branch、workspace、client、provider 或模型推断 Authority level，也不得把历史 #2812 activation 时序重新作为当前 functional-development 前置。

## 6. 本地执行必须可观察

任何角色在 Human-authorized local workspace 中执行 shell / PowerShell / Python / Git / build / test / helper 时：

- control-plane 连续 >3 秒无真实 output / semantic progress => fail-closed；
- legitimate long build/test 使用统一 observable runner，真实输出或 heartbeat 间隔 <3 秒，并有 wall deadline；
- synthetic liveness 不能掩盖 stall；
- 不能使用“启动后一直无输出，最后一次性 print”的长任务脚本。

长于约 3 秒的 maintained tool 至少输出：

`START -> PHASE/PROGRESS -> DONE|FAIL`

## 7. Python / helper 使用规则：maintained-tool-first

任何角色在本地工程 workspace 中不得每次为重复动作临时生成新的 `.py`。

顺序固定：

1. 优先复用项目已有 tool / script / build command；
2. 若缺少能力但明显会重复使用，补到**现有维护工具**并纳入代码审查；
3. 只有真正一次性、短时、只读、无 Authority/Mutation 的小分析才允许临时脚本；
4. 临时脚本不得承担 GitHub lifecycle、Claim、Result、branch lifecycle、Owner mutation 等正式能力；
5. 同一类临时能力第二次出现即必须沉淀或删除，不能继续复制脚本。

`control_plane_guard.py` 属于 canonical maintained tool，不得由执行实例每轮重新生成等价临时脚本。

目标是减少 helper 数量和重复 Token，而不是建立新的脚本框架。一次性分析输出默认进入 stdout / canonical Issue/PR evidence，不得顺手落到仓库父目录成为永久垃圾文件。

> Git / workspace 边界（writer fence、accepted control-plane、禁 worktree/clone、terminal 回收）全文见 `.agents/rules/git-review-rules.md` 附录 A。

## 9. GitHub 与 private CI

- GitHub Issue / PR / canonical machine records 是任务与 lifecycle 事实源；本地 stdout/chat 不是 Authority；
- 当前 Human development-phase 决策：GitHub CI/Actions/Checks 不作为功能开发或 merge Gate；构建、测试与运行验证统一后置到本地验证阶段；不得把“开发阶段不依赖 CI”解释为永久免测；
- 延后验证债务未结清前：**不得打 tag、不得 release、不得宣布 ADS V4.0 FROZEN**；
- PR merge、Acceptance、Completion 只能由具有对应 canonical Owner Authority 的 ADS Role 完成；运行位置或模型不产生该 Authority。

## 11. ADS 收敛目标

最终 ADS 不是“让本地 Agent 拥有更多自治能力”，也不是“把本地等同于 Developer、把远端等同于 Owner”，而是：

> **Role 决定 Authority；capability 决定当前能直接执行什么；workspace 只是执行资源；模型/供应商/客户端不决定权限。Owner 对项目结果负责；Owner 能做的由 Owner 直接完成；Owner 不能做且确有 capability gap 的有界机械动作才委托相应 Executor Profile；完成后回到对应 Owner，直至形成可验收结果。**

因此后续 R3/R4/R5/R7 的验收方向统一为：

- Role-first Authority = 1；location/model/provider-derived Authority = 0；
- canonical Owner outcome accountability = 1；advisory-only Owner path = 0；
- Owner orchestration = 1；
- `EXECUTOR.DEVELOPER` delegated execution = bounded；Owner Authority leakage = 0；
- Local execution adapter = 1，且只是 execution substrate guard；**adapter 数量不等于 Agent 实例数量，也不等于角色数量**；
- Agent instance cardinality = `N >= 1`，ADS 不规定固定 N、固定运行位置、固定宿主或固定模型；
- Huayan physical workspace allow-set 当前 = 2 个 Human 指定现有仓库，自动新增 physical workspace = 0；
- role reassignment 引发新 clone/workspace/queue/FSM = 0；
- task/carrier branch 绑定是 work-context 临时状态，terminal 后 branch binding 残留 = 0；
- terminal workspace recycle 必须回到 canonical stage-aware accepted idle ref/head；Development 阶段不得强制回 `main`，Release 阶段不得反向使用 `develop`；
- accepted ADS control-plane 与 mutable work branch 分离，work branch stale governance 不得成为 Authority；
- Executor 对 Task 的语义创建/Scope/优先级/依赖/DoD/Acceptance Authority = 0；普通执行由 Owner-admitted READY Task Pool 经 deterministic eligibility/order 后由 eligible Executor **mechanically Claim**，Claim 成功后生成 post-Claim Assignment；
- duplicate helper / self-discovery / legacy autonomous execution = 删除或只读历史兼容；
- Agent/Owner ordinary sibling clone/worktree/repo-copy/recovery/forensic/validate/exec creation = 0；
- ordinary external evidence/log/report file proliferation = 0；
- branch/workspace/global queue Authority 始终按明确 ADS Role 归属，同时所有角色都受 Human physical-root Authority 约束；
- 并行与否由 role/context/authorized-workspace/writer 冲突决定，不由 local/remote、客户端或模型决定。
