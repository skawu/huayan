# 正例：PoC WBS

> 示例仅作治理模式样本，不复制完整产品/架构事实。**Issue 与正式文档仍是事实源**；本文件只提炼“为什么这是一个合格 PoC WBS”的模式。

## Source Issue

- `#1440 [WBS] TD-18 WBS-05 Process / IPC / Task Performance PoC`（性能 PoC）。

## Extracted governance pattern

一个合格的 PoC WBS：

1. **单一独立责任**：独立负责执行 Process / IPC / Task Performance PoC，验证目标硬件吞吐、延迟、IPC 开销、任务调度、背压是否达到最低可接受基线。
2. **明确输入**：Input = TD-09 WBS-06 性能方案；Authority = 已批准架构性能要求。若性能要求不存在，则前置决策缺口，**不得发明数字**。
3. **二维 Artifact Coverage**：区分 Authority / Input / Historical Evidence / Existing Implementation；明确“已有实现 ≠ 已满足本工作包”。
4. **它是 PoC 层（假设/方案是否可行），不是 Engineering 层（如何落工程）**：产出是可验证的 PoC 结论，不与正式工程实现（TD-18 其它 WBS）重复。

## Why it is a good example

- 这是 **PoC 层**（验证假设/方案是否可行），与 **Engineering Baseline 层**（如何正式落工程）在“责任 + Deliverable + Acceptance”上**不重复**，尽管关键词都是性能/IPC。
- 它产出的 Deliverable 是 PoC 验证结论与假设判定，可独立验收（是否达到最低可接受基线），不是“改文件”动作。
- 它是 WBS，不是 Product Version：PoC 不因复杂度或技术含量占用产品版本号。

## 一句话记忆

> PoC WBS 回答“这个假设/设计是否可行”，产出可验证的 PoC 结论；它不与 ADR（为什么）、Detailed Design（怎么设计）、Engineering（如何落工程）重复；输入缺性能基线时停止，不发明数字。
