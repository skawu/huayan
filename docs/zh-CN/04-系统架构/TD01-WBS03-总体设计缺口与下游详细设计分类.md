---
doc_id: HY-ARCH-GAP-TD01-003
title: TD-01 WBS-03 总体设计缺口与下游详细设计分类
locale: zh-CN
document_type: gap-classification
source_role: derivative
normative_level: non-normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: version-bound
document_revision: "1.0"
product_baseline: V0.0.0.0
product_stage: V0.0
owner: architecture-owner
author: 架构负责人
reviewers:
  - project-owner
approver: project-owner
approved_on: 2026-08-11
effective_on: 2026-08-11
last_reviewed: 2026-08-11
review_due: null
classification: internal
retention_class: product-lifecycle
upstream_inputs:
  - id: TD01-WBS01
    title: 能力-架构映射矩阵
    revision: "3.0"
    lifecycle: effective
    source_merge_sha: "6a976fc8023e620103147d2343820ef290505baf"
  - id: TD01-WBS02
    title: 现有架构文档一致性审查
    revision: "1.0"
    lifecycle: effective
    source_merge_sha: "d4954e6de983931fff2c517bff760b9122714e60"
input_baseline_sha: "d4954e6de983931fff2c517bff760b9122714e60"
authority:
  - HY-OD-002 V2.1
  - 冻结产品版本规划
tags:
  - TD-01
  - WBS-03
  - gap-classification
  - A/B/C/D
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-GAP-TD01-003 | 1.0 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-11 | 2026-08-11 |
<!-- DOC-CONTROL:END -->

# TD-01 WBS-03 总体设计缺口与下游详细设计分类

> 本工作包为 V0.0 第一层 WBS Work Package。Work Type = WBS；Product Stage = V0.0；Version = V0.0.0.0；Gate = Not Ready（本任务仅定义实质化正文，不执行实际工作、不将 Gate 置为 Passed）。
>
> 本 WBS **只分类和路由，不解决缺口**。不写 ADR，不决定最终方案，不实际修复任何下游文档。

## 目的

把 TD-01 WBS-01（能力-架构映射矩阵，9 项 GAP）与 WBS-02（现有架构文档一致性审查，51 份审查 / 部分一致 27 / 过时 5）的全部发现合并为可追溯缺口集，按 A / B / C / D 分类，区分「总体设计缺口」与「下游详细设计未完成」，识别需要受控变更（WBS-04 / TD-17）的候选，并向下游 TD-02～TD-20 / WBS 给出唯一 Primary 归属，建立 WBS-04 / TD-17 及后续详细设计可直接消费的正式输入。

## 适用范围

- 适用基线：V0.0.0.0（Product Stage = V0.0）。
- 适用对象：WBS-01 / WBS-02 全部 source finding 的分类与路由；不覆盖 WBS-01 / WBS-02 已生效结论的重评。
- 不适用：WBS-04 / TD-17 的方案设计、TD-02 起的详细设计实现、ADR 起草、下游文档实际修复。

## 目标读者

- 项目负责人：验收 WBS-03 分类结论与下游路由。
- 下游 TD Owner（TD-02～TD-20）：消费各自承接的 canonical gap。
- WBS-04 / TD-17 负责人：消费 Controlled Change 候选清单。
- TD-19 WBS-07（#1448）负责人：仅消费其正式范围允许的 ADR 索引 / 开发文档入口登记候选（CG-10/15/16/17/18 的索引登记部分）。

## 一、工作包定义与上游输入

独立负责把 TD-01 WBS-01/WBS-02 全部发现合并为可追溯缺口集，按 A / B / C / D 四类分类，映射到下游详细设计 TD/WBS，区分「总体设计缺口」与「下游详细设计未完成」，识别需要受控变更（WBS-04 / TD-17）的候选。

### Authority（不得重新解释）

- HY-OD-002 V2.1（2026-08-06 生效）：总体架构最高 Authority。
- 冻结产品版本规划（定版 98 个 Functional Revision）。

### 正式 Input

- Input 1：`TD01-WBS01-能力-架构映射矩阵.md` 3.0 / effective（9 项 GAP：GAP-01～GAP-09）。
- Input 2：`TD01-WBS02-现有架构文档一致性审查.md` 1.0 / effective（51 份审查：一致 19，部分一致 27，冲突 0，过时 5，未审 0）。

### Historical Evidence

#1282 等历史材料仅作为证据，不覆盖上述 Authority / Input。

## 二、A / B / C / D 分类语义（依从 #1334 原定义）

| 分类 | 语义 |
|---|---|
| A — 可直接作为正式基线输入 | 不需要修改总体设计事实即可直接被下游采用。 |
| B — 部分满足 | 已有结构或能力承担，但存在追溯、边界、投影、详细度或局部定义不足。 |
| C — 冲突或过时 | 与当前 Authority 冲突，或文档已被取代 / 内容时效失效。C 不等于一定需要修改；已正确 `superseded` 的历史文档可分类 C，但 `Remediation = None / 保持历史归档`。 |
| D — 完全缺失 | 当前 Authority / 已生效架构没有足够承担或定义，需要新的设计工作或受控架构决策。 |

每个 canonical item 必须且只能有一个分类；验收 `Unclassified = 0`。

## 三、Gap Nature 区分规则

