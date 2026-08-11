---
doc_id: HY-ARCH-GAP-TD01-004
title: TD-01 WBS-04 架构变更候选与 ADR 待办
locale: zh-CN
document_type: evaluation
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
  - id: TD01-WBS03
    title: 总体设计缺口与下游详细设计分类
    revision: "1.0"
    lifecycle: effective
    source_merge_sha: "db19144f57fd880b205db9a99523f1c0a7c0716f"
  - id: HY-OD-002
    title: 产品总体设计与系统架构设计文档
    revision: "V2.1"
    lifecycle: effective
  - id: ADR-HY-005-014
    title: 已生效 ADR 集
    lifecycle: effective
authority:
  - HY-OD-002 V2.1
  - 已生效 ADR-HY-005～014
tags:
  - TD-01
  - WBS-04
  - architecture-change-candidate
  - evaluation
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-GAP-TD01-004 | 1.0 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-11 | 2026-08-11 |
<!-- DOC-CONTROL:END -->

# TD-01 WBS-04 架构变更候选与 ADR 待办

> 本工作包为 V0.0 第一层 WBS Work Package。Work Type = WBS；Product Stage = V0.0；Version = V0.0.0.0。
> 本 WBS **只评估候选是否真的需要改变上位架构事实，并形成 ADR 待办 / Owner 决策队列**；不执行任何架构变更、不修改 HY-OD-002、不修改现有 effective ADR、不创建最终 ADR。

## 目的

承接 WBS-03 1.0（effective）识别的 9 个 WBS-04 Evaluation Candidate，逐项完成：
（1）当前 Authority 已定义什么；（2）当前缺失的究竟是什么；（3）缺失性质判定；
（4）不改 HY-OD-002 是否仍可完整设计实现；（5）若必须改变改哪条 Authority；
（6）对 V0.2～V0.6 / V0.7～V1.0 影响；（7）变更代价；（8）替代方案；（9）是否需新 ADR。

最终为每个 Candidate 给出唯一 Evaluation Verdict，并据此形成 ADR Todo 与 Owner Decision Queue。

## 适用范围

- 输入：WBS-03 1.0 effective（merge `db19144f`）；HY-OD-002 V2.1；已生效 ADR-HY-005～014。
- 评估对象：CG-02、CG-03、CG-04、CG-05、CG-06、CG-07、CG-08、CG-15、CG-16 共 9 项。
- 边界：不执行架构变更；不修改 Authority/ADR；不创建最终 ADR。

## 目标读者

- 项目负责人 / 统筹负责人：消费 Verdict、ADR Todo 与 Owner Decision Queue 做裁决。
- TD-17（#1328）：仅当 Verdict = CHANGE_REQUIRED 时承接 ADR 编制。
- TD-02～TD-18 各详细设计 Owner：消费 EXISTING_EXTENSION_SUFFICIENT / DOWNSTREAM_DETAIL_SUFFICIENT 结论承接详细设计。

## 约束与限制

- 不得修改 HY-OD-002 V2.1、不得修改已生效 ADR、不得修改冻结产品版本规划。
- 不得在本 WBS 内直接批准任何架构变更；OWNER_DECISION_REQUIRED 项必须交 Owner Gate。
- 禁止自行分配 ADR-HY 编号（由现行 ADR 注册治理流程处理）。

## 五、候选清单（Candidate Inventory，9 / 9）

| # | Candidate | 来源 WBS-03 | 原分类 | 原 Controlled Change |
|---|---|---|---|---|
| 1 | CG-02 多 Runtime 节点扩展位与独立部署裁决 | CG-02 | D | Yes |
| 2 | CG-03 集中身份、权限、审计事实所有权与服务归属 | CG-03 | D | Yes |
| 3 | CG-04 智能辅助引擎设计辅助架构承担者与安全边界 | CG-04 | D | Yes |
| 4 | CG-05 智能运行诊断与建议闭环架构承担者 | CG-05 | D | Yes |
| 5 | CG-06 控制面高可用与 Runtime 连续性（HA 承担者与故障域） | CG-06 | D | Yes |
| 6 | CG-07 系统级备份恢复与灾难恢复（DR 承担者） | CG-07 | D | Yes |
| 7 | CG-08 可信通信、密钥与网络安全加固事实边界 | CG-08 | B | Pending |
| 8 | CG-15 ADR-HY-008 1.0/1.1 登记偏差 | CG-15 | C | No |
| 9 | CG-16 V2.1 正式文档登记表 ADR 覆盖偏差 | CG-16 | B | No |

