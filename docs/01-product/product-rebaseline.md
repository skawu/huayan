# Huayan Product Re-baseline

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-19
> Issue: #334

## 1. 上位定位

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。

该定位是后续业务架构、技术架构承载评估、任务池重排、README 复核、AI 能力路线和行业模板建设的第一判断依据。

## 2. 核心业务命题

Huayan 要解决的核心问题是：如何让工业应用从需求、点表、页面、数据、事件、动作、运行、验收、交付到复用，形成一条可建模、可验证、可交付、可沉淀的工程生产线。

因此，Huayan 的业务主线收敛为：

```text
行业场景 → 工程模型 → 数据/事件/动作组织 → Runtime 验证 → AI 辅助生成与检查 → 交付资产 → 现场诊断与持续复用
```

这条主线用于判断后续功能是否进入产品主线：不能落到工程模型、运行验证、交付资产或持续复用链路中的能力，不应优先进入当前阶段。

## 3. 目标用户分层

### 3.1 第一用户：工程构建者

- 工业应用工程师
- 自动化工程师
- 项目交付工程师

他们关注点表、页面、绑定、动作、数据源、运行验证和交付效率。Huayan 的第一阶段必须优先降低他们从需求到可运行工程的构建成本。

### 3.2 第二用户：行业模板构建者

- 行业方案工程师
- 系统集成商
- 行业应用模板开发者

他们关注行业对象、点位模板、页面模板、验收 checklist 和可复用资产。Huayan 的中期竞争力来自行业资产复用，而不是单个项目重复配置。

### 3.3 第三用户：现场调试与运维人员

- 现场调试人员
- 运维工程师
- 项目验收人员

他们关注 Runtime 是否能跑、数据是否真实、告警是否可信、问题是否可定位、日志和诊断是否可交付。

### 3.4 长期用户：平台扩展者

- 协议适配开发者
- 插件开发者
- 行业生态伙伴

他们关注模型边界、扩展接口、验证规则、工程兼容性和长期演进稳定性。

## 4. 业务能力地图

### 4.1 工程模型能力

工程模型是 Huayan 的事实源。核心对象包括：

- ProjectModel / ProjectDocument
- Page / Component
- Tag / TagQuality
- DataSourceNode
- BindingModel
- ActionModel
- Alarm / Trend
- RuntimeGraph / ServiceGraph

当前阶段必须坚持：工程能力先进入模型，再进入 Runtime，再进入 Designer 或 AI 助手。

### 4.2 工程生成能力

工程生成能力用于降低从需求到工程草案的成本，包括：

- 点表整理
- tag 命名规范化
- 页面骨架生成
- binding 草案生成
- action 草案生成
- alarm / trend 草案生成
- 行业模板实例化

AI 应优先服务工程生成能力，而不是先做通用对话能力。

### 4.3 Runtime 验证能力

Runtime 验证能力用于证明工程模型可以被本地加载、运行和验收，包括：

- 最小工程加载
- DataFlow 验证
- EventFlow 验证
- TagQuality 验证
- ActionDispatcher 验证
- Mock / Static 数据源验证
- Runtime 诊断日志

Runtime 验证是 Huayan 可信交付的底座。具体工业协议接入可以作为后续增强或专项验证进入 release gate，但不能在未经统一裁决时写成 V0.1 产品基线。

### 4.4 行业模板能力

行业模板能力用于让工业应用不再每次从零开始。模板资产应逐步沉淀为：

- 行业对象模型
- 点位模板
- 页面模板
- 绑定模板
- 动作模板
- 告警模板
- 验收 checklist
- 交付文档模板

当前可保留多行业目录和骨架，但后续应优先选择一个主行业做深，形成可运行、可演示、可交付的样板。

### 4.5 AI 能力

Huayan 不部署大模型，不承担大模型推理算力。

AI 在 Huayan 中的定位是：

```text
外部模型 API 接入 + 工业上下文组织 + 工程模型工具调用 + 结果校验 + 审计 + 人工确认
```

核心模块包括：

- AI Provider Gateway
- AI ContextBuilder
- AI ToolRegistry
- AI ResultValidator
- AI AuditLogger
- AI Engineering Assistant

