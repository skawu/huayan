# 反例库：WBS 反模式

> 示例仅作治理模式样本，不复制完整产品/架构事实。**Issue 与正式文档仍是事实源**；本文件只提炼“为什么这是反模式”以及如何修正。反例多为抽象示意，不代表任何既有真实 WBS。

## 反模式清单与修正

### 1. 空洞占位 WBS

- **症状**：Goal/Deliverable/Acceptance 只有“产出一个可验收的工作包结果”“形成对应工作包结果”“按 Parent 要求执行”等泛化占位句。
- **为何错**：不说明对象、成果和判据，无法独立验收。
- **修正**：写清具体对象、具体成果与可客观检查的判据。

### 2. 按文件/类/PR 拆 WBS

- **症状**：把“改 `src/a.cpp`”“实现 `class X`”“这个 PR”当成 WBS。
- **为何错**：文件修改、类实现、PR 是执行动作，属于 Atomic Task，不是独立工作成果。
- **修正**：判断是否 `DEMOTE_TO_TASK_CANDIDATE`；只有形成独立可验收工作成果才是 WBS。

### 3. 关键词相同误判重复

- **症状**：两个 WBS 都含“脱敏/IPC/加密”，就判重复。
- **为何错**：关键词相同不代表重复；职责重叠才是重复。
- **修正**：按 `责任 + Deliverable + Acceptance` 判定；局部交叉 ≠ 重复。

### 4. 一个 WBS 多个不同验收目标

- **症状**：一个 WBS 同时承诺两个及以上相互独立的验收目标。
- **为何错**：无法由一个工作包独立、完整验收。
- **修正**：判定 `SPLIT_CANDIDATE` 并按独立决策闭环拆分。

### 5. 一个动作误升 WBS

- **症状**：把“跑一次测试”“执行一个脚本”这类动作升为 WBS。
- **为何错**：是动作而非工作成果。
- **修正**：`DEMOTE_TO_TASK_CANDIDATE`，降为 Atomic Task。

### 6. 技术任务误升 Product Version

- **症状**：因工作量大、技术复杂、要做 PoC/ADR/测试而创建产品版本。
- **为何错**：Product Version 只回答“用户获得了什么新的、独立可验收的产品能力”；Feature/WBS/Task/PoC/ADR/文档任务不得占用版本号。
- **修正**：把能力增量以外的内容降回 WBS/Task，不建版本。

### 7. Existing code/doc 误判为完成

- **症状**：因“已有代码/文档”就判定 WBS 自动完成。
- **为何错**：`Existing Implementation ≠ Completed WBS`；`Historical Evidence ≠ Current Authority`。
- **修正**：用二维 Artifact Coverage（Asset Role × Coverage）复核，已有资产是否真的覆盖验收。

### 8. Gate 同时承担实现责任

- **症状**：Gate Work Item 同时负责重新实施前置工作/补设计/重跑开发流程。
- **为何错**：Gate 唯一职责是收集、检查、验证、判定证据是否 Pass/Block；不重新实施。
- **修正**：剥离实现责任；纯 Gate 用 `Work Type = Gate`，不保留为 WBS。

## Why this is a useful anti-pattern library

- 反例给出**可识别的症状**与**明确修正方向**，供 reviewer 在 Horizontal / Vertical / Version / Gate-vs-WBS / Artifact Coverage 审核中对照。
- 反例只提炼治理模式，不复制产品/架构事实，不作为第二套事实源。

## 一句话记忆

> 反模式 = 空洞、按文件/PR 拆、关键词误判重复、多验收目标、动作升 WBS、技术任务升版本、已有实现误判完成、Gate 承担实现；每条都对应一个明确修正方向。
