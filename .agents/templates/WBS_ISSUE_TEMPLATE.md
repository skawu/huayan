# [WBS] <TD/Parent> WBS-<NN> <名称>

> 本 Issue 为 WBS Work Package。Work Type = WBS；Product Stage / Version / Area / Priority / Risk / Gate 等 Project 字段必须根据其 Parent 和当前正式规划填写（本模板不固定任何版本或阶段）。Gate = Not Ready（定义正文不执行实际工作、不将 Gate 置为 Passed）。

## 工作包定义

<!-- 用一段明确文字回答：这个 WBS 独立负责解决什么问题？禁止使用“产出一个可验收结果”等泛化占位句。 -->

## Parent / Authority

- Parent：<!-- 父级 Issue（TD / Feature / Design Baseline）编号与标题 -->
- Authority：<!-- 当前正式、生效的权威事实（如 HY-OD-002、已生效 ADR、定版规划、对应 TD 目标） -->

## Existing Artifact Coverage

<!-- 对既有成果按两个维度说明：资产角色（Authority / Input / Historical Evidence / Existing Implementation）+ 覆盖判断（Fully Covers / Partially Covers / Conflicts-Obsolete / Missing）。明确“已有实现/历史证据 不等于 当前权威/已完成”。 -->

## 上游输入与权威事实

<!-- 明确列出本 WBS 实际需要使用的输入：上位文档、对应 TD、已生效 ADR、已有 Schema、已有实现、相关 Issue/PR、其他前置 WBS。区分 Authority / Input / Historical Evidence / Existing Implementation。 -->

## 本工作包必须回答的关键问题

<!-- 针对该 WBS 列出真正必须解决的问题，来源于所属 TD 与当前架构，不得凭空增加产品范围。 -->

## 工作范围

<!-- 明确这个 WBS 做什么，必须能够与同 TD 的其他 WBS 清晰区分。 -->

## 明确不做

<!-- 明确哪些相邻问题归属于其他 WBS / TD。重点防止 TD-17 与领域 TD 重复、TD-18 PoC 与正式工程实现重复、TD-20 Gate 与前面 TD 重复实施、TD-19 工程骨架与功能开发混淆。 -->

## 交付物

<!-- 写出具体交付物：详细设计章节 / 契约 / Schema / 状态机 / 接口定义 / 对比矩阵 / ADR / PoC / 测试设计或测试基线 / 构建基线 / 文档类交付物 / 工程基线。禁止只写“工作包结果”。注意：如果候选工作项的唯一职责是证据收集、准入判断或 Pass/Block Decision，应停止创建 WBS，并按 `Work Type = Gate` 处理（WBS ≠ Gate）。 -->

## 独立验收判据

<!-- 回答：怎样客观判断这个 WBS 已完成？必须可检查。禁止只用“在 TD 门禁中复核”作为唯一验收判据。TD Gate 是第二层验收，不替代 WBS 自身验收。 -->

## 下游交接

<!-- 明确该 WBS 输出被哪个 WBS / TD / ADR / PoC / 工程骨架 / Gate 消费。 -->

## 依赖

<!-- 前置 / 可并行 / 后继 / 被哪些后续 WBS 使用。 -->

## 边界判定

<!-- 从四类中选一：KEEP / MERGE_CANDIDATE / SPLIT_CANDIDATE / DEMOTE_TO_TASK_CANDIDATE，并说明理由。 -->

结构分类：

理由：

## Project 字段

- Work Type = WBS
- Product Stage = <阶段>
- Version = <版本>
- Area = <继承所属 TD>
- Priority = <继承所属 TD，必要时降低>
- Risk = <按工作包判断>
- Gate = Not Ready
- Start Date / Target Date = 留空
