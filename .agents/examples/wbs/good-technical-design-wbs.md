# 正例：Technical Design WBS

> 示例仅作治理模式样本，不复制完整产品/架构事实。**Issue 与正式文档仍是事实源**；本文件只提炼“为什么这是一个合格 Technical Design WBS”的模式。

## Source Issue

- `#1416 [WBS] TD-15 WBS-05 诊断包定义与收集封装`（V0.0 第一层 WBS，结构收敛后保持 KEEP）。

## Extracted governance pattern

一个合格的 Technical Design WBS：

1. **单一独立责任**：独立负责“定义诊断包内容/格式/收集流程/打包封装”，能独立验收，不依赖相邻工作包才能判断完成。
2. **明确 Authority 与 Input**：Authority = HY-OD-002 V2.1 + TD-15；Input = TD-15 WBS-06 全局脱敏策略、TD-12 敏感信息安全要求。
3. **二维 Artifact Coverage**：区分 Authority / Input / Historical Evidence / Existing Implementation；明确 `Existing Implementation（现有诊断代码）≠ Completed WBS`，须按 Gate 复核。
4. **明确不做（Out of Scope）**：不定义脱敏规则（归 WBS-06）、不定义容量/保留策略、不定义密钥/凭据安全（归 TD-12）、不实现集中诊断运维（未来 V0.8）。
5. **产出具体 Deliverable 与独立验收**：交付物是内容清单/格式/收集流程/打包机制；验收是可客观检查的判据，而非“在 Gate 中复核”。

## Why it is a good example

- 这是 **Technical Design 层**（怎么设计诊断包），其责任与 **ADR 层**（为什么选某个技术方案）、**PoC 层**（方案是否可行）、**Engineering Baseline 层**（如何落工程）**不重复**——关键词（诊断/脱敏）相同不代表重复。
- 它清楚把“应用脱敏策略”与“定义脱敏规则”区分开，前者在本 WBS，后者在 WBS-06，职责不重叠。
- 它明确 `WBS ≠ Task ≠ Product Version`：不是“改某个文件”的动作，不是“用户获得新能力”的版本，而是“形成独立可验收工作成果”的工作包。

## 一句话记忆

> Technical Design WBS 回答“怎么设计”，有独立 Deliverable + 独立 Acceptance + 明确 Out of Scope；它不替 ADR（为什么）、PoC（是否可行）、Gate（证据是否通过）和 Engineering（如何落工程）工作。
