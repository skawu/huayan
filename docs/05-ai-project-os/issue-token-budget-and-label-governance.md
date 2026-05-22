# Huayan Open Issue Token-Budget And Label Governance

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-22
> Pair: N/A (governance working draft)
> Source Issue: #467

## 1. 目标与背景

本文件用于建立 Huayan open Issue 的最小可审计标签治理基线，解决以下问题：

- open Issue 普遍缺少 `token-budget`。
- 少量新 Issue 仍混用旧标签，例如 `type-feature`。
- 一批遗留 open Issue 带有 `needs-version-remap` / `needs-roadmap-remap`，不能在未复核前直接批量补标签。
- `token-budget` 需要服务于 intake、模型选择、执行成本控制和任务分流，但不能替代 `priority`。

本批只做三件事：

1. 盘点当前 open Issues。
2. 固化标签与 `token-budget` 规则。
3. 给出后续分批补齐计划。

本批不批量改标签，不关闭 Issue，不执行业务 Issue，不处理 `#468`。

## 2. Token-Budget 判定规则

`token-budget` 用于描述任务的上下文规模和推理成本预期，不表示业务优先级。

| Budget | 适用范围 | 典型任务 |
|---|---|---|
| `S` | 单文件、单 README、branch-cleanup、短治理说明、单条 GitHub 元数据修正 | branch cleanup、README 修订、规则补充、短盘点 |
| `M` | 单目录文档迁移、小功能、小修复、单脚本补充、局部设计入口 | docs phase 迁移、单模块功能入口、单类缺陷修复 |
| `L` | 多模块联动、发布/安全/架构复核、跨目录治理、完整链路或闭环任务 | release gate、安全基线、架构治理、smoke 回归 |
| `XL` | 跨阶段重构、全仓治理、跨 Runtime/协议/架构层的大型工作 | 全仓治理、跨阶段平台重构 |

补充规则：

- `branch-cleanup` 默认 `S`。
- `type:docs` 与 `type:governance` 不自动等于 `S`，仍需按范围判断；但短规则、短盘点、收口类任务通常可先判为 `S`。
- 带有“最小闭环”“完整链路”“发布”“安全”“架构”“全量复核”等字样的任务，默认不低于 `L`。
- 旧标签、旧 roadmap、版本重映射中的历史 Issue，可以先给出建议值，但落标签前仍需 PO 代理分批复核。

## 3. Issue 标准标签维度

每个可执行 open Issue 至少应具备以下四类规范标签：

| 维度 | 格式 | 说明 |
|---|---|---|
| Priority | `priority:P0` / `priority:P1` / `priority:P2` | 业务与治理优先级 |
| Type | `type:*` | 任务类别，例如 `type:docs` / `type:feature` / `type:governance` |
| Area | `area:*` | 所属领域，例如 `area:runtime` / `area:governance` |
| Target | `target:*` | 目标版本或默认技术预览基线 |

`token-budget` 是额外维度，不替代上述四类标签。

## 4. 遗留标签处理原则

### 4.1 规范标签优先

Huayan 当前规范标签以冒号风格为准，例如：

- `type:feature`
- `type:bug`
- `type:docs`
- `priority:P0`
- `area:runtime`
- `target:V0.1.0.0`

### 4.2 旧标签不长期并存

以下旧标签不应继续新增：

- `type-feature`
- `type-bug`
- 裸 `P0`
- 裸 `governance`
- 裸 `roadmap`

处理原则：

- 新 Issue 一律使用规范标签。
- 遗留 open Issue 不做一次性全量清洗。
- 仅在分批治理时，将旧标签映射到规范标签后再删除旧标签。

### 4.3 Remap 标签先保留

以下标签表示该 Issue 仍有治理债务，不能简单当成“标签已齐全”：

- `needs-version-remap`
- `needs-roadmap-remap`

带有这些标签的 Issue，可以先给出建议 `token-budget`，但在版本/路线图重映射前不应直接进入“批量自动补齐”队列。

## 5. 新 Issue Intake 必填项

新 Issue intake 最少应包含：

1. 明确目标与验收标准。
2. `priority`、`type`、`area`、`target` 四类标签齐全。
3. `token-budget` 在 intake 时同步判定。
4. 若需要 Owner Gate，应在正文或评论中明确。
5. 若不是 Atomic Task，应在 GitHub 中标明拆分或阻塞原因。

建议 intake 顺序：

1. 先补四类规范标签。
2. 再补 `token-budget`。
3. 最后判断是否需要 `needs-owner-decision`、`needs-version-remap` 等治理标签。

## 6. Open Issue 盘点方法

本批盘点方法：

1. 从 GitHub 读取当前全部 open Issues。
2. 逐项检查 `priority` / `type` / `area` / `target` 是否缺失。
3. 识别旧标签与 remap 标签。
4. 为每个 Issue 给出建议 `token-budget`。
5. 将建议动作分为：
   - `token-budget-add`
   - `label-fix`
   - `needs-po-triage`

盘点字段基线：

