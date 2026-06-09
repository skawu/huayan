# AI 能力路线图

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-06-09
> 关联：#320 Huayan AI 路线，#324 AI Engineering Assistant MVP，#334 Product Re-baseline

## 概述

本文档定义 Huayan AI 能力从 V0.2.x 到 V0.7.x 的演进路线。AI 在 Huayan 中的定位是工程辅助工具，不部署大模型，不承担大模型推理算力，所有 AI 输出必须经人工确认后生效。

Huayan AI 的演进遵循产品主线：

```text
行业场景 → 工程模型 → 数据/事件/动作组织 → Runtime 验证 → AI 辅助生成与检查 → 交付资产 → 现场诊断与持续复用
```

版本系列关系：
- **V0.1.x** Runtime → **V0.2.x** Engineering Core → **V0.3.x** Designer → **V0.4.x** Microservices → **V0.5.x** Runtime Industrial → **V0.6.x** Security → **V0.7.x** AI+Ecosystem → **V0.8.x** Platform Readiness → **V1.0.x** Production

AI 能力从 V0.2.x~V0.3.x AI Engineering Assistant MVP 起步，经 V0.4.x~V0.5.x AI 辅助诊断，最终在 V0.7.x 演进为独立 AI Service 平台。

## AI 核心定位

Huayan 不部署大模型，不承担大模型推理算力。AI 在 Huayan 中的定位是：

```text
外部模型 API 接入 + 工业上下文组织 + 工程模型工具调用 + 结果校验 + 审计 + 人工确认
```

核心模块包括：
- **AI Provider Gateway** — 外部 LLM API 接入配置与鉴权边界
- **AI ContextBuilder** — 工程上下文打包结构（tags、pages、bindings、actions）
- **AI ToolRegistry** — 受控工具签名、modelDraft 处理和 applied ProjectDocument 校验边界
- **AI ResultValidator** — 输出结果合规性校验
- **AI AuditLogger** — 操作审计日志
- **AI Engineering Assistant** — 面向工程交付场景的辅助工具

AI 只能生成草案、解释问题、辅助检查、生成文档，不得绕过工程模型、校验器或 Runtime 控制边界。

## 版本-能力映射

| 版本 | AI 能力 | 交付物 | 依赖 |
|------|---------|--------|------|
| V0.2.x~V0.3.x | AI Engineering Assistant MVP | AI Provider Gateway, ContextBuilder, ToolRegistry, modelDraft workflow | V0.2.0.0 Engineering Core |
| V0.4.x~V0.5.x | AI 辅助诊断 | 数据分析建议, 异常检测, 趋势分析辅助 | V0.4.x Microservices, V0.5.x Runtime |
| V0.6.x~V0.7.x | AI Service + 模型市场 | 独立 AI Service (Python), 模型发布/下载, REST API 集成 | V0.7.x AI Infrastructure |

## 工程生成能力

AI 应优先服务工程生成能力，而不是先做通用对话能力。工程生成能力用于降低从需求到工程草案的成本，包括：

| 能力 | 说明 | 目标版本 |
|------|------|----------|
| 点表整理 | 辅助工程师整理 I/O 点表 | V0.3.x |
| Tag 命名规范化 | 根据场景推荐规范化 tag 名称 | V0.2.x |
| 页面骨架生成 | 根据场景描述生成页面布局草案 | V0.3.x |
| Binding 草案生成 | 辅助生成数据绑定配置草案 | V0.3.x |
| Action 草案生成 | 辅助生成动作配置草案 | V0.3.x |
| Alarm/Trend 草案生成 | 辅助生成告警和趋势配置草案 | V0.3.x |
| 行业模板实例化 | 基于行业模板快速实例化工程 | V0.3.x |
| 数据分析建议 | 辅助人工分析运行时数据趋势 | V0.4.x |
| 异常检测辅助 | 结合历史数据辅助标注异常模式 | V0.5.x |

## V0.2.x~V0.3.x：AI Engineering Assistant MVP

### 目标

在 V0.2.x Engineering Core 和 V0.3.x Designer 阶段，构建最小可行的 AI Engineering Assistant，专注于工程交付场景的辅助，不追求全自动化。

