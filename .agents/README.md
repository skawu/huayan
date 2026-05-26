# Huayan AI Agent 资产目录

> 状态：canonical
> 语言：中文优先
> 维护人：Project Owner
> 最后更新：2026-05-26

`.agents/` 是 Huayan **唯一的事实源（canonical）** AI Agent 资产目录。

工具专属目录（`.opencode/`、`.claude/` 等）仅为兼容层，不可作为独立事实源。

## 目录结构

```
.agents/
  README.md            本文件
  rules/               项目规则（按领域分类）
  skills/              可复用任务 Skill（SKILL.md）
  commands/            命令模板
  templates/           模板文件
  examples/            使用示例
  external/            外部 Skill/Plugin 评估记录
  scripts/             兼容同步脚本
```

## 入口

以仓库根目录 `AGENTS.md` 为入口，再进入此处查阅详细规则和资产。