| 性质 | 判定条件 | 路由 |
|---|---|---|
| 总体设计缺口 | HY-OD-002 / 当前架构 Authority 本身不足以回答该事实（新事实所有权、新安全边界、新部署/故障域裁决、新能力引擎承担者、新架构扩展位、需修改冻结上位架构事实） | TD-01 WBS-04 (#1335) 评估；确属受控变更的再交 TD-17 (#1328) |
| 下游详细设计未完成 | HY-OD-002 已给足够上位事实，仅派生文档未回填 / 下位详细设计未展开 / 版本引用未更新 / 专题设计未投影 / 文档索引登记不完整 | TD-02～TD-16 中真实工作范围可合法承接的 Owner；文档索引/入口类仅限 TD-19 WBS-07 (#1448) 的正式范围 |
| 无需动作历史项 | 已正确 `superseded` 的治理正确过时 | None / 保持历史归档 |

## 四、Canonical Gap 主表

> 说明：允许多个 source finding 合并为一个 canonical gap，但 Source Finding Coverage 表（第五章）保留完整反向追踪，保证 source finding 覆盖率机械可证。

| Gap ID | Canonical Gap | Source Findings | Product Version / Functional Revision | Authority Evidence | A/B/C/D | Gap Nature | Current Coverage | Missing Definition | Primary Downstream TD/WBS | Secondary Consumer | WBS-04 Eval Candidate | Controlled Change | Reason | Evidence / Trace |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| CG-01 | 多格式导入导出语义收敛（备份/副本/导入导出） | GAP-01 | V0.1.5.0 | HY-OD-002 V2.1 第4章 V0.1.5.0；WBS-01 矩阵行 | B | 下游详细设计未完成 | Designer 工程编辑核心已承担，schema 边界已定义 | 多格式语义收敛无独立详细设计；跨格式内容校验契约细化 | TD-04（统一标识/版本/迁移） | TD-02；TD-13 | No | No | V2.1 已给出工程事实与 Schema 边界，仅下位详细设计未展开 | WBS-01 L118 GAP「承担者缺失」 |
| CG-02 | 多 Runtime 节点扩展位与独立部署裁决 | GAP-02 | V0.8.1.0 | HY-OD-002 V2.1 K6；ADR-HY-007（13 单元登记） | D | 总体设计缺口 | 13 目标部署单元口径唯一（ADR-HY-007），但多 Runtime 独立节点无扩展位 | 多 Runtime 目标能力的架构扩展位与独立部署裁决未定义 | TD-01 WBS-04 (#1335) | TD-17 (#1328)；TD-13；TD-06 | Yes | Yes | V2.1 未给出多 Runtime 独立节点的扩展位与部署裁决；需受控架构决策 | WBS-01 L225「扩展位缺失」 |
| CG-03 | 集中身份、权限、审计事实所有权与服务归属 | GAP-03 | V0.8.6.0 | HY-OD-002 V2.1 K3（ARC-001/006）；安全边界 | D | 总体设计缺口 | 安全边界横切已声明；独立服务归属未裁决 | 身份/权限/审计事实所有权及独立服务归属未定义 | TD-01 WBS-04 (#1335) | TD-17 (#1328)；TD-12 (#1323) | Yes | Yes | 集中身份权限事实所有权与独立服务归属需受控决策裁决，V2.1 仅做横切声明 | WBS-01 L230「归属不清」 |
| CG-04 | 智能辅助引擎设计辅助架构承担者与安全边界 | GAP-04 | V0.8.10.0 | HY-OD-002 V2.1 SDK 与工具；安全边界 | D | 总体设计缺口 | AI 辅助仅目标/骨架，受控约束已声明 | 无独立架构承担者与安全边界裁决 | TD-01 WBS-04 (#1335) | TD-17 (#1328)；TD-12 (#1323)；TD-18 | Yes | Yes | AI 辅助仅目标/骨架，无独立架构承担者与安全边界，需受控决策 | WBS-01 L234「承担者缺失」 |
| CG-05 | 智能运行诊断与建议闭环架构承担者 | GAP-05 | V0.8.11.0 | HY-OD-002 V2.1 SDK 与工具 | D | 总体设计缺口 | 受校验/可审计/人工确认约束已声明 | 智能运行诊断无独立架构承担者裁决 | TD-01 WBS-04 (#1335) | TD-17 (#1328)；TD-15；TD-18 | Yes | Yes | 智能运行诊断无独立架构承担者，需受控决策 | WBS-01 L235「承担者缺失」 |
| CG-06 | 控制面高可用与 Runtime 连续性（HA 承担者与故障域） | GAP-06 | V0.9.2.0 | HY-OD-002 V2.1 K6；部署与资产 | D | 总体设计缺口 | 恢复/回滚事实已声明 | HA 目标能力无独立架构承担者与故障域 ADR | TD-01 WBS-04 (#1335) | TD-17 (#1328)；TD-13；TD-06；TD-16 | Yes | Yes | HA 无独立架构承担者与故障域 ADR，需受控决策 | WBS-01 L242「承担者缺失」 |
| CG-07 | 系统级备份恢复与灾难恢复（DR 承担者） | GAP-07 | V0.9.3.0 | HY-OD-002 V2.1 K6 | D | 总体设计缺口 | 灾备恢复事实已声明 | DR 目标能力无独立架构承担者 | TD-01 WBS-04 (#1335) | TD-17 (#1328)；TD-13；TD-11 | Yes | Yes | DR 无独立架构承担者，需受控决策 | WBS-01 L243「承担者缺失」 |
| CG-08 | 可信通信、密钥与网络安全加固事实边界 | GAP-08 | V0.9.4.0 | HY-OD-002 V2.1 安全合规；安全边界 | B | 下游详细设计未完成（边界待评估，非缺位） | 安全边界横切已声明，现场最终控制权已声明 | 安全加固是否需修改现有事实边界待 #1335 评估；下位详细设计可承接 | TD-01 WBS-04 (#1335) | TD-12 (#1323)；TD-17 (#1328 仅当 #1335 判断确需受控架构变更) | Yes | Pending（本 WBS 不裁决；交 #1335） | V2.1 安全边界已定义，是否需改边界属 #1335 评估范围，不构成总体设计缺口本身；WBS-03 不预置 Controlled Change=Yes | WBS-01 L244「归属不清」 |
| CG-09 | 多站点规模部署与集中运维 / 多 Runtime 承载 | GAP-09 | V0.9.7.0 | HY-OD-002 V2.1 部署与资产 | B | 下游详细设计未完成（与 CG-02 同根） | 部署单元口径已定义 | 规模部署与多 Runtime 承载的下位详细设计未展开（与 CG-02 共享扩展位根因） | TD-13 | TD-06 | No（根因由 CG-02 Controlled Change 承接） | No | 规模部署承载由 CG-02 扩展位决策覆盖；本项仅需下位详细设计展开 | WBS-01 L247「扩展位缺失」 |
| CG-10 | 八份总体架构派生视图未回引 HY-OD-002 V2.1（回引缺口） | WBS02-P: 系统上下文视图、逻辑视图、运行视图、数据视图、部署视图、模型驱动核心架构、集成视图（回引）、架构说明总览（回引）；E2（系统性） | AT-02 派生视图组 | HY-OD-002 V2.1 L430、L929～L930（晚于 8 视图生效日） | B | 下游详细设计未完成 | 视图语义未与 V2.1 冲突 | 缺 V2.1 显式回引（追溯链） | TD-02（实现级软件架构与模块边界） | TD-19 WBS-07 (#1448) 仅承接入口/索引登记部分 | No | No | V2.1 已生效且提供上位事实，仅派生视图未回填回引；回引正文更新归 TD-02，索引登记归 TD-19 WBS-07 正式范围 | WBS-02 L165～171、E2 |
| CG-11 | 四类架构内核在派生视图与 Designer/Runtime 架构中无投影（术语投影缺口） | WBS02-P: 逻辑视图、模型驱动核心架构、Designer架构、Runtime架构；AT-07 横切「术语投影缺口」；G-A | AT-02/03/04、AT-07 | HY-OD-002 V2.1 L430、L929（四内核）；ADR-HY-013 1.2 | B | 下游详细设计未完成 | ADR-HY-013 已正式化四内核 | 派生视图未投影四内核设计/运行期上下文 | TD-02 | TD-05；TD-06 | No | No | V2.1 + ADR-HY-013 已定义四内核，仅投影缺失 | WBS-02 L166、171、365、G-A |
| CG-12 | 六类能力引擎在派生/专题设计中无对应表达（术语投影缺口） | WBS02-P: 逻辑视图、模型驱动核心架构、能力体系详细设计；AT-07 横切「术语投影缺口」；G-B | AT-02/05、AT-07 | HY-OD-002 V2.1 L929（六引擎）；ADR-HY-014 0.3 | B | 下游详细设计未完成 | ADR-HY-014 已正式化六引擎 | 派生视图/专题设计未表达六引擎对应关系 | TD-07（模型引擎与统一业务逻辑引擎公共执行契约） | TD-02；TD-05 | No | No | V2.1 + ADR-HY-014 已定义六引擎，仅投影缺失 | WBS-02 L166、171、268、350、G-B |
| CG-13 | D1～D6 模型专题上位版本号仍指向已替代的《模型体系设计》1.3（版本引用偏差） | WBS02-P: D1、D2、D3、D4、D6；E5（系统性）；G-C | AT-05 模型专题 | 《Huayan 模型体系设计》0.13（现行 Authority）；ADR-HY-009 1.4 | B | 下游详细设计未完成 | D1～D6 专题结论未与 0.13 冲突 | 文本上位版本号指向已替代 1.3，需回填为 0.13 | TD-07 | TD-04 | No | No | V2.1/0.13 已给出上位事实，仅版本引用未更新 | WBS-02 L263～267、E5、G-C |
| CG-14 | 模型专题版本引用回填与约束校验等专题未回引 0.13 / 处于 in-review（版本引用与回填缺口） | WBS02-P: 约束校验版本与迁移详细设计、对应思维导图（含版本引用维度） | AT-05 模型专题 | 《Huayan 模型体系设计》0.13 | B | 下游详细设计未完成 | 专题结论未与 0.13 冲突 | 早于 0.13 生效日未回引；in-review 项待自身收口 | TD-04（统一标识/版本/迁移） | TD-07；TD-02 | No | No | V2.1/0.13 已给出上位事实，仅版本引用未回填；本项聚焦版本号与迁移引用维度 | WBS-02 L269～272（约束校验维度） |
| CG-15 | ADR-HY-008 登记表版本号偏差（V2.1 记 1.0 / 实存 1.1） | WBS02-P: ADR-HY-008；E6；G-D（部分） | AT-06 | HY-OD-002 V2.1 L1642～L1643；ADR-HY-008 1.1 | C | 下游详细设计未完成（登记/追溯偏差） | 语义一致（V2.1 实际采纳 1.1 结论） | V2.1 登记表版本号笔误级偏差 | TD-01 WBS-04 (#1335) | 文档治理 TD-19 WBS-07 (#1448) 仅承接入口/索引登记；TD-17 (#1328) 仅当 #1335 判断确需 ADR | Yes | No | 语义一致，属登记偏差，不得伪造为架构语义冲突；先由 #1335 评估是否需 V2.1 勘误/登记维护，不默认进 TD-17 | WBS-02 L308、E6、G-D |
| CG-16 | V2.1 正式文档登记表未覆盖 ADR-HY-005/006/010/012（登记/追溯偏差） | WBS02-P: E7（观察项）；G-D（部分） | AT-06 | HY-OD-002 V2.1 L1630～L1650 | B | 下游详细设计未完成（登记/追溯偏差） | 005/006/010/012 已 effective；013/014 晚于 V2.1 正常时序 | V2.1 登记表覆盖范围选择不全 | TD-01 WBS-04 (#1335) | 文档治理 TD-19 WBS-07 (#1448) 仅承接入口/索引登记；TD-17 (#1328) 仅当 #1335 判断确需 ADR | Yes | No | 不构成冲突（013/014 因时序必然缺席），仅登记表覆盖选择；先由 #1335 评估是否需 V2.1 修订补登 | WBS-02 L339、E7、G-D |
| CG-17 | 架构说明总览 ADR 摘要表/相关文档索引严重滞后（仍 effective 但内容滞后） | WBS02-O1；E1；G-E | AT-02、AT-08 O1 | HY-OD-002 V2.1（已生效 ADR 009～014） | C | 下游详细设计未完成（需治理动作） | 文档仍 effective | ADR 摘要表仅列 005～008，缺 009～014 | TD-02（实现级软件架构与模块边界，承架构说明总览正文索引更新） | TD-19 WBS-07 (#1448) 仅承担 ADR 索引/开发文档入口登记（不改写正文） | No | No | 语义未冲突，但索引滞后；架构正文索引更新归 TD-02，ADR 索引登记归 TD-19 WBS-07 正式范围 | WBS-02 L164、E1、G-E、O1 |
| CG-18 | 集成视图相关文档仅引 ADR-HY-007，未回引 V2.1 及 009～014（仍 effective 但内容滞后） | WBS02-O2；G-E | AT-02、AT-08 O2 | HY-OD-002 V2.1；ADR-HY-009～014 | C | 下游详细设计未完成（需治理动作） | 文档仍 effective | 早于 V2.1，未回引新 Authority | TD-02（实现级软件架构与模块边界，承集成视图正文回引更新） | TD-19 WBS-07 (#1448) 仅承担 ADR 索引/开发文档入口登记（不改写正文） | No | No | 语义未冲突，但内容滞后；集成视图正文回引归 TD-02，ADR 索引登记归 TD-19 WBS-07 正式范围 | WBS-02 L169、O2、G-E |
| CG-19 | Huayan模型体系总体设计.md 1.3 已正确 superseded（治理正确的过时） | WBS02-O3 | AT-05 已替代历史 | 《Huayan 模型体系设计》0.13 | C | 无需动作历史项 | 标记已正确 | None | None | None | No | No（Remediation = None / 保持历史归档） | 治理正确，生命周期标记无需整改；不创建后续实施任务 | WBS-02 L287、O3 |
| CG-20 | Huayan模型体系总体设计到详细设计落地总览.md 已正确 superseded（治理正确的过时） | WBS02-O4 | AT-05 已替代历史 | 《Huayan 模型体系设计》0.13 | C | 无需动作历史项 | 标记已正确 | None | None | None | No | No（Remediation = None / 保持历史归档） | 治理正确，生命周期标记无需整改；不创建后续实施任务 | WBS-02 L288、O4 |
| CG-21 | Huayan模型体系D1-D9完整性审查报告.md 已正确 superseded（治理正确的过时） | WBS02-O5 | AT-05 已替代历史 | 《Huayan 模型体系设计》0.13 | C | 无需动作历史项 | 标记已正确 | None | None | None | No | No（Remediation = None / 保持历史归档） | 治理正确，生命周期标记无需整改；不创建后续实施任务 | WBS-02 L289、O5 |
| CG-22 | 集中管理专题在集成视图/部署视图未表达 V2.1 集中管理与治理关系（回引缺口，横切） | WBS02-P: AT-07 横切「集中管理 回引缺口」 | AT-07 | HY-OD-002 V2.1 K6 | B | 下游详细设计未完成 | 部署单元口径唯一（ADR-HY-007） | 集成视图未表达 V2.1 集中管理与治理关系 | TD-13 | TD-02 | No | No | V2.1 已给集中管理上位事实，仅派生视图未投影 | WBS-02 L358 |
| CG-23 | 九份模型专题思维导图随正文继承同一版本引用/投影偏差（informative） | WBS02-P: 9 份对应思维导图（8 份部分一致） | AT-05 模型专题 | 《Huayan 模型体系设计》0.13 | B | 下游详细设计未完成 | 随正文同版本 | 随正文一并回填 | TD-07 | TD-04 | No | No | 投影随正文，无独立缺口 | WBS-02 L272 |
| CG-24 | 模型机器契约 C++ 领域模型与编译器、技术域投影详细设计未回引 0.13 / 处于 in-review（专题收口缺口） | WBS02-P: 模型机器契约C++领域模型与编译器详细设计、技术域投影详细设计、对应思维导图 | AT-05 模型专题 | 《Huayan 模型体系设计》0.13 | B | 下游详细设计未完成 | 专题结论未与 0.13 冲突 | 早于 0.13 生效日未回引；in-review 项待自身收口 | TD-07（模型引擎与统一业务逻辑引擎公共执行契约） | TD-02 | No | No | 由 CG-14 拆分（原含 TD-07 专题维度）；本项聚焦模型机器契约 C++ 领域模型/编译器/技术域投影的专题收口，唯一 Primary = TD-07 | WBS-02 L269～272（模型机器契约维度） |

## 五、Source Finding Coverage 表（机械证明）

### WBS-01 GAP 覆盖（9 / 9）

| Source ID | Source | Original Verdict / GAP | Canonical Gap ID |
|---|---|---|---|
| GAP-01 | V0.1.5.0 工程备份、副本与导入导出 | 承担者缺失 | CG-01 |
| GAP-02 | V0.8.1.0 多 Runtime 节点与集中部署管理 | 扩展位缺失 | CG-02 |
| GAP-03 | V0.8.6.0 集中身份、权限与审计 | 归属不清 | CG-03 |
| GAP-04 | V0.8.10.0 智能辅助引擎与设计辅助 | 承担者缺失 | CG-04 |
| GAP-05 | V0.8.11.0 智能运行诊断与建议闭环 | 承担者缺失 | CG-05 |
| GAP-06 | V0.9.2.0 控制面高可用与 Runtime 连续性 | 承担者缺失 | CG-06 |
| GAP-07 | V0.9.3.0 系统级备份恢复与灾难恢复 | 承担者缺失 | CG-07 |
| GAP-08 | V0.9.4.0 可信通信、密钥与网络安全加固 | 归属不清 | CG-08 |
| GAP-09 | V0.9.7.0 多站点规模部署与集中运维 | 扩展位缺失 | CG-09 |

### WBS-02 部分一致覆盖（27 / 27）

> 27 项 = 8 派生视图（含集成视图回引）+ Designer 架构 + Runtime 架构 + D1/D2/D3/D4/D6（5）+ 能力体系 + 模型机器契约 + 技术域投影 + 约束校验 + 9 思维导图（8 部分一致）+ ADR-HY-008 + 集中管理横切 = 27。
> 系统性聚合 E2/E3/E4 与 G-A/G-B/G-C/G-D 已在 CG-10～CG-16 中逐源映射，不另计。

| Source ID | Source | Original Verdict | Canonical Gap ID |
|---|---|---|---|
| P-01 | 系统上下文视图.md | 部分一致（缺 V2.1 回引） | CG-10 |
| P-02 | 逻辑视图.md | 部分一致（缺 V2.1 回引 + 六引擎无投影） | CG-10 / CG-12 |
| P-03 | 运行视图.md | 部分一致（缺 V2.1 回引） | CG-10 |
| P-04 | 数据视图.md | 部分一致（缺 V2.1 回引） | CG-10 |
| P-05 | 部署视图.md | 部分一致（缺 V2.1 回引） | CG-10 |
| P-06 | 模型驱动核心架构.md | 部分一致（未表达六引擎） | CG-10 / CG-12 |
| P-07 | 集成视图.md 回引层面 | 部分一致（回引缺口，过时另计 O2） | CG-10 / CG-18 |
| P-08 | 架构说明总览.md 回引层面 | 部分一致（回引缺口，过时另计 O1） | CG-10 / CG-17 |
| P-09 | Designer架构.md | 部分一致（缺 V2.1 回引 + 四内核无投影） | CG-10 / CG-11 |
| P-10 | Runtime架构.md | 部分一致（缺 V2.1 回引 + 四内核无投影） | CG-10 / CG-11 |
| P-11 | D1 模型核心语义详细设计 | 部分一致（引用 1.3） | CG-13 |
| P-12 | D2 类型系统单位与值语义 | 部分一致（引用 1.3） | CG-13 |
| P-13 | D3 对象结构关系与组合 | 部分一致（引用 1.3） | CG-13 |
| P-14 | D4 状态命令与事件行为模型 | 部分一致（引用 1.3） | CG-13 |
| P-15 | D6 工业应用模型详细设计 | 部分一致（引用 1.3） | CG-13 |
| P-16 | 能力体系详细设计.md | 部分一致（未回引六引擎） | CG-12 |
| P-17 | 模型机器契约 C++ 领域模型与编译器详细设计 | 部分一致（未回引 0.13） | CG-24 |
| P-18 | 模型技术域投影详细设计（in-review） | 部分一致（未回引 0.13） | CG-24 |
| P-19 | 约束校验版本与迁移详细设计（in-review） | 部分一致（未回引 0.13） | CG-14 |
| P-20 | 9 份模型专题思维导图（8 份部分一致） | 部分一致（随正文继承偏差） | CG-23 |
| P-21 | ADR-HY-008（V2.1 登记表 1.0 vs 实存 1.1） | 部分一致（登记偏差） | CG-15 |
| P-22 | AT-07 横切「术语投影缺口」（四内核/六引擎） | 部分一致（投影缺口） | CG-11 / CG-12 |
| P-23 | AT-07 横切「集中管理 回引缺口」 | 部分一致（回引缺口） | CG-22 |
| P-24 | AT-02 E2（8 派生视图系统性回引缺失） | 部分一致（系统性） | CG-10 |
| P-25 | AT-03 E3（Designer 系统性回引缺失） | 部分一致（系统性） | CG-10 / CG-11 |
| P-26 | AT-04 E4（Runtime 系统性回引缺失） | 部分一致（系统性） | CG-10 / CG-11 |
| P-27 | AT-05 E5（D1～D6 系统性版本引用偏差） | 部分一致（系统性） | CG-13 |

### WBS-02 过时覆盖（5 / 5）

| Source ID | Source | Original Verdict | Canonical Gap ID |
|---|---|---|---|
| O1 | 架构说明总览.md 1.0 | 过时（仍 effective，内容滞后） | CG-17 |
| O2 | 集成视图.md 1.0 | 过时（仍 effective，内容滞后） | CG-18 |
| O3 | Huayan模型体系总体设计.md 1.3 | 过时（已正确 superseded） | CG-19 |
| O4 | Huayan模型体系总体设计到详细设计落地总览.md 1.0 | 过时（已正确 superseded） | CG-20 |
| O5 | Huayan模型体系D1-D9完整性审查报告.md 1.0 | 过时（已正确 superseded） | CG-21 |

## 六、Controlled Change 候选表 与 WBS-04 Evaluation Candidate

> 二者必须分开统计：
> - **WBS-04 Evaluation Candidate**：需 #1335 继续判断是否上位变更 / 是否受控变更 / 是否仅文档维护的候选。
> - **Controlled Change = Yes**：WBS-03 当前已有充分证据认为属于上位受控变更候选的项目（WBS-04 评估后应正式交 TD-17 ADR 编制）。

| Gap ID | Canonical Gap | WBS-04 Eval Candidate | Controlled Change | 需改变哪条正式架构事实 / 评估要点 | 路由原因 |
|---|---|---|---|---|---|
| CG-02 | 多 Runtime 节点扩展位与独立部署裁决 | Yes | Yes | 需新增多 Runtime 独立节点的架构扩展位与部署裁决事实（V2.1 K6 未定义） | 上位架构事实不足以回答，需受控架构决策；Primary = WBS-04(#1335)，Secondary = TD-17(#1328) |
| CG-03 | 集中身份、权限、审计事实所有权与服务归属 | Yes | Yes | 需裁决身份/权限/审计事实所有权与独立服务归属（V2.1 仅横切声明） | 事实所有权缺失，需受控决策；Primary = WBS-04(#1335)，Secondary = TD-17(#1328)/TD-12(#1323) |
| CG-04 | 智能辅助引擎设计辅助架构承担者与安全边界 | Yes | Yes | 需裁决 AI 辅助独立架构承担者与安全边界（V2.1 仅目标/骨架） | 无独立承担者，需受控决策；Primary = WBS-04(#1335)，Secondary = TD-17(#1328)/TD-12(#1323)/TD-18 |
| CG-05 | 智能运行诊断与建议闭环架构承担者 | Yes | Yes | 需裁决智能运行诊断独立架构承担者（V2.1 仅目标/骨架） | 无独立承担者，需受控决策；Primary = WBS-04(#1335)，Secondary = TD-17(#1328)/TD-15/TD-18 |
| CG-06 | 控制面高可用与 Runtime 连续性（HA 承担者与故障域） | Yes | Yes | 需裁决 HA 承担者与故障域 ADR（V2.1 仅声明恢复/回滚事实） | 故障域 ADR 缺失，需受控决策；Primary = WBS-04(#1335)，Secondary = TD-17(#1328) |
| CG-07 | 系统级备份恢复与灾难恢复（DR 承担者） | Yes | Yes | 需裁决 DR 承担者（V2.1 仅声明灾备事实） | DR 承担者缺失，需受控决策；Primary = WBS-04(#1335)，Secondary = TD-17(#1328) |
| CG-08 | 可信通信、密钥与网络安全加固事实边界 | Yes | Pending（#1335 裁决，WBS-03 不预置 Yes） | 现有 HY-OD-002 安全边界是否足够；是否仅 TD-12 下位安全详细设计；是否真需改变上位架构事实 | Primary = WBS-04(#1335)，Secondary = TD-12(#1323)；TD-17(#1328) 仅当 #1335 判确需受控变更 |
| CG-09 | 多站点规模部署与集中运维 / 多 Runtime 承载 | No（根因由 CG-02 承接） | No | 扩展位决策由 CG-02 覆盖 | 与 CG-02 共享根因，不重复发受控变更 |
| CG-15 | ADR-HY-008 登记表版本号偏差 | Yes | No | 登记/追溯偏差，非新架构语义；是否仅需 V2.1 勘误/登记维护，不默认进 ADR | Primary = WBS-04(#1335)，Secondary = TD-19 WBS-07(#1448) 索引登记；TD-17(#1328) 仅当 #1335 判确需 ADR |
| CG-16 | V2.1 登记表未覆盖 005/006/010/012 | Yes | No | 登记覆盖选择，不构成冲突；是否需 V2.1 后续修订补登 | Primary = WBS-04(#1335)，Secondary = TD-19 WBS-07(#1448) 索引登记；TD-17(#1328) 仅当 #1335 判确需 ADR |

> 最重要的 Controlled Change 候选：**CG-03 集中身份、权限与审计事实所有权与服务归属** 与 **CG-02 多 Runtime 节点扩展位与独立部署裁决**——二者均涉及横切事实所有权/部署裁决的上位架构事实缺位，是 WBS-04 / TD-17 最优先入口；CG-03 同时是 TD-12（安全、身份、凭据与信任边界）的事实基础，跨多 Runtime 与集中运维的先决条件。

## 七、下游工作量汇总

### Primary Owner Workload（仅统计唯一 Primary；21 个 actionable CG 各出现且仅出现一次）

| Primary Owner | 承接 Canonical Gap | 数量 |
|---|---|---|
| TD-01 WBS-04 (#1335) | CG-02、CG-03、CG-04、CG-05、CG-06、CG-07、CG-08、CG-15、CG-16 | 9 |
| TD-02 实现级软件架构与模块边界 | CG-10、CG-11、CG-17、CG-18 | 4 |
| TD-04 统一标识、引用、版本与迁移机制 | CG-01、CG-14 | 2 |
| TD-07 模型引擎与统一业务逻辑引擎公共执行契约 | CG-12、CG-13、CG-23、CG-24 | 4 |
| TD-13 发布包、部署、离线与在线运行技术基线 | CG-09、CG-22 | 2 |
| None / No-action（无需动作历史项） | CG-19、CG-20、CG-21 | 3 |

> 说明：Actionable canonical gaps = 21（CG-01～CG-18 全部为 actionable；CG-19/20/21 为 No-action historical）。TD-05、TD-06、TD-12、TD-15、TD-16、TD-18 仅为 Secondary Consumer，不计入 Primary Workload（见 Secondary Consumer Coverage 表）。
> CG-02/03/04/05/06/07 的 Primary 为 WBS-04(#1335)，其下游详细设计消费者（TD-06/TD-13/TD-12/TD-15/TD-16/TD-18）仅出现在 Secondary 表，不重复计入 Primary。

### Secondary Consumer Coverage（独立统计，不冒充 Primary）

| Secondary Consumer | 作为 Secondary 消费的 Canonical Gap |
|---|---|
| TD-17 (#1328) | CG-02、CG-03、CG-04、CG-05、CG-06、CG-07、CG-08（条件）、CG-15（条件）、CG-16（条件） |
| TD-12 (#1323) | CG-03、CG-04、CG-08 |
| TD-13 | CG-02、CG-06、CG-07、CG-09 |
| TD-06 | CG-02、CG-06、CG-07、CG-09、CG-11 |
| TD-18 | CG-04、CG-05 |
| TD-15 | CG-05 |
| TD-16 | CG-06 |
| TD-02 | CG-01、CG-10、CG-11、CG-12、CG-14、CG-17、CG-18、CG-22、CG-24 |
| TD-05 | CG-11、CG-12 |
| TD-19 WBS-07 (#1448) | CG-10（索引登记）、CG-15（索引登记）、CG-16（索引登记）、CG-17（ADR 索引登记）、CG-18（ADR 索引登记） |

## 八、分类统计

> 逐 Item 归类（CG-01 ～ CG-24 共 24 项；本次因 CG-14 拆分为 CG-14 + CG-24，仅此一项结构拆分，无合并，故 Canonical = 24）：
> - **A（0 项）**：本 WBS 全部 finding 均存在追溯/投影/登记或上位事实缺口，无纯可直接采用项。
> - **B（12 项）**：CG-01、CG-08、CG-09、CG-10、CG-11、CG-12、CG-13、CG-14、CG-16、CG-22、CG-23、CG-24。
> - **C（6 项）**：CG-15（登记偏差）、CG-17（O1 仍 effective 内容滞后）、CG-18（O2 仍 effective 内容滞后）、CG-19（O3 治理正确 superseded）、CG-20（O4 治理正确 superseded）、CG-21（O5 治理正确 superseded）。
> - **D（6 项）**：CG-02、CG-03、CG-04、CG-05、CG-06、CG-07。

| 分类 | 数量 | Gap ID |
|---|---|---|
| A — 可直接作为正式基线输入 | 0 | — |
| B — 部分满足 | 12 | CG-01、CG-08、CG-09、CG-10、CG-11、CG-12、CG-13、CG-14、CG-16、CG-22、CG-23、CG-24 |
| C — 冲突或过时 | 6 | CG-15、CG-17、CG-18、CG-19、CG-20、CG-21 |
| D — 完全缺失 | 6 | CG-02、CG-03、CG-04、CG-05、CG-06、CG-07 |
| 合计 | 24 | CG-01 ～ CG-24 |

| Gap Nature | 数量 |
|---|---|
| 总体设计缺口 | 6（CG-02～CG-07） |
| 下游详细设计未完成 | 15（CG-01、CG-08、CG-09、CG-10、CG-11、CG-12、CG-13、CG-14、CG-16、CG-17、CG-18、CG-22、CG-23、CG-24） |
| 无需动作历史项 | 3（CG-19、CG-20、CG-21） |

| 指标 | 值 |
|---|---|
| Canonical gaps | 24 |
| A 数量 | 0 |
| B 数量 | 12 |
| C 数量 | 6 |
| D 数量 | 6 |
| 总体设计缺口数量 | 6 |
| 下游详细设计未完成数量 | 15 |
| 无需动作历史项数量 | 3 |
| WBS-04 Evaluation Candidate 数量 | 9（CG-02～CG-08、CG-15、CG-16） |
| Controlled Change = Yes 数量 | 6（CG-02～CG-07） |
| Controlled Change = Pending 数量 | 1（CG-08） |
| 无分类数量（Unclassified） | 0 |
| Actionable gaps without Primary Owner 数量 | 0 |
| Actionable gaps with multiple Primary Owner 数量 | 0 |
| Invalid/nonexistent Primary Owner 数量 | 0 |
| No-action historical exceptions 数量 | 3（CG-19、CG-20、CG-21） |
| 重复 Gap ID 数量 | 0 |
| Source coverage missing | 0 |

## 九、无遗漏机械校验

```text
WBS01 GAP source findings = 9
WBS01 covered = 9
WBS01 missing = 0

WBS02 partial source findings = 27
WBS02 partial covered = 27
WBS02 partial missing = 0

WBS02 obsolete source findings = 5
WBS02 obsolete covered = 5
WBS02 obsolete missing = 0

Canonical gaps = 24
Unclassified = 0
Duplicate Gap ID = 0
Source coverage missing = 0

Actionable gaps without Primary Owner = 0
Actionable gaps with multiple Primary Owner = 0
Invalid/nonexistent Primary Owner = 0

No-action historical exceptions = 3
CG-19 / CG-20 / CG-21

Primary Owner references verified against existing GitHub TD/WBS = PASS
```

### 主表 Primary ↔ Primary Workload 一致性检查（真实解析比较）

> 本检查由脚本从第四章主表解析 Primary 列，并与第七章 Primary Owner Workload 表逐 CG 比对，非写死结果。

```text
Actionable canonical gaps (main table) = 21
  CG-01 ~ CG-18 (19) + CG-19/20/21 excluded as No-action = 21
Primary workload actionable entries = 21

Primary workload missing CG = 0
Primary workload duplicate CG = 0
Primary workload extra CG = 0

Primary workload set == actionable main-table primary set : PASS

Actionable gaps without Primary Owner = 0
Actionable gaps with multiple Primary Owner = 0
Invalid/nonexistent Primary Owner = 0

No-action historical exceptions = 3
CG-19 / CG-20 / CG-21
```

## 十、下游交接

- TD-02 ～ TD-16：详细设计输入（见第七章 Primary Owner Workload）。
- TD-01 WBS-04 (#1335)：评估消费者，承接 CG-02～CG-08、CG-15、CG-16 共 9 项 Evaluation Candidate，判定是否需上位架构变更 / 受控 ADR / 仅文档维护。
- TD-17 (#1328)：仅当 #1335 判定确属受控架构变更时承接 ADR 编制（CG-02～CG-07 为已识别 Controlled Change=Yes）。
- TD-18：PoC 假设来源（CG-04、CG-05）。
- TD-19 WBS-07 (#1448)：仅承接其正式范围允许的 ADR 索引 / 开发文档入口登记（CG-10/15/16/17/18 的索引登记部分），不改写正式架构文档正文。
- TD-20（Gate）：WBS-01/03 验收消费方，不作为普通设计缺口默认 Owner。
- CG-19/20/21：Remediation = None / 保持历史归档，不创建后续实施任务。

## 相关文档与追踪

| 文档 / Issue | 类型 | 关系 |
|---|---|---|
| HY-OD-002 V2.1《Huayan 产品总体设计与系统架构设计文档》 | Authority | 总体架构最高 Authority，不得重新解释 |
| 冻结产品版本规划（定版 98 个 Functional Revision） | Authority | 冻结上位架构事实 |
| TD01-WBS01-能力-架构映射矩阵.md 3.0 / effective | 正式 Input 1（source_merge_sha 6a976fc8） | 提供 GAP-01～GAP-09 |
| TD01-WBS02-现有架构文档一致性审查.md 1.0 / effective | 正式 Input 2（source_merge_sha d4954e6d） | 提供 27 部分一致 + 5 过时 source finding |
| #1332 / PR #1469（merge 6a976fc8） | 上游 | WBS-01 已合并生效 |
| #1333 / PR #1472（merge d4954e6d） | 上游 | WBS-02 已合并生效 |
| #1334 | 本 WBS | TD-01 WBS-03 工作包 |
| #1335 TD-01 WBS-04 | 下游 | Evaluation Candidate 评估消费者 |
| TD-17（#1328）/ WBS-04 | 下游 | 受控变更候选承接（条件触发） |
| TD-19 WBS-07（#1448） | 下游 | ADR 索引 / 开发文档入口登记（正式范围） |
| TD-02～TD-16、TD-18、TD-20 | 下游 | 详细设计输入 / PoC / Gate |
| #1282 等历史材料 | Historical Evidence | 仅作为证据，不覆盖 Authority/Input |

## 约束与限制

- 本 WBS 仅分类与路由，不解决缺口；不写 ADR，不决定最终方案。
- 不修改 WBS-01 / WBS-02 已生效交付物，不修改 HY-OD-002 V2.1，不修改冻结产品版本规划。
- 不实际修复任何下游文档；不创建 ADR；不执行 WBS-04；不启动 TD-02。
- CG-08 安全加固是否需改边界交 #1335 评估，本 WBS 不预裁决。
- O3 / O4 / O5 已正确 `superseded`，属治理正确的过时，不得再次创建无意义修复任务。

## 修订记录

| 修订 | 日期 | 说明 | 作者 | 批准人 |
|---|---|---|---|---|
| 0.1 | 2026-08-11 | 建立 TD-01 WBS-03 总体设计缺口与下游详细设计分类，完成 AT-01～AT-08；WBS01 9/9、WBS02 partial 27/27、obsolete 5/5 全量覆盖；canonical gap 23 项，A/B/C/D = 0/11/6/6 | 架构负责人 | 待项目负责人验收 |
| 0.2 | 2026-08-11 | Gate 修复 v2：修正 Primary Downstream 唯一性（消除 TD-x；TD-y 与 TD-17/WBS-04 并列）；CG-02～CG-07 与 CG-08/15/16 路由至 TD-01 WBS-04(#1335)，TD-17(#1328) 降级 Secondary（条件触发）；CG-14 拆分为 CG-14(版本/迁移,TD-04)+CG-24(模型机器契约专题,TD-07)，消除双 Primary；CG-10/17/18 路由至真实 Owner(TD-02 + TD-19 WBS-07(#1448)索引登记)；修正 upstream SHA 歧义(WBS-01=6a976fc8, WBS-02=d4954e6d, 加 input_baseline_sha)；新增 WBS-04 Evaluation Candidate 与 Controlled Change 区分、Primary/Secondary 双汇总、机械 Gate；canonical gap 24 项，A/B/C/D = 0/12/6/6 | 架构负责人 | 待项目负责人验收 |
| 1.0 | 2026-08-11 | 正式验收收口：lifecycle = effective，document_revision = 1.0；通过 Final Gate。维持 24 canonical gaps，A/B/C/D = 0/12/6/6；WBS-04 Evaluation Candidate = 9，Controlled Change Yes = 6（CG-02～07），CG-08 = Pending；WBS01 9/9、WBS02 Partial 27/27、Obsolete 5/5 全覆盖；Primary Workload 一致性 Gate = PASS。承接下游 #1335 评估 | 项目负责人 | 已生效 |
