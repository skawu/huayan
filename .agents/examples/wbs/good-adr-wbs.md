# 正例：ADR WBS

> 示例仅作治理模式样本，不复制完整产品/架构事实。**Issue 与正式文档仍是事实源**；本文件只提炼“为什么这是一个合格 ADR WBS”的模式。

## Source Issue

- `#1427 [WBS] TD-17 WBS-04 IPC/RPC`（IPC/RPC 技术选择 ADR）。

## Extracted governance pattern

一个合格的 ADR WBS：

1. **单一独立责任**：独立负责“对 IPC/RPC 技术选择形成正式 ADR”，回答本地进程通信方式、流式数据与控制消息如何区分、跨平台约束。
2. **明确 Authority 与 Input**：Authority = HY-OD-002；Input = TD-09 WBS-04（技术比较：场景与对比矩阵）、TD-09 WBS-05。
3. **二维 Artifact Coverage**：区分 Authority / Input / Historical Evidence / Existing Implementation；明确“存在文档/代码不等于已满足本工作包”。
4. **它是决策层（为什么选），不是设计层（怎么设计）**：输出是 ADR，回答“为什么选择这个方案”，不与 TD-09 详细设计（怎么设计）重复。

## Why it is a good example

- 这是 **ADR 层**（为什么选择 IPC/RPC 技术），与 **TD-09 Technical Design 层**（怎么设计 IPC 细节）在“责任 + Deliverable + Acceptance”上**不重复**，尽管关键词都是 IPC。
- 它产出的 Deliverable 是正式 ADR，可独立验收（ADR 被批准、决策点被回答），不是“改文件”的动作。
- 它是 WBS，不是 Product Version：技术选型决策不因复杂就占用产品版本号。

## 一句话记忆

> ADR WBS 回答“为什么选择这个方案”，产出正式 ADR；它不与 Detailed Design（怎么设计）、PoC（是否可行）、Gate（证据是否通过）重复，关键词相同不能判重复。
