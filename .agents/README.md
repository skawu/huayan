# Huayan AI Agent 资产目录

> 状态：规范  
> 语言：中文主体  
> 维护人：Project Owner  
> 最后更新：2026-08-03

`.agents/` 是 Huayan 唯一的 AI Agent 规则与执行资产目录，根 `AGENTS.md` 是唯一入口。

## 目录职责

```text
.agents/
├── README.md
├── rules/       长期项目规则
├── skills/      可复用执行技能
├── commands/    命令模板
├── templates/   Issue、PR、计划和验证模板
├── examples/    使用示例
├── external/    外部 Skill/Plugin 评估记录
├── memory/      跨 Agent 共享、纳入版本治理的长期记忆层
└── scripts/     兼容与同步脚本
```

- `rules/` 可以细化 `AGENTS.md`，不得与其冲突。现有规则：`autonomous-execution.md`（自主执行节奏）、`security-rules.md`（安全 / Git / 测试红线）、`documentation-governance.md`（文档治理）、`ai-collaboration.md`（跨 AI 协作红线）。
- `skills/` 不是任务事实源，不得绕过 GitHub Issue/PR。
- `commands/` 不得隐式更换技术栈、工具链或安全边界。
- `external/` 只保存评估和适配信息，不代表默认启用。
- `memory/` 是项目级事实的**权威副本**，跨 Agent 共享且纳入 Git 版本治理；其治理规范见 `.agents/memory/README.md`。与任意 Coding Agent 的私有瞬态记忆（不版本化、不在本仓库）不同：本目录只承载整合后的精炼持久事实，禁止堆积每日日志，禁止同事实多处复制（Single Source of Truth，见 `.agents/memory/index.md`）。本目录刻意不绑定任何特定 Coding Agent。
- `tools/docs/rules.json` 登记的已下线路径禁止恢复；历史内容由 Git/GitHub 追踪，不属于当前阅读链。

## 读取规则

Agent 只读取与当前任务直接相关的规则和 Skill，不批量加载无关上下文。发生**执行指令冲突**时优先级为：

1. 当前 Owner 决策；
2. 根 `AGENTS.md`；
3. `.agents/rules/`；
4. 当前 Atomic Task；
5. 具体 Skill 与工具适配说明。

## 产品事实源读取规则

执行指令优先级不等于产品事实源优先级。Atomic Task、Skill、代码注释和历史讨论不得覆盖已生效的上位产品事实，除非当前 Owner 决策明确批准变更并同步修订正式基线。

涉及产品、架构、子系统或跨域设计时，Agent 按以下语义链建立最小必要上下文：

```text
产品定义与边界
→ 正式需求
→ 统一模型体系（任务涉及模型、工程、数据、页面、行为、发布、Runtime 或资产时）
→ 对应系统架构与体验设计
→ 软件设计与开发指南
→ 代码、Schema、CMake、部署清单与测试证据
```

不同事实类型按其正式所有者判断：

- 产品定位、用户、场景、能力与非目标：产品定义；
- 可验证产品行为和质量、安全要求：需求规格；
- 模型语义、事实所有权和工程—发布—运行边界：《Huayan 模型体系设计》；
- 子系统职责与技术边界：已生效架构和 ADR；
- 字段、接口和当前实现状态：Schema、代码、构建、部署及测试证据；
- 动态任务、进度和一次性验证：当前 Issue/PR。

遇到两份已生效文档互斥时，必须列出冲突并停止相关设计，不得根据“更合理”或“更新日期更近”自行选择。局部修复不涉及产品语义时，继续遵循按需读取原则，不要求全量加载文档。

## 现有 Skills

现有 Skills 继续保留并逐项治理。新增、更新、停用或删除 Skill 必须通过独立任务和评审，不得在普通业务 PR 中顺手修改。

## 文档治理

涉及正式文档时必须读取：

- `.agents/rules/documentation-governance.md`
- `docs/README.md`
- `tools/docs/README.md`
- 当前文档任务 Issue/PR