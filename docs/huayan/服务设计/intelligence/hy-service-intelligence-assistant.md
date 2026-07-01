# hy-service-intelligence-assistant 服务设计说明书

> Status: review-draft
> Service: `hy-service-intelligence-assistant`
> Category: `intelligence`
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责辅助建模、文档解释、校验结果解释和诊断建议。它只产生草稿、建议和解释，不得直接改变工程事实源和运行状态。

## 2. 架构上下文

```text
hy-designer
→ hy-service-intelligence-assistant
→ engineering-project / engineering-asset / diagnostics-health
```

## 3. 职责

辅助建模、校验解释、资产推荐、诊断解释、草稿生成、用户确认前的变更建议。

## 4. 边界

工程写入归 `engineering-project`；运行状态归 runtime 服务；权限和审计仍由安全与治理服务处理；智能结果必须经用户确认和模型校验。

## 5. 方法与事件

方法：`SuggestModelFix`、`GenerateModelDraft`、`ExplainValidationResult`、`RecommendAssets`、`ExplainDiagnosticEvent`。

事件：`AssistantSuggestionGenerated`、`AssistantSuggestionAccepted`、`AssistantSuggestionRejected`。

## 6. 数据对象

`AssistantRequest`、`ModelDraftProposal`、`ModelFixSuggestion`、`DiagnosticExplanation`、`AssetRecommendation`。

## 7. 待评审问题

模型供应方式、离线部署能力、输入脱敏策略、智能结果审计策略需后续评审。

## 8. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