AI 只能生成草案、解释问题、辅助检查、生成文档，不得绕过工程模型、校验器或 Runtime 控制边界。

### 4.6 交付治理能力

交付治理能力用于让项目可验收、可复盘、可维护，包括：

- 工程健康检查
- 发布门槛 checklist
- 本地验证基线
- 交付文档生成
- 运行日志导出
- 审计记录
- 分支与 PR 生命周期治理

该能力决定 Huayan 能否从工程工具走向可交付平台。

## 5. 技术架构承载评估

### 5.1 总体结论

当前技术架构已经能承载 V0.1.0.0 最小可信闭环，并具备向 V0.2.0.0 / V0.3.0.0 演进的基础，但尚不能直接承载完整产品战略。

```text
V0.1：基本可承载，需刷新 release gate 与验收状态。
V0.2：可承载，但需要补工程校验、诊断、日志、schema 演进边界。
V0.3：部分可承载，行业模板和 AI 工程助手仍需产品基线与技术接口补齐。
V1.0：方向可承载，但需要系统化交付闭环、可运行行业样板、配置化 AI 接入和工程审计能力。
```

### 5.2 承载矩阵

| 业务能力 | 当前技术承载 | 主要缺口 | 风险 | 阻塞判断 |
|---|---|---|---|---|
| 工程模型 | ProjectModel、ProjectDocument 规范、pages/tags/theme、bindingModels/actionModels 基础 | dataSources / alarms / trends 仍是规划扩展；缺 ProjectValidator；缺外层 ProjectDocument 包装实现 | AI 生成和交付校验缺少统一落点 | 不阻塞 V0.1；阻塞 V0.2 工程校验与 V0.3 AI 落地 |
| DataFlow | RuntimeDataBridge、TagService、TagQuality、BindingEngine 基础可用 | dataSources 未进入当前持久化 schema；quality UI 与 binding 行为未系统化 | 数据源配置与运行链路仍有割裂 | 不阻塞 V0.1；影响 V0.2/V0.3 |
| EventFlow | ActionExecutor、ActionDispatcher 最小闭环，支持写 tag / 切页 / 属性设置等基础动作 | emitEvent 尚非完整事件总线；动作权限、安全边界、预览与撤销机制不足 | AI 生成动作时缺少安全闭环 | 不阻塞 V0.1；阻塞 V0.3 AI Action 草案与 V1.0 安全交付 |
| Runtime 验证 | Runtime 最小演示、模拟数据源、绑定诊断、ActionDispatcher、本地 CTest 基线已形成 | release gate 未刷新；Runtime smoke 命令与演示验收口径需统一；具体工业协议是否纳入基线需单独裁决 | 无法正式宣称 V0.1 发布/演示完成 | 阻塞 V0.1 正式收口，不阻塞 Re-baseline |
| 行业模板 | 已有多行业目录和若干模板骨架 | 尚未形成可运行模板资产；缺行业对象/点位/页面/动作/告警统一模板 | 多行业平均铺开，缺主样板 | 不阻塞 V0.1；阻塞 V0.3 差异化验证 |
| AI 能力 | 产品路线与任务池已形成，PR 已产生但 hold | Provider/Context/Tool/MVP 规范均需返工；不能早于 Re-baseline 合并 | AI 能力容易变成文档或聊天功能，不能进入工程闭环 | 不阻塞 V0.1；V0.3 前必须统一返工 |
| 交付治理 | AI 开发规范、branch cleanup、PR self-review、Owner Gate 有基础 | 企业微信通知需稳定性确认；#325 有异常文件与规则冲突；缺交付报告模板 | 协作扩张时容易失控 | 不阻塞 V0.1 技术闭环；影响规模化协作与 V1.0 交付可信度 |

## 6. 版本路线

### V0.1.0.0：Runtime 最小可信闭环

目标是证明工程模型可以被 Runtime 加载、运行、验证和用于演示评审。

重点：

- ProjectModel 最小表达。
- DataFlow / EventFlow 最小闭环。
- TagQuality / RuntimeDataBridge / ActionDispatcher。
- Mock / Static 基础验证。
- Runtime minimal demo 和本地测试基线。
- release gate 与 main 最新事实保持一致。

