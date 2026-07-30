# Huayan AI Agent 资产目录

> 状态：规范  
> 语言：中文主体  
> 维护人：Project Owner  
> 最后更新：2026-07-29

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
└── scripts/     兼容与同步脚本
```

- `rules/` 可以细化 `AGENTS.md`，不得与其冲突。
- `skills/` 不是任务事实源，不得绕过 GitHub Issue/PR。
- `commands/` 不得隐式更换技术栈、工具链或安全边界。
- `external/` 只保存评估和适配信息，不代表默认启用。
- `tools/docs/rules.json` 登记的已下线路径禁止恢复；历史内容由 Git/GitHub 追踪，不属于当前阅读链。

## 读取规则

Agent 只读取与当前任务直接相关的规则和 Skill，不批量加载无关上下文。发生冲突时优先级为：

1. 当前 Owner 决策；
2. 根 `AGENTS.md`；
3. `.agents/rules/`；
4. 当前 Atomic Task；
5. 具体 Skill 与工具适配说明。

## 现有 Skills

现有 Skills 继续保留并逐项治理。新增、更新、停用或删除 Skill 必须通过独立任务和评审，不得在普通业务 PR 中顺手修改。

## 文档治理

涉及正式文档时必须读取：

- `.agents/rules/documentation-governance.md`
- `docs/README.md`
- `tools/docs/README.md`
- 当前文档任务 Issue/PR
