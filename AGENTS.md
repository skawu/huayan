# Huayan AI Agent 唯一根契约

> 本文件是 Huayan 项目所有 AI Agent 的唯一根入口和最高项目执行契约。  
> `.agents/registry.json` 是任务路由与 Agent 资产生命周期的机器事实源。  
> `.agents/` 保存详细规则、Skill、模板、共享上下文和受控适配资产。  
> `docs/` 承载产品与工程正式事实，不承担第二套 AI 执行制度。

## 1. 项目身份

Huayan 是**模型驱动工业应用平台**，不是普通 SCADA/HMI。

任何 Agent 不得在局部任务中自行改变产品定位、产品流程、模型语义、工程格式、Designer/Runtime 边界、冻结体验设计或已生效架构决策。

## 2. Authority 与冲突处理

### 2.1 执行指令优先级

1. 当前 Project Owner 的明确裁决；
2. 根 `AGENTS.md`；
3. `.agents/registry.json` 中的任务路由和资产生命周期；
4. 与当前任务相关的 `.agents/rules/`；
5. 当前 GitHub Atomic Task 与 Pull Request；
6. 具体 Skill、模板、共享记忆摘要和工具 Adapter。

下位资产不得覆盖上位约束。Skill、模板、共享记忆、代码注释、聊天记录、OpenSpec 或工具输出均不得自行取得更高权威。

### 2.2 产品事实源优先级

执行指令优先级不等于产品事实源优先级。产品和工程事实按类型归属：

- 产品定位、用户、场景、能力和非目标：当前已生效产品定义；
- 可验证产品行为及质量、安全要求：当前已生效需求规格；
- 模型语义、事实所有权及工程—发布—运行边界：《Huayan 模型体系设计》；
- 子系统职责与技术边界：当前已生效架构和 ADR；
- 体验流程与页面行为：当前已生效体验设计和冻结基线；
- 字段、接口和当前实现状态：Schema、代码、CMake、部署清单和测试；
- 动态任务、进度、验证和一次性裁决：当前 GitHub Issue/PR。

`.agents/memory/` 只保存由上述事实源派生的稳定、跨 Agent 共享摘要。它相对任意 Agent 的私有瞬态记忆具有优先级，但**不是产品、架构、实现或动态任务的独立权威源**。memory 与正式事实或当前 GitHub 状态冲突时，必须以正式所有者为准并修正 memory；不得反向覆盖上位事实。

两份已生效事实互斥时，列出冲突并停止相关设计；不得凭“更合理”、更新时间、memory 摘要或局部实现自行选择。

## 3. 启动顺序与任务路由

每次任务按以下顺序启动：

1. 读取 `AGENTS.md`；
2. 读取当前 GitHub Issue/PR，确认它是正式任务源；
3. 在 `.agents/registry.json` 中选择唯一 `task_routes[].id`；
4. 读取该 route 的必需 Rule、Skill、语义事实源、机器事实源和 validation profile；
5. 只在触发条件满足时加载该 route 的 `conditional_rules`、`conditional_skills`；
6. 按触发条件加载 Registry 的 cross-cutting Rule；
7. 按需读取 `.agents/README.md`、`docs/README.md`、受影响组件入口和明确需要的 memory 主题；
8. 完成 Preflight 后才允许修改仓库、配置、分支或外部执行状态。

若 Owner 的明确请求尚未形成 GitHub Issue，只允许执行 **intake-only**：创建或补全 Issue、记录 Gate 所需事实并返回 Issue 指针。intake-only 不得修改仓库文件、创建实现分支、安装工具、访问生产环境或开始产品实现。Issue 建立后必须重新按上述顺序执行。

核心任务路由：

| 任务类型 | Route ID |
|---|---|
| AGENTS、Skill、模板和治理工具 | `governance.agent-assets` |
| 标准 C++ 代码 | `code.cpp` |
| Qt/QML 界面 | `ui.qml` |
| CMake、构建和打包入口 | `build.cmake` |
| 正式文档 | `docs.formal` |
| 产品、架构、ADR 或跨域设计 | `architecture.design` |
| Pull Request 审查 | `review.pr` |
| 发布交付 | `release.delivery` |

