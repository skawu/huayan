# Huayan AI Agent 资产目录

> 状态：规范
> 语言：中文（文件名/路径/命令/API 名称/许可证标识/代码块保留英文）
> 维护人：Project Owner
> 最后更新：2026-05-26

`.agents/` 是 Huayan **唯一规范**的 AI Agent 资产目录。

工具专用目录（`.opencode/`、`.claude/` 等）仅作为兼容层，不得作为事实源。

## 目录结构

```
.agents/
  README.md            本文件
  rules/               按领域划分的项目规则
  skills/              可复用的任务技能（SKILL.md）
  commands/            命令模板
  templates/           模板文件
  examples/            使用示例
  external/            外部 Skill / Plugin 评估记录
  scripts/             兼容同步脚本
```

## 入口

以仓库根目录 `AGENTS.md` 为起点，然后进入此目录获取详细规则和资产。
