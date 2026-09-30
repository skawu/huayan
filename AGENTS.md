# Huayan AI Agent 根契约（项目入口）

> 本文件是 Huayan 的**项目级入口**，只承载"项目身份 + 项目红线 + 项目事实指针 + 通道回退"。
> **通用 ADS 治理（Role/Authority、Execution Contract/Result-Evidence、Atomic Task/Owner Gate/Work Closure、lifecycle/claim/acceptance、executor/bootstrap/broker、通用 checker/conformance、adapters/templates/rules）已由 `skawu/HyAgent` 统一拥有**，不在本仓库维护，也不再由本仓库复制实现。

## 1. 项目身份与不可越红线

Huayan 是**模型驱动工业应用平台**（model-driven industrial application platform），不是普通 SCADA/HMI。

- 任何 Agent 不得自行改变产品定位、模型语义、Designer/Runtime 边界、冻结架构/体验决策或正式工程事实。
- 产品事实源优先级见 `docs/README.md`；执行指令优先级见下。

**执行指令优先级**：Human/Project Owner 明确裁决 > 本文件 > 当前 GitHub Issue/PR 与 canonical machine facts（含 `tools/project-gates/` 下的机器事实源）> `.agents/**`（项目画像）> 私有 transient memory。

## 2. 项目画像（项目事实的唯一入口）

- 机器可读画像：`.agents/project-profile.json`（产品身份、Qt/CMake/CTest 构建事实、运行面、项目约束、保留资产、构建图依赖）。
- 项目资产目录：`.agents/registry.json`（仅声明项目级 rules / skills / memory）、`.agents/rules/**`、`.agents/skills/**`、`.agents/memory/**`。
- 项目闸门（被 CTest/CI 调用，构建链不得执行）：`tools/project-gates/**`。

## 3. 通用 ADS 的消费方式

| 领域 | 归属 |
|---|---|
| Role / Authority 通用框架 | `skawu/HyAgent` |
| Execution Contract / Result-Evidence | `skawu/HyAgent` |
| Atomic Task / Owner Gate / Work Closure 通用机制 | `skawu/HyAgent` |
| lifecycle / claim / acceptance 通用机制 | `skawu/HyAgent` |
| executor / bootstrap / broker 通用机制 | `skawu/HyAgent` |
| 通用 ADS checker / conformance / adapters / templates / rules / examples | `skawu/HyAgent` |
| 产品定位、Qt/CMake/构建/运行事实、Huayan 仓库与分支规则、项目级 skill/command/knowledge | Huayan（本仓库） |

迁移授权：`skawu/HyAgent#116`（通用 ADS 归属）· `skawu/huayan#2960`（退役落实）。

## 4. Huayan 项目约束

- **私有仓库 CI 策略**：不读取/查询/轮询 CI/Actions/Checks 状态，也不以其作为验收证据；正式证据写 `CI status not inspected by private-repository policy.`。
- **物理 workspace allow-set**：当前 = 2 个 Human 指定现有仓库；自动新增 physical workspace = 0。
- **构建链边界**：根 `build.cmd`、CTest 与发布流程不得依赖 Python 或执行治理侧资产（`tools/project-gates/**` 中的既有例外已登记于 `cmake/scripts/HuayanGateInventory.cmake`）。
- **maintained-tool-first**：重复动作优先复用项目既有 tool/script/build command，不新造重复脚本。

## 5. 通道回退（GitHub 引导）

首选通道是项目 connector/MCP；`gh api` 是强制的第二通道；只有两条通道都失败才可声明环境阻断。回退只换读写通道，不放宽任何 gate；不得向 Owner 索取 `PAT/Token`；聊天粘贴正文不得替代正式 GitHub 事实源。