| 字段 | 说明 |
|---|---|
| Issue | 编号 |
| Title | 标题 |
| Existing labels | 现有标签 |
| Missing label dimensions | 缺失哪些规范维度 |
| Suggested token-budget | `S` / `M` / `L` / `XL` / `unknown` |
| Suggested action | `keep` / `label-fix` / `token-budget-add` / `needs-po-triage` |
| Notes | 旧标签、remap、Owner Gate 或人工判断说明 |

## 7. 当前盘点结果摘要

盘点时点：2026-05-22  
覆盖范围：当前 GitHub open Issues，共 `171` 个。

### 7.1 总体统计

| 统计项 | 数量 |
|---|---|
| Open Issues | 171 |
| 建议直接补 `token-budget` | 129 |
| 建议先做 `label-fix` | 37 |
| 建议 `needs-po-triage` | 5 |
| 建议 `S` | 64 |
| 建议 `M` | 50 |
| 建议 `L` | 55 |
| 建议 `XL` | 0 |
| 建议 `unknown` | 2 |
| 遗留 `type-feature` / `type-bug` | 5 |
| 带 `needs-version-remap` | 37 |
| 带 `needs-roadmap-remap` | 13 |

### 7.2 结构性结论

- 当前主要缺口不是四类规范标签，而是 `token-budget`。
- 明显缺失四类规范标签的 open Issue 只有 5 个，而且都混用了旧 `type-feature`。
- 37 个 open Issue 已具备四类规范标签，但仍带有 `needs-version-remap`，应先按治理批次处理，不宜直接批量补 `token-budget`。
- 只有 2 个 Issue 的 `token-budget` 暂时无法可靠自动建议，需要人工判断。

## 8. 例外清单

### 8.1 `needs-po-triage` 清单

这 5 个 Issue 同时存在旧标签或四类规范标签缺失，必须先由 PO 代理裁决映射关系：

| Issue | Title | Existing labels | Missing label dimensions | Suggested token-budget | Suggested action | Notes |
|---|---|---|---|---|---|---|
| `#474` | 【V0.1】【P1】新增 V0.1 本地验证脚本与发布前检查入口 | `type-feature` | `priority, type, area, target` | `M` | `needs-po-triage` | legacy type label |
| `#473` | 【V0.1】【P0】将示例工程纳入 Runtime smoke 回归验证 | `type-feature` | `priority, type, area, target` | `L` | `needs-po-triage` | legacy type label |
| `#472` | 【V0.1】【P0】新增最小示例工程用于 Runtime/Designer 验证 | `type-feature` | `priority, type, area, target` | `M` | `needs-po-triage` | legacy type label |
| `#416` | 【功能开发】【P0】【V0.1.0.0】Designer Offline / Online 配置边界最小入口 | `type-feature` | `priority, type, area, target` | `M` | `needs-po-triage` | legacy type label |
| `#415` | 【功能开发】【P0】【V0.1.0.0】Tag Value Metadata 与 Stale 显示契约 | `type-feature` | `priority, type, area, target` | `unknown` | `needs-po-triage` | legacy type label; token-budget needs manual judgment |

### 8.2 `label-fix` 代表清单

这类 Issue 的四类规范标签表面齐全，但仍带 `needs-version-remap` 或 `needs-roadmap-remap`，建议单独开治理批次处理：

| Issue | Title | Existing labels | Missing label dimensions | Suggested token-budget | Suggested action | Notes |
|---|---|---|---|---|---|---|
| `#210` | 【治理规范】【P0】【V0.0.0.1】清理 Roadmap 污染与旧版本叙事 | `priority:P0, area:governance, type:governance, needs-version-remap, target:V0.0.0.1, type:fix` | `none` | `S` | `label-fix` | needs version remap |
| `#209` | 【治理规范】【P0】【V0.0.0.1】清理批量创建的乱码 Roadmap Issue | `priority:P0, area:governance, type:governance, needs-version-remap, target:V0.0.0.1, type:fix` | `none` | `S` | `label-fix` | needs version remap |
| `#142` | 【路线图】【P0】【V0.0.0.1】批量创建 V1.1 / V1.2 Roadmap Issue 并建立 Roadmap 任务池 | `priority:P0, type:governance, area:product, needs-version-remap, target:V0.0.0.1` | `none` | `L` | `label-fix` | needs version remap |
| `#141` | 【任务池】【P1】【V0.0.0.1】建立 Huayan 任务池草案 | `priority:P0, type:product, area:product, needs-version-remap, target:V0.0.0.1` | `none` | `L` | `label-fix` | needs version remap |
| `#140` | 【工程模型】【P1】【V0.0.0.1】补充 ProjectDocument 关于 Action 与 Binding 的设计模型 | `type:feature, priority:P1, area:runtime, roadmap, needs-roadmap-remap, needs-version-remap, target:V0.0.0.1` | `none` | `M` | `label-fix` | needs version remap; needs roadmap remap |
| `#139` | 【工程模型】【P1】【V0.0.0.1】补充 OPC UA 工程模型 | `type:feature, priority:P1, area:runtime, roadmap, needs-roadmap-remap, needs-version-remap, target:V0.0.0.1` | `none` | `M` | `label-fix` | needs version remap; needs roadmap remap |
| `#138` | 【工程模型】【P1】【V0.0.0.1】补充 Modbus 工程模型 | `type:feature, priority:P1, area:runtime, roadmap, needs-roadmap-remap, needs-version-remap, target:V0.0.0.1` | `none` | `M` | `label-fix` | needs version remap; needs roadmap remap |
| `#137` | 【工程校验】【P1】【V0.0.0.1】建立工程模型交叉校验 | `type:feature, priority:P1, area:runtime, roadmap, needs-roadmap-remap, needs-version-remap, target:V0.0.0.1` | `none` | `M` | `label-fix` | needs version remap; needs roadmap remap |
| `#136` | 【工程模型】【P1】【V0.0.0.1】完善 ProjectDocument 模型关联与约束 | `type:feature, priority:P1, area:runtime, roadmap, needs-roadmap-remap, needs-version-remap, target:V0.0.0.1` | `none` | `M` | `label-fix` | needs version remap; needs roadmap remap |
| `#135` | 【数据流】【P1】【V0.0.0.1】深化 DataFlow 绑定引擎设计 | `type:feature, priority:P1, area:runtime, roadmap, needs-roadmap-remap, needs-version-remap, target:V0.0.0.1` | `none` | `M` | `label-fix` | needs version remap; needs roadmap remap |

