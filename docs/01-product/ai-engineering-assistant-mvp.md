# AI 工程助手 MVP 功能边界

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#324

## 概述

AI 工程助手是 Huayan 面向工程交付场景的辅助工具。它通过 AI Provider Gateway 接入外部大模型 API，结合 ContextBuilder 和 ToolRegistry，辅助工程师完成工程模型的创建、校验和优化。

MVP 版本专注于最小可行的工程辅助场景，不追求全自动化。

本规范定义 MVP 的功能边界、可信处理流程和版本迭代计划。

## 设计原则

1. **不替代工程师** — MVP 是辅助工具，不是自动化引擎。所有 AI 生成的内容必须经人工确认后生效。
2. **不内置模型** — MVP 通过 Provider Gateway 接入外部 LLM，不内置推理。
3. **不可见则不可信** — AI 生成的 modelDraft 必须先 apply 到工程副本、通过 schema 校验并生成 diff 预览后，再由人工确认。
4. **不修改 Runtime 闭环** — MVP 只作用于工程文件（.hy），不干预 Runtime 运行。
5. **先校验候选工程** — 不直接校验 raw modelDraft envelope；必须校验 applied ProjectDocument。

## 目标用户

- 工业应用工程师
- 系统集成工程师
- 工程交付人员

## MVP 功能列表

### P0 — 必须项

| 功能 | 说明 | 依赖 |
|------|------|------|
| 工程上下文查看 | 读取并展示工程摘要、tags、pages、bindings、actions | ContextBuilder |
| Tag 建议 | 根据场景描述推荐 tag 定义 | Provider Gateway + ToolRegistry |
| 页面结构建议 | 根据场景描述推荐页面布局 | Provider Gateway + ToolRegistry |
| 生成 modelDraft | 将 AI 建议输出为可 apply 的 JSON 草案 | ToolRegistry |
| apply 到工程副本 | 将 modelDraft 应用到临时工程副本 | ToolRegistry / ProjectModel |
| schema 校验 | 校验 applied ProjectDocument，而不是 raw modelDraft envelope | validate_project tool |
| diff 预览 | 展示候选工程与当前工程的差异 | Assistant UI / CLI |
| 人工确认 | 工程师预览并确认/拒绝候选变更 | — |

### P1 — 重要项

| 功能 | 说明 | 依赖 |
|------|------|------|
| 增量更新 | 支持在已有工程基础上增量添加页面/tag/component | ContextBuilder + ToolRegistry |
| 错误解释 | 对 schema 校验错误、apply 失败、字段缺失给出可读解释 | ToolRegistry |

### P2 — 体验项

| 功能 | 说明 | 依赖 |
|------|------|------|
| 批量 tag 配置 | 一次对话中批量添加多个 tag | ToolRegistry |
| 场景模板推荐 | 根据行业场景推荐初始工程结构 | ContextBuilder |
| 回退历史 | 支持撤销最近 N 次 AI 建议 | modelDraft 暂存区 |

## 不做范围（MVP）

- 不实现 Designer UI 插件（MVP 可通过 CLI 或 AI OS 对话执行）。
- 不实现实时 Runtime 数据订阅。
- 不自动部署工程到 Runtime。
- 不提供多轮对话管理。
- 不提供上下文记忆持久化。
- 不接入具体模型厂商 SDK。
- 不提交 API Key 到仓库。

## 可信处理流程

```text
1. 工程师打开工程文件或创建新工程
       ↓
2. AI 助手读取工程上下文（ContextBuilder）
       ↓
3. 工程师描述需求："请为水泵站添加压力监控页面"
       ↓
4. AI 助手通过 ToolRegistry 生成 modelDraft
       ↓
5. modelDraft apply 到工程副本，生成 candidate ProjectDocument
       ↓
6. validate_project 校验 candidate ProjectDocument
       ↓
7. 工程师预览 diff / JSON
       ↓
8. 工程师确认 → 写入工程文件
        或拒绝 → 丢弃 candidate
```