## 六、Authority Evidence（逐项已读事实）

- **ADR-HY-007**：13 目标部署单元为唯一口径；成熟度独立记录；新拆分/归并若改变稳定责任、公开契约或独立部署身份必须新增 ADR。
- **逻辑视图**：明确"候选能力只有通过独立部署、数据所有权、隔离或故障域 ADR 后才能成为进程"；"本视图不批准 LogicService、业务逻辑独立进程或新的微服务"。
- **TD-06（#1317）**：明确要求"未来多 Runtime 集中管理所需但当前可为空实现的管理端口"。
- **TD-13（#1324）**：预留"V0.8 集中管理管理协议"。
- **TD-12（#1323）**：含本地用户身份、系统运行身份、服务身份、认证/授权端口（早期最小实现/后期集中身份扩展）、审计基础机制、密钥/凭据存储与签名扩展点、IPC/管理接口本地信任边界。
- **ADR-HY-014**：六类能力引擎体系与准入标准；智能辅助引擎原始 Candidate/Recommendation/Explanation 先保留为候选记录（Workspace/Knowledge/Audit 关联），不直接写入 ProjectDocument；监测诊断引擎不笼统拥有 Runtime/History/Audit 数据。能力引擎不预设独立进程/服务。
- **ADR-HY-013**：四类架构内核定义、边界、事实所有权已固化（1.2 effective）。
- **HY-OD-002 V2.1 K3/K6**：安全边界横切声明；13 目标部署单元；恢复/回滚/灾备事实已声明。
- **ADR-HY-008**：实际存在 1.1，V2.1 登记表记 1.0（语义一致）；ADR-HY-013/014 晚于 V2.1（时序正常）。

## 七、影响—代价—替代分析（全 9 项）

格式：Current Authority / Missing Fact / Verdict / Impact / Cost / Alt-A / Alt-B / Recommendation / ADR Needed / Owner Gate

### CG-02 多 Runtime 节点扩展位与独立部署裁决

- **Current Authority**：ADR-HY-007 登记 13 目标部署单元口径；逻辑视图规定候选能力需经独立部署/数据所有权/隔离/故障域 ADR 才成进程；TD-06 已要求"多 Runtime 集中管理空实现管理端口"；TD-13 预留"V0.8 集中管理管理协议"。
- **Missing Fact**：多 Runtime 独立节点的"部署裁决/编排策略"尚未在详细设计层落地，但**扩展位（管理端口、管理协议）已存在**。
- **Verdict**：`EXISTING_EXTENSION_SUFFICIENT`——现有 HY-OD-002/ADR 已给扩展位，无需改变上位架构，由 TD-06/TD-13 详细设计承接。
- **Impact**：Designer=N/A；Runtime=TD-06 管理端口实现；Package=TD-13 集中管理协议；部署=TD-13 多 Runtime 编排；安全=N/A；数据/运行事实所有权=N/A；V0.2～V0.6=受 V0.8 承载影响；V0.7～V1.0=规模部署由 CG-09 下游承接。
- **Cost**：低（详细设计工作量，无架构变更）。
- **Alt-A**：维持扩展位，TD-06/TD-13 落地下位设计（推荐）。
- **Alt-B**：提前拆分独立 Runtime 进程——需新 ADR，但当前无收益证据，违反逻辑视图"不批准独立进程"约束。
- **Recommendation**：不改 HY-OD-002；交 TD-06/TD-13 详细设计。
- **ADR Needed**：No。
- **Owner Gate**：No。

