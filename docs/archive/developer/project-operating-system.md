# Huayan 项目级执行系统

目标版本：V1.1.0.0 起适用  
文档目的：降低聊天调度成本，让项目负责人、新聊天窗口、新 AI、新执行者可以按同一套规则推进项目。

## 1. Epic 机制

Epic 是 Huayan 的项目级执行单元，不等同于单个功能点。

V1.1.0.0 当前采用 4 个主 Epic：

| Epic | 文档 | 目标 |
|---|---|---|
| DataFlow | `docs/epics/epic-v1.1-dataflow.md` | 建立 Binding/DataFlow 最小闭环 |
| EventFlow | `docs/epics/epic-v1.1-eventflow.md` | 建立 Action/EventFlow 最小闭环 |
| Industrial UI | `docs/epics/epic-v1.1-industrial-ui.md` | 建立工业设计系统和模型可视化表达 |
| CI Governance | `docs/epics/epic-v1.1-ci-governance.md` | 建立 CI、GUI 验收、执行者治理 |

Epic 推进顺序：

```text
PRD / Roadmap
  → Design / Handoff
  → Architecture Skeleton
  → Minimum Runtime Loop
  → UI Integration
  → Samples / Verification
  → Closeout
```

## 2. 执行者 Owner 制

每个 Epic、PR、任务必须有 Owner。

| Owner | 负责内容 |
|---|---|
| PM Owner | 版本边界、PRD、Epic 拆分、验收口径 |
| UI/UX Owner | 设计语言、页面结构、状态机、交互说明 |
| Trae Owner | 代码实现、QML/C++/CMake、验证脚本 |
| DeepSeek Owner | 架构审查、PR 复核、CI/headless 治理 |
| 项目负责人 | 合并判断、Issue 关闭、发布节奏 |

Owner 规则：

- 一个 PR 必须有明确 Owner。
- Owner 不等于唯一执行者，但必须对交付质量负责。
- Owner 变更必须在 PR 或 Epic 文档中说明。
- AI 执行者必须遵守 Project Brain 和本执行系统。

## 3. PR 批处理机制

PR 应按“可审查批次”组织，而不是按聊天长度组织。

推荐批次：

| 批次 | 内容 | 示例 |
|---|---|---|
| Docs Batch | 只改文档 | PRD、Roadmap、治理规则 |
| Design Batch | 只改设计说明或轻量原型 | HIFI handoff、状态机设计 |
| Skeleton Batch | 只搭骨架 | RuntimeGraph、ActionExecutor skeleton |
| Feature Batch | 完成一个最小闭环 | DataFlow UI + 保存 + Runtime 消费 |
| Verification Batch | 验证脚本和验收报告 | CI、GUI、package 验证 |

规则：

- 一个 PR 只做一个批次目标。
- 不在 docs PR 中夹带代码。
- 不在功能 PR 中夹带大范围规划文档。
- 不在 GUI PR 中夹带无关重构。
- 已合并 PR 不追加修改，使用 follow-up PR。

## 4. CI / GUI 验收分工

### 4.1 CI 负责

- 路径分类。
- docs-only 文档检查。
- qml-only 轻量构建。
- shared-core / default 双平台构建。
- runtime / release 全流水线。
- 基础 smoke 或单元测试。

### 4.2 GUI 宿主机验收负责

CI 不能替代 GUI 真实体验。

涉及以下内容必须做宿主机验收：

- Designer 启动和首屏。
- Inspector / Binding UI / Action UI。
- Runtime 无参数启动。
- Runtime `--project` 启动。
- install/package 解压运行。
- QML import、Qt DLL、platform plugin、resources。
- 样例工程可视化加载。

### 4.3 PASS / FAIL / SKIP

| 状态 | 定义 |
|---|---|
| PASS | 已执行并满足验收标准 |
| FAIL | 已执行但不满足标准 |
| SKIP | 当前环境不具备执行条件，必须说明原因，不等于 PASS |

禁止：

- CI 未完成时声明 success。
- 把 SKIP 写成 PASS。
- headless 挂起。
- 用 headless 替代 GUI 宿主机验收。

## 5. 分支生命周期

```text
从最新 main 创建分支
  → 提交限定范围变更
  → 创建 PR
  → 等 CI
  → 如需 GUI 验收则补充宿主机结果
  → 审查
  → 合并 / 修改 / 关闭
```

分支规则：

- 分支必须基于最新 main。
- PR 合并前 behind 必须为 0，除非负责人明确允许。
- rebase 后可 force push，但只允许保留本任务范围内变更。
- 不允许直接推 main。
- 不允许长期堆积多个无关任务。

## 6. 交付格式模板

每次任务完成必须回复：

```text
- 分支：<branch>
- commit：<head sha>
- PR：#<number>
- CI 结论：success / failure / in_progress / queued / skipped
- ahead/behind：ahead <n> / behind <n>
- changed files：
  - <file>
- git status：clean / not clean
```

如果 CI 未完成，必须写 `in_progress` 或 `queued`，不得写 success。

## 7. 新聊天接手流程

新聊天窗口、新 AI、新执行者接手时，按此顺序：

1. 阅读 `docs/archive/developer/new-chat-handoff.md`。
2. 阅读 `docs/project-brain/current-state.md`。
3. 阅读 `docs/project-brain/technical-baseline.md`。
4. 阅读当前任务关联 Epic。
5. 读取当前 PR / Issue / 分支状态。
6. 判断是否允许改仓库。
7. 判断是否需要 PR、CI、GUI 验收。
8. 执行任务。
9. 按交付格式输出结果。

## 8. 项目执行系统文件地图

```text
docs/project-brain/
  vision.md
  technical-baseline.md
  current-state.md
  ai-executor-rules.md

docs/epics/
  epic-v1.1-dataflow.md
  epic-v1.1-eventflow.md
  epic-v1.1-industrial-ui.md
  epic-v1.1-ci-governance.md

docs/archive/developer/
  project-operating-system.md
  new-chat-handoff.md
```