### 设计原则

1. **不替代工程师** — MVP 是辅助工具，不是自动化引擎。所有 AI 生成的内容必须经人工确认后生效。
2. **不内置模型** — MVP 通过 Provider Gateway 接入外部 LLM，不内置推理。
3. **不可见则不可信** — AI 生成的 modelDraft 必须先 apply 到工程副本、通过 schema 校验并生成 diff 预览后，再由人工确认。
4. **不修改 Runtime 闭环** — MVP 只作用于工程文件（.hy），不干预 Runtime 运行。
5. **先校验候选工程** — 不直接校验 raw modelDraft envelope；必须校验 applied ProjectDocument。

### 关键组件

| 组件 | 职责 | 关联规范 |
|------|------|----------|
| AI Provider Gateway | 定义外部模型 API 接入配置与鉴权边界 | #321 |
| ContextBuilder | 定义工程上下文打包结构，包括 tags、pages、bindings、actions | #322 |
| ToolRegistry | 定义受控工具签名、modelDraft 处理和 applied ProjectDocument 校验边界 | #323 |
| modelDraft Store | AI 输出草案暂存区，管理草案生命周期 | — |
| Assistant Orchestrator | 编排 context → draft → apply → validate → diff → confirm 流程 | — |

### 可信处理流程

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

### MVP 功能清单

#### P0 — 必须项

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

#### P1 — 重要项

| 功能 | 说明 | 依赖 |
|------|------|------|
| 增量更新 | 支持在已有工程基础上增量添加页面/tag/component | ContextBuilder + ToolRegistry |
| 错误解释 | 对 schema 校验错误、apply 失败、字段缺失给出可读解释 | ToolRegistry |

#### P2 — 体验项

| 功能 | 说明 | 依赖 |
|------|------|------|
| 批量 tag 配置 | 一次对话中批量添加多个 tag | ToolRegistry |
| 场景模板推荐 | 根据行业场景推荐初始工程结构 | ContextBuilder |
| 回退历史 | 支持撤销最近 N 次 AI 建议 | modelDraft 暂存区 |

### MVP 不做范围

- 不实现 Designer UI 插件（MVP 可通过 CLI 或 AI OS 对话执行）
- 不实现实时 Runtime 数据订阅
- 不自动部署工程到 Runtime
- 不提供多轮对话管理
- 不提供上下文记忆持久化
- 不接入具体模型厂商 SDK
- 不提交 API Key 到仓库

## V0.4.x~V0.5.x：AI 辅助诊断

### 目标

在 V0.4.x Microservices 和 V0.5.x Runtime Industrial 阶段，AI 从工程辅助扩展至运行时数据辅助诊断。通过接入实时数据服务和历史数据服务，AI 辅助工程师进行数据分析、异常检测和趋势分析。

### 关键能力

| 能力 | 说明 | 基础依赖 |
|------|------|----------|
| 数据查询辅助 | 通过自然语言辅助查询实时和历史 tag 数据 | V0.4.0.0 实时数据服务 |
| 趋势分析辅助 | 辅助分析历史趋势、识别数据模式和周期性 | V0.5.3.0 历史数据服务 |
| 异常检测建议 | 结合 tag quality 和历史基线，辅助标注异常 | V0.5.1.0 工业显示 + TagQuality |
| 告警规则草案 | 辅助生成告警规则配置草案 | V0.5.2.0 告警规则 |
| 诊断报告辅助 | 辅助生成运行时诊断摘要报告 | V0.5.0.0 Runtime 诊断 |

### 不做范围（V0.4.x~V0.5.x）

- 不实现自动化告警响应
- 不实现设备级预测性维护
- 不实现 AI 模型训练
- 不替代人工诊断决策

## V0.6.x~V0.7.x：AI Service 平台化

### 目标

在 V0.7.x AI+Ecosystem 阶段，AI 从工程助手和诊断辅助演进为独立平台服务。AI Service (Python) 作为平台基础设施，提供模型管理和外部系统集成能力。

### V0.7.0.0：AI Service

独立 AI 服务（Python），作为平台基础服务被其他业务模块消费。