### CG-03 集中身份、权限、审计事实所有权与服务归属

- **Current Authority**：HY-OD-002 V2.1 K3 安全边界横切声明；TD-12 已含本地/系统/服务身份、认证授权端口、后期集中身份扩展、审计基础机制。
- **Missing Fact**：是否需"独立集中身份服务"的**架构事实所有权裁决**——TD-12 给了后期扩展点，但是否升级为独立服务归属属多方案决策。
- **Verdict**：`OWNER_DECISION_REQUIRED`（评估期）→ **`DOWNSTREAM_DETAIL_SUFFICIENT`（Owner 裁决后）**——Owner 裁决采用 Alt-A，不设独立集中身份服务，身份/权限/审计作为安全横切能力由 TD-12 内部下沉，仅作下位详细设计。
- **Impact**：Designer=N/A；Runtime=TD-12 服务身份表示；Package=N/A；部署=无独立服务；安全=TD-12 信任边界扩展；数据/运行事实所有权=身份/审计事实归属（TD-12 内部）；V0.2～V0.6=早期最小实现即可；V0.7～V1.0=集中身份扩展期（经受控决策进入）。
- **Cost**：低（TD-12 内部详细设计，无架构变更）。
- **Alt-A**：TD-12 内部扩展，不立独立服务（**Owner 选定**）。
- **Alt-B**：设立独立集中身份服务，需新 ADR 裁决事实所有权（未采纳）。
- **Recommendation**：执行 Alt-A；交 TD-12 内部详细设计承接。
- **ADR Needed**：No（Owner 裁决）。
- **Owner Gate**：Resolved。

### CG-04 智能辅助引擎设计辅助架构承担者与安全边界

- **Current Authority**：ADR-HY-014 六类能力引擎体系已含智能辅助引擎；候选/建议/审计关联机制已定义；不预设独立进程；受架构内核约束。
- **Missing Fact**：仅是下位安全边界与接入详细设计；能力引擎级扩展位已存在。
- **Verdict**：`DOWNSTREAM_DETAIL_SUFFICIENT`——"没有独立微服务"不等于"没有架构承担者"；智能辅助引擎已是 ADR-HY-014 定义的架构能力，缺的是 TD-12/TD-15/TD-18 下位设计。
- **Impact**：Designer=TD-05 编辑事务；Runtime=N/A；Package=N/A；部署=N/A；安全=TD-12 接入边界；数据/运行事实所有权=Workspace/Knowledge/Audit 候选关联（已定义）；V0.2～V0.6=引擎接入期；V0.7～V1.0=辅助能力增强。
- **Cost**：低（详细设计）。
- **Alt-A**：TD-12/TD-15/TD-18 落地下位设计（推荐）。
- **Alt-B**：拆独立 AI 服务——违反 ADR-HY-014 引擎不预设独立进程。
- **Recommendation**：不改 HY-OD-002；交 TD-12/15/18。
- **ADR Needed**：No。
- **Owner Gate**：No。

### CG-05 智能运行诊断与建议闭环架构承担者

- **Current Authority**：ADR-HY-014 监测诊断引擎已是六类引擎之一；Runtime 不拥有 Monitor/History/Audit 数据（ADR-HY-013）；闭环受校验/可审计/人工确认约束。
- **Missing Fact**：诊断建议闭环的下位设计（建议→人工确认→写入路径），架构承担者已由监测诊断引擎承担。
- **Verdict**：`DOWNSTREAM_DETAIL_SUFFICIENT`。
- **Impact**：Designer=TD-05；Runtime=monitor 投影；Package=N/A；部署=N/A；安全=TD-12 审计；数据/运行事实所有权=monitor/history/audit 已分明；V0.2～V0.6=诊断定义期；V0.7～V1.0=闭环增强。
- **Cost**：低。
- **Alt-A**：TD-15/TD-18 详细设计（推荐）。
- **Alt-B**：独立诊断服务——违反 ADR-HY-014。
- **Recommendation**：交 TD-15/18。
- **ADR Needed**：No。
- **Owner Gate**：No。