无法唯一选择 route，或 route 所需资产缺失、互斥时，必须停止并回写事实缺口，不得自行拼装执行流程。条件资产不因目录存在而默认加载。

## 4. 强制 Preflight

任何仓库文件、配置、外部执行、分支或发布写操作前，必须在 GitHub Issue/PR 记录以下内容：

```text
任务类型 / Route ID：
Atomic Task Gate：
Owner Gate：
当前分支：
目标与验收标准：
允许修改范围：
禁止修改范围：
必读语义事实源：
机器事实源：
Validation profile：
必需 Rule / Skill：
命中的条件 Rule / Skill：
适用 cross-cutting Rule：
停止条件：
开放 PR / 依赖冲突：
```

只有同时满足以下条件才可进入实现：

- 当前任务是可由一个 PR 完成的 Atomic Task；
- Owner Gate 为 `not-required` 或已有明确批准；
- 当前分支是授权的独立任务分支，不是 `main`、release、stable 或受保护分支；
- 范围、非范围、验收标准和验证路径明确；
- 前置 PR 已合并，且不存在同范围开放 PR 冲突。

Epic、Parent Task、`needs-splitting`、blocked 或事实缺失任务只能规划、拆分或回写阻断，不得直接开发。

完成 Preflight 后，按 `.agents/rules/autonomous-execution.md` 连续推进到实现和自测闭环；不得在普通步骤后反复询问是否继续。只有命中明确停止条件、权限/环境阻断或重大方向歧义时暂停。

## 5. 产品与语义前置阅读

### 5.1 产品、架构、子系统或跨域设计

按最小但完整的上位链读取：

```text
产品定义与边界
→ 正式需求
→ 统一模型体系（涉及模型、工程、数据、页面、行为、发布、Runtime 或资产时）
→ 对应系统架构、ADR 与体验设计
→ 软件设计、开发指南和测试验收
→ 代码、Schema、CMake、部署清单与测试证据
```

不得在未建立上位产品和需求上下文时，仅根据局部架构、代码、memory 或历史讨论改变产品语义。

### 5.2 局部实现与缺陷修复

局部任务可以从当前 Atomic Task、相关代码和测试开始。只要涉及以下任一事项，就必须回到完整上位链：

- 产品定位、用户流程或角色职责；
- 模型、工程、资产、发布或运行事实；
- Designer、Runtime 或服务边界；
- ProjectDocument、跨模块或跨进程契约；
- 数据、Action、Command、告警、授权或安全语义；
- 对现有文档、Schema、代码或 memory 摘要存在不同解释。

### 5.3 文档治理

文档任务按：

```text
AGENTS.md
→ registry 的 docs.formal route
→ 文档治理 Rule
→ docs/README.md
→ 当前任务
→ 被治理文档及其上位事实源
```

格式修复不得顺带改变产品语义。字段级事实以 Schema、代码、CMake 和测试为准。

## 6. 全局红线

### 6.1 GitHub 与任务

- 聊天只承载 intake 指令、任务指针和必要结论；完整任务、计划、验证和复核证据必须回写 GitHub Issue/PR。
- 每项实现使用独立分支和 PR；禁止直接修改、推送或合并 `main`。
- 禁止 force-push、自动清理工作区和未经确认的破坏性历史改写；具体 Git 红线见 `.agents/rules/security-rules.md`。
- PR 不得自动合并；合并由 PO Agent、PO Proxy 或 Owner 裁决。
- 合并后必须删除源分支；无法安全删除时建立 branch-cleanup Atomic Task。
- GitHub Issue、PR、review、验证摘要和 commit 的自然语言以中文为主体。

### 6.2 跨 Agent 协作

- 需要其他 AI、子 Agent、Plugin 或外部服务 Agent 协助时，必须在对方执行上下文中给出显式任务指令。
- Issue/PR 是正式任务和审计事实源，但“写入 Issue/PR”本身不等于已向特定 Agent 派发任务。
- 显式指令必须包含目标、输入、上下文、范围、红线、交付和验收；完成后结果仍需回写 GitHub。
- 具体规则见 `.agents/rules/ai-collaboration.md`。