| 能力 | 说明 |
|------|------|
| AI Provider Gateway 服务化 | 将 V0.2.x~V0.3.x 的 Provider Gateway 独立为微服务 |
| 统一模型接入 | 标准化外部 LLM API 接入和管理 |
| 服务鉴权 | AI Service 自身的身份认证与权限控制 |
| 请求审计 | 所有 AI 调用请求的完整审计日志 |
| 结果缓存 | 可配置的 AI 输出缓存策略 |

依赖：V0.6.x Security（用户服务、RBAC、审计日志）

### V0.7.1.0：模型市场

基础模型发布与下载，作为生态基础设施。

| 能力 | 说明 |
|------|------|
| 模型发布 | 将已验证的工程模型发布到市场 |
| 模型下载 | 从市场下载可用模型 |
| 模型元数据 | 模型版本、描述、行业标签等元信息管理 |
| 模型兼容性检查 | 下载模型与当前版本的兼容性验证 |

### V0.7.2.0：外部系统集成

REST API 网关，实现第三方系统集成。

| 能力 | 说明 |
|------|------|
| REST API 网关 | 统一的外部系统接入网关 |
| MES 集成模式 | 制造执行系统标准集成模式 |
| 数字孪生数据接口 | 数字孪生平台数据交互接口 |
| 集成审计 | 外部系统调用的审计和监控 |

### 不做范围（V0.7.x）

- 不部署自有 LLM 推理集群
- 不提供模型训练或微调能力
- 不提供公有云 AI 服务
- 不替代人工工程决策

## AI Boundaries

Huayan AI 的全局边界定义：

| 边界 | 说明 | 生效版本 |
|------|------|----------|
| 不部署 LLM | 使用外部 API（通过 Provider Gateway 接入），不内置推理 | 全版本 |
| 不提供推理算力 | Huayan 不承担大模型推理基础设施 | 全版本 |
| 不替代工程师决策 | 所有 AI 输出需人工确认后生效 | 全版本 |
| 不修改 Runtime 控制闭环 | AI 作用于工程文件（.hy），不干预 Runtime 运行 | 全版本 |
| AI vector database 决策推迟 | 向量数据库选型与技术决策推迟到 V0.7.x | V0.7.x+ |
| 不自动部署到生产 | AI 生成或修改的工程必须经人工部署 | 全版本 |
| 不接入具体模型厂商 SDK | Provider Gateway 通过通用 API 接口接入，不绑定厂商 | 全版本 |
| 不提交 API Key | API Key 通过外部配置注入，不进入仓库 | 全版本 |

## 与产品主线的关系

AI 能力不能独立于产品主线演进。每个 AI 阶段都依赖于对应版本的基础能力：

```
V0.2.x Engineering Core    → AI 需要工程模型支撑
V0.3.x Designer            → AI 需要 Designer 界面配合
V0.4.x Microservices       → AI 需要实时数据服务
V0.5.x Runtime Industrial  → AI 需要运行时诊断数据
V0.6.x Security            → AI 需要用户和权限体系
V0.7.x AI Infrastructure   → AI Service 独立部署
```

## 未来方向（V0.7.x 后评估）

以下方向在 V0.7.x 后评估是否纳入 V0.8.x 或 V1.0.x：

- Designer 插件（AI 助手直接嵌入 Designer 面板）
- 实时 Runtime 数据辅助（AI 读取运行时数据辅助诊断）
- 多工程联合分析（跨项目上下文合并）
- 自然语言查询历史数据（TrendService 集成）
- 自动告警规则生成（AlarmState 集成）
- 工程模型可视化 diff UI
- AI 辅助自动化测试用例生成

## 结论

Huayan AI 从 V0.2.x~V0.3.x 的 AI Engineering Assistant MVP 起步，遵循"不替代工程师、不内置模型、不可见则不可信"的原则，在工程生成和辅助诊断场景建立基础能力。经 V0.4.x~V0.5.x 的 AI 辅助诊断扩展，最终在 V0.7.x 演进为独立的 AI Service 平台，提供模型市场和外部系统集成能力。

AI 始终作为工程辅助工具，不得绕过工程模型、校验器或 Runtime 控制边界。AI 能力的演进节奏与产品主线版本绑定，不超前于基础设施交付。