### CG-06 控制面高可用与 Runtime 连续性（HA 承担者与故障域）

- **Current Authority**：HY-OD-002 K6 已声明恢复/回滚事实；ADR-HY-007 部署单元口径；TD-06/TD-13/TD-16 负责生命周期/部署/测试。
- **Missing Fact**：是否需"现在冻结的故障域决策（上位）"还是 TD-06/13/16 可定义的详细设计。HA 目标能力已有上位事实，故障域划分可下位设计，但是否需上位故障域 ADR 属多方案。
- **Verdict**：`OWNER_DECISION_REQUIRED`（评估期）→ **`DOWNSTREAM_DETAIL_SUFFICIENT`（Owner 裁决后）**——Owner 裁决采用 Alt-A，不在 V0.0 冻结 HA 故障域上位 ADR，具体故障域/恢复链由 TD-06/TD-13/TD-16 详细设计。
- **Impact**：Designer=N/A；Runtime=TD-06 重启/恢复；Package=TD-13 部署冗余；部署=TD-13；安全=N/A；数据/运行事实所有权=恢复事实；V0.2～V0.6=单节点高可用；V0.7～V1.0=多节点 HA（详细设计承接）。
- **Cost**：低（详细设计，无上位 ADR）。
- **Alt-A**：TD-06/13/16 详细设计故障域（**Owner 选定**）。
- **Alt-B**：新增 HA 故障域 ADR 冻结上位事实（未采纳）。
- **Recommendation**：执行 Alt-A；交 TD-06/13/16 详细设计承接。
- **ADR Needed**：No（Owner 裁决）。
- **Owner Gate**：Resolved。

### CG-07 系统级备份恢复与灾难恢复（DR 承担者）

- **Current Authority**：HY-OD-002 灾备事实已声明；TD-11（#1322）持久化/备份恢复；TD-13 部署。
- **Missing Fact**：DR 承担者可由 TD-11/TD-13 详细设计承接；上位灾备事实已声明。
- **Verdict**：`DOWNSTREAM_DETAIL_SUFFICIENT`——无需新增上位架构事实。
- **Impact**：Designer=N/A；Runtime=N/A；Package=TD-13；部署=TD-13；安全=N/A；数据/运行事实所有权=TD-11 持久化；V0.2～V0.6=本地备份；V0.7～V1.0=异地 DR。
- **Cost**：低。
- **Alt-A**：TD-11/TD-13 详细设计（推荐）。
- **Alt-B**：独立 DR 服务——无收益证据。
- **Recommendation**：交 TD-11/13。
- **ADR Needed**：No。
- **Owner Gate**：No。

### CG-08 可信通信、密钥与网络安全加固事实边界

- **Current Authority**：HY-OD-002 安全合规边界；TD-12 信任边界、密钥/凭据存储、签名扩展点、IPC 本地信任边界。
- **Missing Fact**：V0.9.4 可信通信是否改变 Huayan 与 PLC/DCS/SIS 边界、现有信任边界、凭据/密钥所有权——TD-12 已覆盖下位机制。
- **Verdict**：`DOWNSTREAM_DETAIL_SUFFICIENT`——只需下位安全机制，不升级 Controlled Change。
- **Impact**：Designer=N/A；Runtime=TD-12；Package=N/A；部署=N/A；安全=TD-12 边界细化；数据/运行事实所有权=凭据归属（TD-12）；V0.2～V0.6=本地信任；V0.7～V1.0=网络加固。
- **Cost**：低。
- **Alt-A**：TD-12 下位安全详细设计（推荐）。
- **Alt-B**：改 HY-OD-002 安全边界——无证据需改。
- **Recommendation**：不改 HY-OD-002；交 TD-12。
- **ADR Needed**：No。
- **Owner Gate**：No。

### CG-15 ADR-HY-008 1.0/1.1 登记偏差

