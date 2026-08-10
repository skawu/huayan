# 正例：Gate Work Item

> 示例仅作治理模式样本，不复制完整产品/架构事实。**Issue 与正式文档仍是事实源**；本文件只提炼“为什么这是一个合格 Gate Work Item、而不是 WBS”的模式。

## Source Issue

- `#1450～#1457`：`[GATE] TD-20 GATE-01~08`（第一层 Gate Work Items，`Work Type = Gate`）。

## Extracted governance pattern

一个合格的 **Gate Work Item**：

1. **唯一职责是证据收集与 Pass/Block 判定**：收集、检查、验证、判定前置工作产生的证据是否足以 Pass / Block。
2. **不重新实施前置工作**：不补设计、不重新跑完整开发流程、不承担实现责任。
3. **Work Type = Gate**：是 TD 的直接 Sub-issue，但**不是 WBS**，不得放入 WBS 正例。
4. **层级表达用 Sub-issue，语义表达用 Work Type**：第一层工作项可能是 Gate，但其语义必须由 `Work Type = Gate` 标明。

## Why it is a good example

- 它清晰展示 `Gate Work Item ≠ WBS Work Package`：Gate 只负责判定证据是否足以通过/冻结，不负责产出独立工作成果。
- Reviewer 面对一个唯一职责是 Evidence collection / admission decision / Pass / Block / Freeze Decision 的候选项时，应指出 **`Work Type should be Gate`**，不得保留为 WBS。
- Gate 与 WBS 是同一 TD 下不同类型的 Sub-issue，二者不可混为一类。

## 一句话记忆

> Gate Work Item 回答“证据是否足以 Pass/Block”，唯一职责是收集、检查、验证、判定；它不重新实施、不补设计，`Work Type = Gate`，不是 WBS。