其余 `label-fix` Issue 与上表同类，总量 `37` 个，建议单独按 remap 批次处理，而不是与 `token-budget` 补齐混批。

### 8.3 `token-budget-add` 代表清单

这类 Issue 的四类规范标签已经完整，且未命中 remap 债务，可优先进入纯 `token-budget` 补齐批次：

| Issue | Title | Existing labels | Missing label dimensions | Suggested token-budget | Suggested action | Notes |
|---|---|---|---|---|---|---|
| `#468` | 【仓库治理】【P1】清理 worker 本地分支堆积与本地工作区卫生 | `priority:P1, type:governance, target:V0.0.0.1, area:process` | `none` | `S` | `token-budget-add` | none |
| `#467` | 【AI协作】【P1】补齐 open Issue token-budget 与标签治理 | `priority:P1, type:governance, target:V0.0.0.1, area:ai-project-os` | `none` | `S` | `token-budget-add` | none |
| `#466` | 【AI协作】【P0】建立 worker profiles 与 skills 基线 | `priority:P0, type:governance, target:V0.0.0.1, area:ai-project-os` | `none` | `S` | `token-budget-add` | none |
| `#465` | 【AI协作】【P0】全量复核 opencode 初始化反馈并建立 worker profile / skills 治理方案 | `priority:P0, type:governance, target:V0.0.0.1, area:ai-project-os` | `none` | `L` | `token-budget-add` | none |
| `#457` | 【文档重构】【P0】Phase C-2 拆分迁移 docs/product 旧产品目录 | `priority:P0, type:docs, area:governance, target:V0.0.0.1` | `none` | `M` | `token-budget-add` | none |
| `#425` | 【构建质量】【P2】【V0.1.0.0】ProjectFileReader 空 JSON 对象验证缺陷 | `area:runtime, priority:P2, target:V0.1.0.0, type:fix` | `none` | `M` | `token-budget-add` | none |

## 9. 批量补齐策略

原则：先规则，后分批，不一股脑改。

建议批次：

1. `Batch A`: 仅对 `token-budget-add` 队列补 `token-budget`。
   - 目标：129 个标签规范完整、无 remap 债务的 open Issues。
   - 风险：低。
2. `Batch B`: 仅处理 `label-fix` 队列。
   - 目标：37 个带 `needs-version-remap` / `needs-roadmap-remap` 的遗留 open Issues。
   - 风险：中。
3. `Batch C`: 仅处理 `needs-po-triage` 队列。
   - 目标：5 个仍使用旧 `type-feature` 的 open Issues。
   - 风险：高于前两批，因为需要 PO 代理先裁定映射关系。

不建议的做法：

- 在一个批次里同时做 remap、旧标签迁移和 `token-budget` 补齐。
- 在未裁定 `type-feature` 映射前直接替换旧标签。
- 把 `token-budget` 当作 `priority` 的替代物。

## 10. 风险与 Owner Gate 条件

以下情况应触发 Owner Gate 或至少 PO 代理复核：

- Issue 同时存在旧标签与规范标签冲突。
- `needs-version-remap` / `needs-roadmap-remap` 的去留影响版本路线叙事。
- `token-budget` 需要从 `L` 升到 `XL`，或任务标题与实际范围明显不一致。
- 多个标签维度同时缺失且无法从当前 Issue 文本直接判断。
- 需要统一替换一批历史标签时。

## 11. 本批结论

- 当前 open Issue 治理的主缺口是 `token-budget`，不是四类规范标签的普遍缺失。
- 可以先开“纯 `token-budget` 补齐批次”，覆盖 `129` 个规范标签完整、无 remap 债务的 open Issues。
- 需要单独开“remap / label-fix”批次处理 `37` 个历史遗留 open Issues。
- `#472`、`#473`、`#474`、`#416`、`#415` 需要 PO 代理先裁定旧 `type-feature` 的规范映射，再进入补齐队列。