- **Current Authority**：ADR-HY-008 实际 1.1；V2.1 登记表记 1.0；语义已确认一致（采纳 1.1 结论）。
- **Missing Fact**：仅版本号登记笔误。
- **Verdict**：`DOCUMENT_CORRECTION_ONLY`。
- **Impact**：全部=N/A（仅登记维护）。
- **Cost**：极低（文档勘误）。
- **Alt-A**：V2.1 后续勘误补登 1.1（推荐）。
- **Alt-B**：新 ADR——禁止，语义一致不得造假冲突。
- **Recommendation**：文档勘误，不进 ADR。
- **ADR Needed**：No。
- **Owner Gate**：No。

### CG-16 V2.1 正式文档登记表 ADR 覆盖偏差

- **Current Authority**：ADR-HY-005/006/010/012 已 effective；013/014 晚于 V2.1（时序正常）；登记表覆盖为选择问题。
- **Missing Fact**：登记表覆盖范围不全，非架构冲突。
- **Verdict**：`DOCUMENT_CORRECTION_ONLY`。
- **Impact**：全部=N/A。
- **Cost**：极低。
- **Alt-A**：V2.1 后续修订补登（推荐）。
- **Alt-B**：新 ADR——禁止。
- **Recommendation**：文档维护，不进 ADR。
- **ADR Needed**：No。
- **Owner Gate**：No。

## 八、Evaluation Verdict 汇总

| Candidate | Verdict | ADR Needed | Owner Gate |
|---|---|---|---|
| CG-02 | EXISTING_EXTENSION_SUFFICIENT | No | No |
| CG-03 | DOWNSTREAM_DETAIL_SUFFICIENT（Owner 裁决后） | No | Resolved |
| CG-04 | DOWNSTREAM_DETAIL_SUFFICIENT | No | No |
| CG-05 | DOWNSTREAM_DETAIL_SUFFICIENT | No | No |
| CG-06 | DOWNSTREAM_DETAIL_SUFFICIENT（Owner 裁决后） | No | Resolved |
| CG-07 | DOWNSTREAM_DETAIL_SUFFICIENT | No | No |
| CG-08 | DOWNSTREAM_DETAIL_SUFFICIENT | No | No |
| CG-15 | DOCUMENT_CORRECTION_ONLY | No | No |
| CG-16 | DOCUMENT_CORRECTION_ONLY | No | No |

### Verdict 统计

| Verdict | 数量 | Candidate |
|---|---|---|
| CHANGE_REQUIRED | 0 | — |
| EXISTING_EXTENSION_SUFFICIENT | 1 | CG-02 |
| DOWNSTREAM_DETAIL_SUFFICIENT | 6 | CG-03、CG-04、CG-05、CG-06、CG-07、CG-08 |
| DOCUMENT_CORRECTION_ONLY | 2 | CG-15、CG-16 |
| OWNER_DECISION_REQUIRED | 0 | — |
| 合计 | 9 | 9/9 evaluated |

## 九、ADR Todo

> 规则：仅 Verdict = CHANGE_REQUIRED 进入正式 ADR Todo。
> 本 WBS 评估结论 **CHANGE_REQUIRED = 0**，故 ADR Todo 数量为 0。

| Candidate | Proposed ADR Topic | Existing Authority affected | Decision question | Required inputs | Downstream consumer | Priority |
|---|---|---|---|---|---|---|
| （无） | — | — | — | — | — | — |

注：CG-03、CG-06 原评估为 OWNER_DECISION_REQUIRED，Owner 裁决均已选 Alt-A，最终 Verdict = DOWNSTREAM_DETAIL_SUFFICIENT，ADR Needed = No；本 WBS 不预建任何 ADR Todo，CG-03/CG-06 原条件性 ADR 路由全部取消。

## 十、Owner Decision Queue

### ODQ-01：CG-03 集中身份、权限、审计事实所有权

