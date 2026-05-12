# Huayan 文档治理方案与目录设计

> Status: canonical-draft  
> Target version: V1.1.0.0  
> Created at: 2026-05-12  

## 1. 背景

Huayan 已经建立 Project Brain、AI 接手规则、PR Merge Gate、审计归档、AI Traceability Engineering 等机制。当前问题不是缺少文档，而是项目事实源、长期规则、阶段性文档、审计记录和执行记录之间的边界开始交叉。

如果在文档边界不清的情况下直接实施 AI Project OS，自动化会放大混乱。因此必须先治理文档，再落地 AI 自动化。

## 2. 治理目标

```text
少入口、强分类、可追溯、可归档、可迁移、可自动化读取
```

目标：

1. 建立稳定目录体系。
2. 明确最高事实源文档。
3. 明确产品、架构、设计、开发、AI 工程、审计、记录的边界。
4. 明确旧文档归档规则，不直接删除。
5. 收敛新 AI 接手读取入口。
6. 为 AI Project OS 提供稳定文档基础。

## 3. 文档状态

| 状态 | 含义 | 处理方式 |
|---|---|---|
| canonical | 当前最高事实源或长期规则 | 放入 `docs/00-project/`，严格评审 |
| active | 当前版本或 Epic 正在执行 | 放入对应业务目录 |
| reference | 可参考但不裁决当前规则 | 保留或迁入 archive |
| superseded | 已被新文档替代 | 迁入 `docs/09-archive/superseded/` |
| historical | 审计、过程、历史记录 | 迁入 `docs/07-audits/` 或 `docs/08-records/` |
| obsolete | 无追溯价值且已有替代 | 项目负责人确认后删除 |

## 4. 新目录体系

```text
docs/
  00-project/        项目最高事实源
  01-product/        产品、路线、用户、商业
  02-architecture/   技术路线、模型、Runtime 架构
  03-design/         工业视觉、交互、组件、资产
  04-development/    构建、测试、验收、合并规则
  05-ai-project-os/  AI 工程化系统
  06-epics/          当前版本主线 Epic
  07-audits/         正式审计归档
  08-records/        过程记录和机器可读记录
  09-archive/        被替代或历史保留文档
```

## 5. canonical 文档

Huayan 最高事实源限定为：

```text
docs/00-project/project-positioning.md
docs/00-project/project-constitution.md
docs/00-project/current-state.md
docs/00-project/decision-log.md
```

| 文档 | 职责 |
|---|---|
| project-positioning.md | 项目愿景、定位、边界 |
| project-constitution.md | 不可漂移原则 |
| current-state.md | 当前事实状态 |
| decision-log.md | 关键裁决记录 |

## 6. 新 AI 接手入口

```text
1. docs/00-project/project-positioning.md
2. docs/00-project/project-constitution.md
3. docs/00-project/current-state.md
4. docs/05-ai-project-os/new-chat-handoff.md
5. docs/04-development/pr-merge-gate.md
6. 当前任务关联 docs/06-epics/*.md
7. GitHub open PR / open Issue / CI / latest main
```

## 7. 删除与归档规则

旧文档不得直接删除。删除必须满足：已有替代文档、已进入 archive 至少一个治理周期、无追溯价值、项目负责人确认。

## 8. AI Project OS 前置条件

AI Project OS 只能在以下事项完成后实施：文档治理设计、盘点清单、目录骨架、canonical 文档迁移、旧文档归档标记、新聊天接手规则收敛、current-state 与 GitHub 当前状态一致。