## 输出格式

MVP 统一输出 `modelDraft` JSON envelope。该 envelope 不是 ProjectDocument，不能直接拿去校验 ProjectDocument schema。

```json
{
  "draftId": "draft-001",
  "type": "addPage",
  "timestamp": "2026-05-19T04:00:00Z",
  "targetProject": "pump-station",
  "changes": [
    {
      "operation": "addPage",
      "page": {
        "id": "page-pressure-monitor",
        "title": "压力监控",
        "width": 1280,
        "height": 720,
        "background": { "color": "#1a1a2e" },
        "items": [
          {
            "id": "card-pressure-1",
            "type": "IndustrialMetricCard",
            "properties": { "title": "出口压力", "value": "0.0" }
          }
        ]
      }
    },
    {
      "operation": "addTag",
      "tag": { "name": "pressure_out", "dataType": "double", "value": 0.0 }
    }
  ],
  "explanation": "已为水泵站添加压力监控页面，包含出口压力卡片。绑定信息需由数据接入配置确认。"
}
```

处理规则：

1. modelDraft 仅作为草案 envelope。
2. 系统必须将 changes apply 到工程副本，生成 candidate ProjectDocument。
3. validate_project 校验的是 candidate ProjectDocument。
4. diff preview 展示当前工程与 candidate ProjectDocument 的差异。
5. 人工确认后才允许写入工程文件。

## 组件架构

```text
┌─────────────────────────────────────────────┐
│           AI Engineering Assistant           │
│                                             │
│  ┌─────────────┐  ┌─────────────────────┐   │
│  │  User CLI    │  │   modelDraft Store  │   │
│  │  /Chat UI    │  │   (草案暂存区)       │   │
│  └──────┬──────┘  └─────────┬───────────┘   │
│         │                  │                │
│  ┌──────▼──────────────────▼───────────┐   │
│  │        Assistant Orchestrator        │   │
│  │  context → draft → apply → validate  │   │
│  │  → diff → human confirmation         │   │
│  └──────┬──────────────┬───────────────┘   │
│         │              │                   │
│  ┌──────▼──────┐ ┌────▼───────────┐       │
│  │ Context     │ │ ToolRegistry   │       │
│  │ Builder     │ │ controlled tools│       │
│  └──────┬──────┘ └────┬───────────┘       │
│         │              │                   │
│  ┌──────▼──────────────▼───────────┐       │
│  │      Provider Gateway            │       │
│  │      external LLM API            │       │
│  └──────────────────────────────────┘       │
└─────────────────────────────────────────────┘
```

## 与基础规范的关系

- Provider Gateway：定义外部模型 API 接入配置与鉴权边界。
- ContextBuilder：定义工程上下文打包结构，包括 tags、pages、bindings、actions。
- ToolRegistry：定义受控工具签名、modelDraft 处理和 applied ProjectDocument 校验边界。

本 MVP 必须以后续进入 main 的基础规范为准。

## 未纳入 MVP 的未来方向

- Designer 插件（AI 助手直接嵌入 Designer 面板）。
- 实时 Runtime 数据辅助（AI 读取运行时数据辅助诊断）。
- 多工程联合分析（跨项目上下文合并）。
- 自然语言查询历史数据（TrendService 集成）。
- 自动告警规则生成（AlarmState 集成）。
- 工程模型可视化 diff UI。

## 当前状态

- 功能定义：✅ 本文件
- MVP 组件架构：✅ 已定义
- Provider Gateway / ContextBuilder / ToolRegistry 规范：✅ #321 / #322 / #323
- 用户交互流程：planning
- modelDraft 暂存区：未实现

## 不做范围（全版本通用）

- 不接入具体 LLM 模型厂商 SDK。
- 不提交 API Key 到仓库。
- 不代替人工工程决策。
- 不自动部署到生产环境。
- 不修改 Runtime 控制闭环。