- **问题**：是否需将"集中身份、权限、审计"升级为独立服务并确立架构事实所有权，还是仅在 TD-12 内部扩展（后期集中身份扩展点）？
- **推荐方案（Alt-A）**：TD-12 内部扩展，不立独立服务；早期最小实现，后期接集中身份。
- **备选方案（Alt-B）**：设立独立集中身份服务，需新 ADR 裁决事实所有权与服务归属。
- **关键取舍**：Alt-B 增加部署/运维复杂度与迁移成本，当前多站点现场需求未强制；Alt-A 收益/成本更优但需确认现场是否强制集中身份。
- **不决策影响**：TD-12 可按 Alt-A 先推进不阻塞；若后期强制集中身份再补 ADR，无架构返工风险（扩展点已预留）。

#### Owner Decision / Resolution（ODQ-01）

- **裁决**：采用 Alt-A，不设独立集中身份服务。身份、权限、审计继续作为安全横切能力，由 TD-12（#1323）负责下沉：本地用户身份、系统运行身份、服务身份、身份事实所有权、认证/授权端口、审计基础机制、集中身份后续接入契约。
- **约束**：不得仅因未来存在"集中身份"能力，就提前创建独立服务、新微服务、新部署单元或新上位 ADR；只有未来真实出现独立数据所有权、故障隔离、独立伸缩、独立安全域、独立部署/运维价值，才重新进入受控架构决策。
- **最终 Verdict**：`DOWNSTREAM_DETAIL_SUFFICIENT`；ADR Needed = No；Owner Gate = Resolved；Primary downstream = TD-12（#1323）。

### ODQ-02：CG-06 控制面 HA 故障域

- **问题**：HA 故障域是否需作为冻结的上位架构事实（新增 ADR），还是由 TD-06/TD-13/TD-16 详细设计定义即可？
- **推荐方案（Alt-A）**：TD-06/13/16 详细设计故障域与恢复链，不冻结上位事实。
- **备选方案（Alt-B）**：新增 HA 故障域 ADR 冻结上位架构事实。
- **关键取舍**：Alt-B 提前冻结可能限制后续多站点拓扑灵活性；Alt-A 保留扩展位。
- **不决策影响**：TD-06/13/16 可按 Alt-A 推进；跨多站点强 HA 场景再补 ADR。

#### Owner Decision / Resolution（ODQ-02）

- **裁决**：不在 V0.0 新增或冻结"HA 故障域"上位 ADR。保持现有稳定事实：Runtime 本地独立运行；集中管理/控制面失联不得破坏已批准 Runtime 的本地运行；系统存在恢复、回滚和连续运行要求；不提前冻结未来多站点 HA 拓扑。
- **约束**：具体设计交 TD-06 Runtime 生命周期与故障隔离、TD-13 发布部署激活回退、TD-16 故障注入与测试验证，包括故障检测、恢复顺序、单节点恢复、多节点冗余候选、故障注入、HA 验证、具体拓扑；若后续详细设计证明必须改变部署单元、稳定责任边界、公开契约或新增独立事实所有权，届时再进入 TD-17。
- **最终 Verdict**：`DOWNSTREAM_DETAIL_SUFFICIENT`；ADR Needed = No；Owner Gate = Resolved；Primary downstream = TD-06；Secondary = TD-13 / TD-16。

## 十一、Candidate → Downstream Trace

| Candidate | Verdict | Downstream Consumer（详细设计承接） |
|---|---|---|
| CG-02 | EXISTING_EXTENSION_SUFFICIENT | TD-06（#1317）管理端口；TD-13（#1324）集中管理协议 |
| CG-03 | DOWNSTREAM_DETAIL_SUFFICIENT | TD-12（#1323）身份扩展（Owner 裁决：TD-12 内部下沉，不设独立服务） |
| CG-04 | DOWNSTREAM_DETAIL_SUFFICIENT | TD-12/TD-15/TD-18 |
| CG-05 | DOWNSTREAM_DETAIL_SUFFICIENT | TD-15/TD-18 |
| CG-06 | DOWNSTREAM_DETAIL_SUFFICIENT | TD-06（#1317）/TD-13（#1324）/TD-16（故障隔离与验证，Owner 裁决：不新增 HA 上位 ADR） |
| CG-07 | DOWNSTREAM_DETAIL_SUFFICIENT | TD-11（#1322）/TD-13 |
| CG-08 | DOWNSTREAM_DETAIL_SUFFICIENT | TD-12（#1323） |
| CG-15 | DOCUMENT_CORRECTION_ONLY | TD-19 WBS-07（#1448）索引登记 + V2.1 勘误 |
| CG-16 | DOCUMENT_CORRECTION_ONLY | TD-19 WBS-07（#1448）索引登记 + V2.1 修订补登 |