说明：具体工业协议接入、真实设备联调或协议级稳定性验证，不作为本 Product Re-baseline 的 V0.1 产品基线承诺；若 release gate 后续纳入某个协议，应在刷新任务中单独裁决并明确验证证据。

### V0.2.0.0：工程模型与交付能力增强

目标是让工程从“能跑”进入“可建、可查、可验、可交付”。

重点：

- ProjectValidator。
- Runtime 诊断与日志导出。
- 工程健康检查。
- ProjectDocument schema 演进边界。
- DataSourceNode 持久化路径。
- V0.1 演示验收命令和交付包。

### V0.3.0.0：行业模板与 AI 工程助手 MVP

目标是形成可感知的产品差异化。

重点：

- 选择一个主行业做深。
- 行业对象、点位、页面、动作、告警、验收 checklist 闭环。
- AI Provider / Context / Tool / Validator 基础能力。
- AI 点表助手、Tag 草案、Binding 草案、Action 草案。
- AI 生成结果必须经过 diff preview、schema validation、人工确认。

### V1.0.0.0：可对外演示和试用的完整工程交付闭环

目标是形成完整产品体验。

重点：

- Designer / Runtime 体验打通。
- 行业模板可运行。
- 交付文档生成。
- Runtime 诊断与验收报告。
- 可配置 AI API 接入能力。
- 工程审计与回滚能力。

## 7. 当前 open PR 与任务池处置原则

### 7.1 README 对外入口

#326 暂不合并。README 是对外产品入口，必须等 Product Re-baseline 成文后再复核。如果内容不能对齐当前定位、业务主线和技术边界，应返工或重建。

### 7.2 AI 协作规范

#325 暂不合并。该 PR 的治理方向有价值，但当前存在异常文件 `nul` 与规则冲突。后续必须先返工，再进入复核。

### 7.3 AI 能力 PR

#328 / #329 / #330 / #331 暂不合并。AI 方向成立，但执行时机提前，且存在有效 P2：

- #328：Provider path/auth 兼容边界需修正。
- #329：ContextBuilder 必须包含 binding/action 关键上下文。
- #330：ToolRegistry 必须对齐当前 schema 必需字段和默认值。
- #331：应验证 apply 后的 ProjectDocument，不验证 raw draft；diff preview 必须进入 MVP 必选路径。

这些 PR 应在 Product Re-baseline 和技术承载评估完成后统一返工。

### 7.4 AI 路线任务池

#320 / #321 / #322 / #323 / #324 / #327 保留，但暂停执行。后续是否恢复，取决于 Product Re-baseline、V0.1 release gate 刷新和技术承载评估的最终裁决。

### 7.5 V0.1 release gate

V0.1 release gate 必须刷新，但不在本任务中直接完成。刷新任务需要反映以下已合并事实：

- #309 Runtime 模拟数据源测试框架。
- #310 Runtime 最小演示工程。
- #313 Runtime 绑定失败诊断。
- #314 DataSourceNode 最小模型文档。
- #315 ActionModel 最小 schema 文档。
- #316 Runtime ActionDispatcher 最小闭环。

同时，V0.1 release gate 刷新任务必须区分“已合并的技术探索/适配器代码”和“产品基线承诺”。任何具体工业协议是否进入 V0.1 验收门槛，必须单独列证据并由 Project Owner 裁决。

## 8. 任务池恢复原则

后续任务恢复顺序建议为：

```text
Product Re-baseline canonical 文档
→ V0.1 release gate 刷新
→ README 对外入口复核
→ 治理规范返工
→ AI Provider / Context / Tool / MVP 统一返工
→ 新 worker Batch 恢复
```

任何新 Batch 在开放前，必须先确认：

- 是否符合当前产品基线。
- 是否和 open PR 文件范围冲突。
- 是否属于 Atomic Task。
- 是否有明确验证方式。
- 是否不会绕过当前 hold PR 结论。

## 9. 当前执行状态

本文件完成后，仍不自动开放新任务。后续需要由 Project Owner 代理复核 PR，合并后再决定是否创建 V0.1 release gate 刷新任务。