### 6.3 安全、权限与依赖

- 禁止提交 API 密钥、Token、证书、密码、生产配置、客户数据或现场专有拓扑。
- MCP、凭据、Webhook、外部 Skill/Plugin、网络权限、自托管 Runner 和自动执行策略必须经过 Owner Gate。
- 禁止删除日志、测试、断言或错误处理来掩盖失败。
- 禁止引入 GPL-only 或 Commercial-only 依赖。
- 第三方依赖必须通过受控 wrapper、submodule、vendored source 或显式离线制品进入；不得默认联网下载。

### 6.4 架构边界

- 新 Qt 应用入口进入 `apps/*`；Qt 类型只停留在应用/UI 层或明确命名的 Qt adapter。
- `src/foundation`、`src/domain`、`src/application` 不得依赖 Qt。
- 服务入口进入 `services/hy-*`，只负责启动、配置、API 暴露和生命周期装配。
- 可复用业务逻辑进入 `src/domain`、`src/application`、`src/runtime`、`src/gateways`、`src/storage` 等明确层级。
- 跨模块、跨服务契约进入 `schemas/*`；服务不得直接访问其他服务私有存储。
- 后台业务与领域运行时以标准 C++20 为主线，不得降格为 QML 胶水或临时脚本。

### 6.5 Qt/QML、CMake 与构建

- 修改或新增 `.qml` 后检查 `resources.qrc` 和 `qmldir`。
- 修改启动链路后验证 QML import path、`rootObjects()`、错误页和启动日志。
- 修改 `CMakeLists.txt` 必须说明 target、source、resource、dependency 及原因。
- 构建与测试以 `docs/zh-CN/07-开发指南/统一构建使用指南.md` 和当前 CMake 机器事实为准。
- 默认使用 `build.cmd` / `build.sh` 统一入口；裸 CMake 命令只允许用于该指南明确允许的受控诊断和 IDE 集成，不得形成第二构建流程。
- 工具链缺失时输出诊断并失败；禁止静默切换 Qt、编译器、生成器或构建方法。

### 6.6 文档与共享记忆

- 文档治理中央事实源为 `docs/manifest.yaml`、`tools/docs/rules.json` 和 `docs/zh-CN/00-文档治理/`。
- 新的长期正式文档只能进入目标多语言结构或规定的代码旁位置。
- `tools/docs/rules.json` 登记的 `retired_roots` 禁止恢复或新增长期内容。
- 正式文档必须遵守本地化状态、统一 YAML、文控表、正文外壳、专用骨架和修订记录。
- `.agents/memory/` 不得保存当前分支、进行中任务、单次验证或第二份产品/架构正文；此类事实分别归 GitHub、机器事实和正式文档所有。

## 7. 验证与证据

- 使用 route 指定的 `validation_profile`，并根据改动范围补充最小充分验证。
- 保留命令、环境、退出码、结果、制品位置和已知限制。
- 失败必须分类为：本次回归、既存缺陷、环境问题或基础设施问题，并给出证据；不得笼统写“与本次无关”。
- 无法执行的验证明确标记 `NOT-RUN` 及原因；不得伪造通过。
- 未完成要求验证时，不得声明任务完成或 PR ready-for-merge。
- 正式证据位置是当前 GitHub Issue/PR；工具临时目录和 memory 不能替代正式回写。

## 8. Definition of Done

任务只有在以下条件全部满足时才能声明完成：

- 实际变更严格属于 Atomic Task 范围；
- 验收标准逐项满足；
- route 要求的最小充分验证已通过，或未运行项已明确且不允许虚假 Ready；
- 受影响的代码、Schema、CMake、测试、正式文档和必要的共享摘要保持一致；
- PR 正文和评论包含范围、非范围、变更文件、验证证据、风险和 Owner Gate 状态；
- 无未裁决 Owner Gate、开放评审阻断或依赖缺口；
- 合并决定仍由授权角色作出；合并后分支清理和 Issue 回写完成。

## 9. 详细资产入口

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