## 十二、无遗漏机械校验

```text
Candidates = 9
Evaluated = 9
Missing = 0

Unique Verdict = 9
No Verdict = 0
Multiple Verdict = 0

CHANGE_REQUIRED = 0
EXISTING_EXTENSION_SUFFICIENT = 1
DOWNSTREAM_DETAIL_SUFFICIENT = 6
DOCUMENT_CORRECTION_ONLY = 2
OWNER_DECISION_REQUIRED = 0

ADR Todo = 0
Unresolved Owner Decision = 0

Resolved Owner Decisions = 2
ODQ-01 = Resolved
ODQ-02 = Resolved

Total Verdict = 9

ADR Todo without CHANGE_REQUIRED = 0
CHANGE_REQUIRED without ADR Todo = 0

Document correction incorrectly creating ADR = 0

Owner Decision items with decision packet = ALL PASS (ODQ-01, ODQ-02)
Owner Decision items resolved = ALL PASS (ODQ-01, ODQ-02)

Consistency checks:
- Candidate → downstream trace 与最终 Verdict 一致 = PASS
- CG-03 不再指向独立集中身份服务 = PASS
- CG-06 不再要求新 HA ADR = PASS
- TD-17 不存在无条件 ADR 输入 = PASS
```

## 相关文档与追踪

| 文档 / Issue | 类型 | 关系 |
|---|---|---|
| HY-OD-002 V2.1 | Authority | 不得修改 |
| ADR-HY-005～014 | Authority | 已生效，不得修改 |
| TD01-WBS03 1.0 effective（merge db19144f） | 上游 Input | 9 个 Evaluation Candidate 来源 |
| #1334 / PR #1473 | 上游 | WBS-03 已收口 |
| #1335 | 本 WBS | TD-01 WBS-04 |
| TD-17（#1328） | 下游 | 仅当 CHANGE_REQUIRED 承接 ADR |
| TD-02～TD-18 | 下游 | 详细设计承接 |
| TD-19 WBS-07（#1448） | 下游 | 索引登记承接 |

## 修订记录

| 修订 | 日期 | 说明 | 作者 | 审批 |
|---|---|---|---|---|
| 0.1 | 2026-08-11 | 建立 WBS-04 架构变更候选评估，9/9 全量评估；Verdict：EXISTING_EXTENSION_SUFFICIENT=1、DOWNSTREAM_DETAIL_SUFFICIENT=4、DOCUMENT_CORRECTION_ONLY=2、OWNER_DECISION_REQUIRED=2、CHANGE_REQUIRED=0；ADR Todo=0；Owner Decision Queue=2（CG-03、CG-06）；不修改 Authority/ADR | 架构负责人 | 待项目负责人验收 |
| 1.0 | 2026-08-11 | Owner 裁决落地（ODQ-01/CG-03、ODQ-02/CG-06 均选 Alt-A → DOWNSTREAM_DETAIL_SUFFICIENT）；最终 Verdict：CHANGE_REQUIRED=0、EXISTING_EXTENSION_SUFFICIENT=1、DOWNSTREAM_DETAIL_SUFFICIENT=6、DOCUMENT_CORRECTION_ONLY=2、OWNER_DECISION_REQUIRED=0；ADR Todo=0；Unresolved Owner Decision=0；不创建任何 ADR Todo，CG-03/CG-06 原条件性 ADR 路由全部取消；收口 effective | 架构负责人 | 项目负责人验收 |
