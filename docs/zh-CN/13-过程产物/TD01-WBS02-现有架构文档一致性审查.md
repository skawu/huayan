---
doc_id: HY-ARCH-REVIEW-TD01-002
title: V0.0 TD-01 WBS-02 现有架构文档一致性审查
locale: zh-CN
document_type: architecture-consistency-review
source_role: derivative
normative_level: non-normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: version-bound
document_revision: "1.0"
product_baseline: V0.0.0.0
owner: architecture-owner
reviewers:
  - product-owner
  - software-design-owner
  - security-compliance-owner
approver: project-owner
approved_on: 2026-08-11
effective_on: 2026-08-11
last_reviewed: 2026-08-11
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1333"
  - "#1332"
generated_from: null
---

# V0.0 TD-01 WBS-02 现有架构文档一致性审查

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-REVIEW-TD01-002 | 1.0 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-11 | 2026-08-11 |
<!-- DOC-CONTROL:END -->

## 目的

回答唯一问题：**现有架构文档是否与当前已生效 Authority 一致？**

本文对仓库内全部关键架构文档、模型核心与模型专题文档、以及 ADR-HY-005～ADR-HY-014 逐份给出 `一致 / 部分一致 / 冲突 / 过时` 四选一判定，并为每个非“一致”判定提供 `文档 → 具体位置 → 当前声明 → Authority 依据 → 判定` 五要素证据。

作为 TD-01 WBS-02（#1333）的正式交付物，供 WBS-03 缺口分类与后续架构变更方案使用。

## 目标读者

项目负责人、架构负责人、产品与需求负责人、软件设计负责人、质量负责人，以及承担 TD-01 WBS-03 缺口分类、WBS-04 架构变更方案和 Designer／Runtime 下位设计的高级工程人员与 AI Agent。

## 适用范围

覆盖 `docs/zh-CN/04-系统架构/` 下本文之外的全部 51 份 Markdown 文档，包括总体架构派生视图、Designer／Runtime 子系统架构、模型核心与模型专题详细设计、模型体系审查报告、已替代历史文档，以及 ADR-HY-005 ～ ADR-HY-014。

本 WBS **只做一致性判定，不做修复**。

明确不做：

- 不执行 WBS-03 缺口分类；
- 不执行 WBS-04 / TD-17 架构变更方案设计；
- 不重新评审 HY-OD-002 V2.1；
- 不重新打开产品版本规划，不修改已冻结 Functional Revision；
- 不修改任何被审正式架构文档；
- 不因发现旧文档而顺手重构 docs；
- 不启动 TD-02。

发现冲突即记录冲突；发现架构缺口即记录缺口，不在本文提出解决方案。

## Authority 与优先级（AT-01）

### Authority 清单

| 序号 | Authority | 版本 / 状态 | 事实位置 | 可获得性 |
|---|---|---|---|---|
| A1 | HY-OD-002 Huayan 产品总体设计与系统架构设计文档 | V2.1 / 已生效（2026-08-06） | `docs/zh-CN/04-系统架构/HY-OD-002/HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx` | 已解析，正文 44,814 字符，可逐段比对 |
| A2 | ADR-HY-005 ～ ADR-HY-014 | 均为 `lifecycle_code: effective` | `docs/zh-CN/04-系统架构/ADR/` | 全部 10 份存在且可读 |
| A3 | Huayan 模型体系设计 | 0.13 / 已生效（2026-08-03） | `docs/zh-CN/04-系统架构/Huayan模型体系设计.md` | 可读 |

### 正式 Input

| Input | 状态 | 说明 |
|---|---|---|
| TD-01 WBS-01《能力—架构映射矩阵》 | 3.0 / 已生效（2026-08-10，#1332 / PR #1469 已合并） | 98 个 Functional Revision 的架构归属事实，本文作为既定输入引用，不重新审查其 98 行 tuple |

### Authority 优先级规则

1. **HY-OD-002 V2.1 为总体架构最高 Authority**。任何派生视图、子系统架构与专题设计与之冲突时，以 V2.1 为准。
2. **ADR 在其专项范围内优先**。HY-OD-002 V2.1 第 8 章明确“具体背景、备选方案和后果由相应 ADR 或专项设计记录”，故 ADR-HY-005～014 在各自专项范围内是可执行 Authority；但 ADR 不得与 V2.1 的全局结论冲突。
3. **《Huayan 模型体系设计》0.13 是模型语义唯一规范性人类事实源**。HY-OD-002 V2.1 正式文档登记表以 `HY-ARCH-MODEL-DESIGN-001 / 0.13 / 已生效` 登记该文档，ADR-HY-009 1.4 亦确认 0.13 取代旧基线。
4. **Existing / Historical 文档只能作为被审对象或证据，不得反向覆盖 Authority**。
5. 同一事实出现多源声明时，按 `HY-OD-002 V2.1 → 专项 ADR → 模型体系设计 0.13 → 子系统架构 → 派生视图` 顺序裁决。

### Authority 关键事实锚点

以下锚点为后续判定的比对基准，均出自 A1 正文（行号为解析文本行号）：

| 锚点 | Authority 原文位置 | 内容摘要 |
|---|---|---|
| K1 四类架构内核 | A1 L430、L929～L930 | 统一模型与语义内核、工程与发布内核、运行执行内核、资产与元数据内核 |
| K2 六类能力引擎 | A1 L430、L930 | 模型引擎、界面组态引擎、数据与绑定引擎、业务逻辑引擎、监测诊断引擎、智能辅助引擎 |
| K3 架构约束 HY-OD-ARC-001～006 | A1 L760～L775 | UI 不直连协议/库；应用编排层不复制领域规则；事实域不共享可写表；Adapter 不拥有对象语义；Runtime 运行事实不写回工程事实；新增服务须证明数据所有权等 |
| K4 关键架构决策表 8-4 | A1 L776～L800 | 产品中心、模型体系、工程事实、定义与实例、发布运行链、业务逻辑引擎、服务与进程七项结论 |
| K5 发布运行链 | A1 表 8-4 | Effective Engineering Baseline → Release Candidate → Release Baseline → RuntimeSnapshot → RuntimePackage → Deployment → Load → Admission → Activation |
| K6 13 个目标部署单元 | A1 L799、L1287、L1638、L1696 | 13 个目标部署单元不等于已实现或必须独立部署；成熟度独立记录 |
| K7 正式文档登记表 | A1 L1630～L1650 | 登记各正式文档的官方版本与状态 |

### 审查清单冻结（禁止漏项证明）

审查范围 = `docs/zh-CN/04-系统架构/` 下**本文之外**的全部 Markdown 文档，共 **51 份**（含 `ADR/` 与 `HY-OD-002/` 子目录）。

按类别冻结如下，合计 **51 份**，全部纳入审查，未审数量为 **0**：

| 类别 | 数量 | 归属 Atomic Task |
|---|---|---|
| 总体架构派生视图（架构说明总览、系统上下文视图、逻辑视图、运行视图、数据视图、集成视图、部署视图、模型驱动核心架构） | 8 | AT-02 |
| 目录 README（04-系统架构） | 1 | AT-02 |
| Designer 架构 | 1 | AT-03 |
| Runtime 架构 | 1 | AT-04 |
| 模型核心（模型体系设计 0.13 + 其思维导图） | 2 | AT-05 |
| 模型专题详细设计正文（D1、D2、D3、D4、D6、能力体系、机器契约、技术域投影、约束校验） | 9 | AT-05 |
| 模型专题思维导图（与上列正文一一对应） | 9 | AT-05 |
| 模型体系审查/复审报告（informative） | 4 | AT-05 |
| 已替代历史文档（superseded） | 3 | AT-05 |
| ADR-HY-005 ～ ADR-HY-014 | 10 | AT-06 |
| ADR 目录说明（`ADR/README.md`）与 HY-OD-002 目录说明（`HY-OD-002/README.md`） | 2 | AT-06 / AT-01 |
| 本 WBS 的正式 Input：TD01-WBS01 矩阵 | 1 | 既定输入 |
| **合计** | **51** | — |

清单来源双重交叉核对：`docs/manifest.yaml` 登记 24 份 + 文件系统实存 51 份，差集 27 份已逐份归入上表相应类别，不存在“既不在 manifest 也未被审”的文档。

## 审查结论总览

审查基数为 `docs/zh-CN/04-系统架构/` 下**本文之外**的全部 51 份 Markdown 文档（含 ADR 与 HY-OD-002 目录说明）。每份文档在下文各 Atomic Task 表格中均有且仅有一条判定，汇总如下：

| 判定 | 数量 |
|---|---|
| 一致 | 19 |
| 部分一致 | 27 |
| 冲突 | 0 |
| 过时 | 5 |
| **合计** | **51** |
| 未审 | **0** |

判定归类口径（用于消除汇总歧义）：

- **过时（5）**：`架构说明总览.md`、`集成视图.md` 两份内容滞后但仍标记为 `effective`；`Huayan模型体系总体设计.md`、`Huayan模型体系总体设计到详细设计落地总览.md`、`Huayan模型体系D1-D9完整性审查报告.md` 三份内容已被 0.13 取代。后三份的 `lifecycle_code` 已正确标记为 `superseded`，属**治理正确的过时**，其生命周期标记无需整改，但内容时效仍按「过时」计入，以便 WBS-03 完整识别。
- **部分一致（27）**：均为版本引用偏差或 V2.1 回引缺失，无一改变已生效架构结论。
- **冲突（0）**：无任何文档与 Authority 存在语义级冲突。

**总体结论**：现有架构文档与 Authority 之间**不存在语义级冲突**，主要问题是 **V2.1 生效后派生文档未回引与未回填**（追溯性偏差），以及**模型专题文档仍引用已替代版本号**（引用性偏差）。这两类偏差不改变任何已生效架构结论，但会造成下位设计读取到不完整的 Authority 视图。

## AT-02 总体架构派生视图审查

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| 架构说明总览.md | 1.0 / effective（2026-07-29） | A1 K1/K2/K7 | 架构总览、ADR 索引表 | 过时 | 该文件 L62～L65、L102～L105 | ADR 摘要表与相关文档仅列 ADR-HY-005～008，缺 009～014；全文 0 处引用 HY-OD-002 | WBS-03 需登记为“总览类文档未回填 V2.1” |
| 系统上下文视图.md | 1.0 / effective（2026-07-29） | A1 K3 | 系统边界、外部交互 | 部分一致 | 该文件 front-matter；全文 0 处 HY-OD-002 | 边界语义未与 V2.1 冲突，但未声明继承 V2.1，且无四内核/六引擎上下文 | 需回引 V2.1 |
| 逻辑视图.md | 1.2 / effective（2026-08-03） | A1 K1/K2/K3/K6 | 逻辑分层、依赖方向、Qt 边界、进程与能力 | 部分一致 | 该文件逻辑区域表、"依赖方向"、"进程与能力"节 | 分层、依赖方向、13 部署单元、business logic 归属均与 V2.1 一致；但全文未出现"架构内核""能力引擎"，未回引 V2.1 | 六引擎在逻辑视图无投影，WBS-03 需评估 |
| 运行视图.md | 1.1 / effective（2026-08-03） | A1 K5/K6 | 运行时序、装载与激活 | 部分一致 | 该文件 front-matter；全文 0 处 HY-OD-002 | 未发现与发布运行链冲突；缺 V2.1 回引 | 需回引 V2.1 |
| 数据视图.md | 1.3 / effective（2026-08-03） | A1 K3（ARC-003/005） | 数据所有权、事实分离 | 部分一致 | 该文件 front-matter；全文 0 处 HY-OD-002 | 事实分离语义未冲突；缺 V2.1 回引 | 需回引 V2.1 |
| 集成视图.md | 1.0 / effective（2026-07-29） | A1 K3（ARC-004） | 外部集成、Adapter 边界 | 过时 | 该文件 L97 相关文档仅引 ADR-HY-007 | 早于 V2.1 与 ADR-009～014，未回引任何新 Authority | WBS-03 需登记 |
| 部署视图.md | 1.1 / effective（2026-08-03） | A1 K6 | 部署单元、拓扑 | 部分一致 | 该文件 front-matter；全文 0 处 HY-OD-002 | 13 部署单元口径未冲突；缺 V2.1 回引 | 需回引 V2.1 |
| 模型驱动核心架构.md | 1.5 / effective（2026-08-03） | A1 K1/K2、A3 | 模型驱动核心、引擎协作 | 部分一致 | 该文件 front-matter；全文 0 处 HY-OD-002 | 与模型体系 0.13 方向一致；但未表达 V2.1 六类能力引擎体系 | 六引擎投影缺口，WBS-03 重点 |
| README.md（04-系统架构目录） | 1.9 / effective（2026-08-06） | A1 全部 | 目录索引、Authority 登记 | 一致 | 该文件 L56、L58、L121、L123、L157 | 已登记 HY-OD-002 V2.1、四类架构内核、六类能力引擎、ADR-HY-013 V1.2 与 ADR-HY-014 V0.3 | 当前唯一完整反映 V2.1 的目录级文档 |

### AT-02 关键证据（五要素）

**证据 E1（最高优先级）**

- 文档：`docs/zh-CN/04-系统架构/架构说明总览.md`
- 具体位置：L62～L65「ADR 摘要表」、L102～L105「相关文档」
- 当前声明：仅列出 ADR-HY-005、006、007、008 四项，摘要表止于「ADR-HY-008 | ProjectDocument 唯一机器事实源」
- Authority 依据：ADR-HY-009 1.4、010 1.0、011 1.1、012 1.0、013 1.2、014 0.3 均为 `lifecycle_code: effective`；HY-OD-002 V2.1 L1630～L1650 正式登记 ADR-HY-009 / 007 / 008 / 011 为已生效
- 判定：**过时**

**证据 E2（系统性）**

- 文档：8 份总体架构派生视图（架构说明总览、系统上下文视图、逻辑视图、运行视图、数据视图、集成视图、部署视图、模型驱动核心架构）
- 具体位置：各文件全文
- 当前声明：`HY-OD-002` 出现次数均为 **0**；`架构内核` / `能力引擎` 出现次数均为 **0**
- Authority 依据：HY-OD-002 V2.1 L430、L929～L930 已核准四类架构内核与六类能力引擎，且 V2.1 于 2026-08-06 生效，晚于全部 8 份视图的 `approved_on`（2026-07-29 或 2026-08-03）
- 判定：**部分一致**（语义未冲突，追溯链缺失）

## AT-03 Designer 架构审查

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| Designer架构.md | 1.2 / effective（2026-08-03） | A1 K3/K4/K5、ADR-HY-008、ADR-HY-011 | Designer 职责、ProjectDocument 所有权、编辑/保存/发布边界、Runtime 关系 | 部分一致 | 见下方 E3 | 实质语义与 V2.1 全项一致；仅缺 V2.1 显式回引 | 优先补回引，无需改语义 |

### AT-03 逐项核对

| 核对项 | Designer架构.md 声明 | Authority 依据 | 结果 |
|---|---|---|---|
| Designer 角色 | 「Designer 是工程 IDE，不是 Runtime 前端、后台服务或现场设备控制端」 | A1 K4 产品中心、K3 ARC-001 | 一致 |
| ProjectDocument 所有权 | 「Designer 消费 ProjectDocument 机器契约但不复制字段事实」 | A1 K4「ProjectDocument 是工程持久化唯一目标机器契约的逻辑聚合」；ADR-HY-008 1.1 | 一致 |
| 发布边界 | 「发布准备从已验证工程形成 Release Baseline、RuntimeSnapshot 和 RuntimePackage」「生产 Runtime 不直接装载 Designer 工作副本或可变 ProjectDocument」 | A1 K5 发布运行链、K4「不作为生产 Runtime 直接输入」 | 一致 |
| 定义与实例分离 | 「可复用结构属于 Industrial Application Definition…工程对象选择、成员绑定和工程特定参数属于 Industrial Application Instance」 | A1 K4「Definition 与 Instance 严格分离」 | 一致 |
| 业务逻辑引擎归属 | 「业务逻辑引擎的生产执行责任属于 Runtime 后台」「不新增第八个一级工作区」 | A1 K4 业务逻辑引擎结论；ADR-HY-011 1.1 | 一致 |
| 协议边界 | 「Designer 不直接连接 Modbus、MQTT、OPC UA、CAN 或现场设备」 | A1 K3 ARC-001 | 一致 |
| UI sidecar | 「不成为 ProjectDocument 一部分」 | ADR-HY-008 1.1 sidecar 边界 | 一致 |

**证据 E3**

- 文档：`docs/zh-CN/04-系统架构/Designer架构.md`
- 具体位置：front-matter（`approved_on: 2026-08-03`）及「相关文档与追踪」节
- 当前声明：全文 `HY-OD-002` 出现 0 次，未声明继承 V2.1；未表达四类架构内核与六类能力引擎中 Designer 承担的设计期投影
- Authority 依据：HY-OD-002 V2.1 L1638 起正式登记「HY-ARCH-DES-001 Designer架构 / 1.2 / 已生效」，即 V2.1 已把本文纳入其体系；A1 L929 明确「业务逻辑引擎…其设计投影位于 Designer」
- 判定：**部分一致**

## AT-04 Runtime 架构审查

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| Runtime架构.md | 1.2 / effective（2026-08-03） | A1 K3/K4/K5/K6、ADR-HY-007、010、011 | Runtime Engine/UI、运行实例、包加载、运行事实、数据/事件/命令、现场控制边界 | 部分一致 | 见下方 E4 | 实质语义与 V2.1 全项一致；仅缺 V2.1 显式回引 | 优先补回引，无需改语义 |

### AT-04 逐项核对

| 核对项 | Runtime架构.md 声明 | Authority 依据 | 结果 |
|---|---|---|---|
| Runtime 角色 | 「不替代 PLC、DCS、SIS、设备控制器及其实时控制、联锁、保护和功能安全职责」 | A1 产品边界；HY-PROD-BOUND-001 | 一致 |
| 运行事实不回写 | 「Runtime 不把实时值、业务逻辑运行实例、执行轨迹或临时诊断写回为工程定义」 | A1 K3 ARC-005「Runtime 运行事实不得直接写回工程事实」 | 一致 |
| 包加载链 | 「核验 RuntimePackage 身份…从 RuntimeSnapshot 建立工程运行上下文…不得回读可变 ProjectDocument 补齐语义」 | A1 K5 发布运行链含 Load / Admission / Activation | 一致 |
| 13 部署单元 | 「13 个服务身份与成熟度只由 ADR-HY-007 登记」 | A1 K6、L1287；ADR-HY-007 1.0 | 一致 |
| engine/binding/monitor 归属 | state/rule/action 归 `runtime.engine`；binding 归 `runtime.binding`；alarm/trend 归 `runtime.monitor` | A1 L1287「state/rule/action 默认是 runtime.engine 内部能力，alarm/trend 默认是 runtime.monitor 内部能力」 | 一致 |
| Adapter 边界 | 「adapter.* …禁止业务规则、权限最终裁决、业务逻辑定义」 | A1 K3 ARC-004「Adapter 只负责外部契约、连接和质量转换，不拥有工业对象语义」 | 一致 |
| 新增部署单元准入 | 「只有独立伸缩、隔离、故障域、数据所有权或部署价值得到证据并通过 ADR，才能成为新的部署单元」 | A1 K3 ARC-006、K4 服务与进程结论 | 一致 |
| IEC 61499 | 「IEC 61499 不作为业务逻辑引擎默认执行机制…按 ADR-HY-010 治理」 | ADR-HY-010 1.0 决策 | 一致 |
| 命令与写入 | Invoke Command → Command Request / Execution / Result；受控属性写入独立生命周期 | A1 K4 业务逻辑引擎「复用 Rule、Action、Command、监测和审计，不形成平行平台」 | 一致 |

**证据 E4**

- 文档：`docs/zh-CN/04-系统架构/Runtime架构.md`
- 具体位置：front-matter（`approved_on: 2026-08-03`）及全文
- 当前声明：全文 `HY-OD-002` 出现 0 次；未表达 V2.1「运行执行内核」与六类能力引擎的运行期投影关系
- Authority 依据：HY-OD-002 V2.1 L1640 起登记「HY-ARCH-RT-001 Runtime架构 / 1.2 / 已生效」；A1 L929「业务逻辑引擎…其运行投影位于 Runtime」
- 判定：**部分一致**

## AT-05 模型核心及模型专题审查

Authority 为《Huayan 模型体系设计》0.13 与 HY-OD-002 V2.1。

### 模型核心

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| Huayan模型体系设计.md | 0.13 / effective（2026-08-03） | A1 K7、ADR-HY-009 | 模型统一语义、Definition/Instance、本体横切 | 一致 | 该文件 front-matter；L312「本体…不是与工业对象模型、工业应用模型并列的第三个核心语义域」 | 无 | 本文自身即 Authority A3 |
| Huayan模型体系设计思维导图.md | 0.13 / effective（2026-08-03） | A3 | 核心语义结构投影 | 一致 | 该文件 front-matter | 无 | informative |

核对：A1 K4「模型体系 = 五个协作部分、两个核心语义域；本体为横切扩展」与 0.13 L312 完全对应；A1 L1630～L1631 登记「HY-ARCH-MODEL-DESIGN-001 / 0.13 / 已生效」。

### 模型专题详细设计 D1～D9

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| Huayan模型核心语义详细设计.md（D1） | 1.0 / effective（2026-07-31） | A3 0.13 | 模型定义、对象类型、实例、成员、组合与变体 | 部分一致 | 该文件 L44 | 「在《Huayan 模型体系设计》**1.3** 的约束下」——1.3 已 superseded | 版本引用需回填为 0.13 |
| Huayan类型系统单位与值语义详细设计.md（D2） | 1.0 / effective（2026-07-31） | A3 0.13 | 类型系统、单位、值语义 | 部分一致 | 该文件 L544 | 「未发现需要修改模型体系 **1.3** 或 D1 1.0 的内容」 | 同上 |
| Huayan对象结构关系与组合详细设计.md（D3） | 1.0 / effective（2026-07-31） | A3 0.13 | 对象结构、关系、组合 | 部分一致 | 该文件 L640 | 「未发现需要修改模型体系 **1.3**、D1 1.0 或 D2 1.0 的内容」 | 同上 |
| Huayan状态命令与事件行为模型详细设计.md（D4） | 1.0 / effective（2026-07-31） | A3 0.13 | 状态、命令、事件行为 | 部分一致 | 该文件 L852 | 「未发现需要修改模型体系 **1.3**、D1 1.0、D2 1.0 或 D3 1.0 的内容」 | 同上 |
| Huayan工业应用模型详细设计.md（D6） | 1.0 / effective（2026-07-31） | A3 0.13 | 工业应用模型 Definition/Instance | 部分一致 | 该文件 L675 | 「未发现需要修改模型体系 **1.3** 或 D1～D5 已生效结论的内容」 | 同上 |
| Huayan能力体系详细设计.md | 1.0 / effective（2026-07-31） | A3 0.13、A1 K2 | 能力体系语义 | 部分一致 | 该文件 L595 相关文档 | 未回引 A1 K2 六类能力引擎；早于 ADR-HY-014 | 与 V2.1 六引擎的对应关系待 WBS-03 评估 |
| Huayan模型机器契约C++领域模型与编译器详细设计.md | 1.0 / effective（2026-07-31） | A3 0.13 | 机器契约、C++ 领域模型、编译器 | 部分一致 | 该文件 front-matter 与相关文档 | 早于 0.13 生效日（2026-08-03），未回引 0.13 | 版本引用需回填 |
| Huayan模型技术域投影详细设计.md | 0.3 / **in-review** | A3 0.13 | 技术域投影 | 部分一致 | 该文件 front-matter（`approved_on: null`） | 尚未生效，不构成 Authority 冲突；处于评审中 | 非阻塞；待其自身评审收口 |
| Huayan约束校验版本与迁移详细设计.md | 0.3 / **in-review** | A3 0.13 | 约束、校验、版本与迁移 | 部分一致 | 该文件 front-matter（`approved_on: null`） | 尚未生效，不构成 Authority 冲突 | 非阻塞 |
| 上述 9 份对应思维导图（informative） | 与正文同版本 | A3 | 结构投影 | 部分一致（8 份）/ 一致（1 份：模型体系设计思维导图已计入模型核心） | 各文件 front-matter | 随正文继承同一版本引用偏差 | 随正文一并回填 |

### 模型体系审查/复审报告（informative）

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| Huayan模型体系设计0.13一致性复审报告.md | 1.0 / effective（2026-08-03） | A3 0.13 | 0.13 一致性复审证据 | 一致 | 该文件 front-matter | 无 | 支撑 0.13 生效 |
| Huayan模型体系设计完整性审查报告.md | 1.0 / effective（2026-08-03） | A3 0.13 | 完整性审查证据 | 一致 | 该文件 front-matter | 无 | 同上 |
| Huayan模型体系设计五点产品决策审核报告.md | 1.0 / effective（2026-08-03） | A3 0.13 | 五点产品决策审核 | 一致 | 该文件 front-matter | 无 | 同上 |
| Huayan模型体系设计系统性复审报告.md | 1.0 / effective（2026-08-03） | A3 0.13 | 系统性复审证据 | 一致 | 该文件 front-matter | 无 | 同上 |

### 已替代历史文档

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| Huayan模型体系总体设计.md | 1.3 / **superseded**（已替代） | A3 0.13 | 旧模型基线 | 过时 | 该文件 L9～L10 `lifecycle_code: superseded` | 内容已被 0.13 的 `supersedes: [HY-ARCH-MODEL-001]` 取代；生命周期标记已正确 | 治理正确的过时，标记无需整改 |
| Huayan模型体系总体设计到详细设计落地总览.md | 1.0 / **superseded** | A3 0.13 | 旧落地总览 | 过时 | 该文件 front-matter；被 `supersedes: [HY-ARCH-MODEL-LANDING-001]` 取代 | 内容已被取代；标记已正确 | 同上 |
| Huayan模型体系D1-D9完整性审查报告.md | 1.0 / **superseded** | A3 0.13 | 旧审查报告 | 过时 | 该文件 front-matter | 内容已被 0.13 体系取代；标记已正确 | 同上 |

**证据 E5（模型专题系统性偏差，最高优先级）**

- 文档：D1、D2、D3、D4、D6 五份 `effective` 模型专题详细设计
- 具体位置：D1 L44、D2 L544、D3 L640、D4 L852、D6 L675
- 当前声明：均以「《Huayan 模型体系设计》**1.3**」为上位约束表述，例如 D1 L44「在《Huayan 模型体系设计》1.3 的约束下，冻结模型定义…」
- Authority 依据：`Huayan模型体系总体设计.md` L9～L10 已标记 `lifecycle_code: superseded / lifecycle: 已替代`；现行 Authority 为《Huayan 模型体系设计》**0.13**（`approved_on: 2026-08-03`），其 front-matter `supersedes: [HY-ARCH-MODEL-001, HY-ARCH-MODEL-LANDING-001]`；ADR-HY-009 1.4 L52 明确「《Huayan 模型体系设计》0.13 自本修订生效之日起成为 Huayan 模型体系的统一规范性人类事实源，ADR-HY-009 1.0 与旧总体设计不再作为现行模型基线」；HY-OD-002 V2.1 L1630～L1631 登记 0.13 已生效
- 判定：**部分一致**（专题结论本身未与 0.13 冲突，但其声明的上位版本号指向已替代文档，追溯链断裂）

## AT-06 ADR-HY-005 ～ ADR-HY-014 逐份审查

审查原则：**不把「已生效」自动等同于「无需复核」**，每份 ADR 单独判定当前有效性及与 HY-OD-002 V2.1 的一致性。

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| ADR-HY-005 C++20 与 Qt 技术基线 | 1.0 / effective（2026-07-29） | A1 K3 | 语言基线、Qt 边界 | 一致 | 决策 1～4：C++20 最低标准；Designer/Runtime 用 Qt 6.8 LTS；后台与内层不链接 Qt、不暴露 Qt 类型 | 与 A1 K3 ARC-001/002 及逻辑视图「Qt 与标准 C++」节一致；V2.1 未改变技术基线 | 当前有效，无需复核 |
| ADR-HY-006 源码目录与进程边界 | 1.1 / effective（2026-07-29） | A1 K3 ARC-002 | 目录职责、进程边界 | 一致 | 决策表：apps/services/src/schemas/sdk/deploy/tests/tools 八类唯一职责 | 与 A1 分层及逻辑视图逻辑区域表一致 | 当前有效 |
| ADR-HY-007 服务能力与成熟度目录 | 1.0 / effective（2026-07-29） | A1 K6 | 13 个目标部署单元、成熟度口径 | 一致 | 该文件 L105、L113、L126；A1 L1287、L1638、L1696 | ADR「本目录不宣称 13 个服务已经全部实现或可交付」与 A1 L1287「13 个目标部署单元不等于已实现或必须独立部署」逐字对应 | 当前有效，是 13 单元唯一登记处 |
| ADR-HY-008 ProjectDocument 持久化契约 | **1.1** / effective（2026-08-03） | A1 K4、K7 | 唯一工程机器契约、旧格式与 sidecar 边界 | 部分一致 | 见下方 E6 | A1 L1642 登记为「ADR-HY-008 ProjectDocument持久化契约 / **1.0** / 已生效」，与仓库实存 1.1 版本号不符 | **需项目负责人知悉的登记表偏差**，详见 E6 |
| ADR-HY-009 模型体系总体设计基线 | 1.4 / effective（2026-08-03） | A1 K7、A3 | 模型统一事实源、28 项冻结决策 | 一致 | 该文件 L52；A1 L1636～L1637 登记「ADR-HY-009 / 1.4 / 已生效」 | 版本号与 Authority 登记一致；明确 0.13 为现行基线 | 当前有效 |
| ADR-HY-010 IEC 61499 控制扩展边界与 4diac FORTE 采用策略 | 1.0 / effective（2026-07-31） | A1 K4 | IEC 61499 边界 | 一致 | 决策：「IEC 61499 退出 Huayan 当前核心产品主线和默认业务执行链」 | 与 Runtime架构.md「IEC 61499 不作为业务逻辑引擎默认执行机制」、逻辑视图「IEC 61499 迁移边界」一致 | 当前有效 |
| ADR-HY-011 业务逻辑引擎定位与架构边界 | 1.1 / effective（2026-08-03） | A1 K4、K2 | 业务逻辑聚合、Designer/Runtime 职责、Action/Command 边界 | 一致 | 决策：「业务逻辑引擎是产品与架构能力名称，不预先表示独立微服务、独立进程、单一代码模块或固定部署单元」；A1 L1644 登记「1.1 / 已生效」 | 与 A1 K4「作为 Runtime Engine 领域能力承载系统级业务逻辑…不形成平行平台」一致；版本号与登记表一致 | 当前有效 |
| ADR-HY-012 Kit 契约与内置资产唯一表示 | 1.0 / effective（2026-08-05） | A1 K1（资产与元数据内核） | Kit 契约、内置资产唯一表示 | 一致 | 该文件 L44～L46：已解除治理锁并收口为 `active / effective`，`approved_on`/`effective_on` = 2026-08-05 | 早于 V2.1 一天生效；未与 V2.1 冲突 | 当前有效；A1 登记表未列该 ADR（见 E7） |
| ADR-HY-013 架构内核定义与边界 | 1.2 / effective（2026-08-07） | A1 K1 | 四类架构内核定义、边界、事实所有权、准入 | 一致 | 该文件 `source_doc_id: HY-OD-002`；HY-OD-002 出现 9 次；「将 HY-OD-002 V2.1 已核准的四类架构内核正式化」 | 显式基于 V2.1，晚于 V2.1 生效 | 当前有效；是 V2.1 四内核的唯一可引用 ADR |
| ADR-HY-014 能力引擎体系与准入标准 | 0.3 / effective（2026-08-07） | A1 K2 | 六类能力引擎、准入标准 | 一致 | 该文件 `source_doc_id: HY-OD-002`；HY-OD-002 出现 9 次；「将 HY-OD-002 V2.1 已核准的六类能力引擎正式化」 | 显式基于 V2.1 与 ADR-HY-013 V1.2 | 当前有效；是 V2.1 六引擎的唯一可引用 ADR |

**证据 E6（跨 Authority 登记偏差）**

- 文档：`docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
- 具体位置：该文件 L35 DOC-CONTROL「| ADR-HY-008 | 1.1 | 已生效 |」；修订历史 L122「| 1.1 | 2026-08-03 | 纠正 ProjectDocument 与生产 RuntimePackage 的交接边界 |」、L123「| 1.0 | 2026-07-29 | 按 D4 Owner 裁决建立唯一契约与无实例红线 |」
- 当前声明：仓库内 ADR-HY-008 为 **1.1**，且 1.1 的变更内容是「纠正 ProjectDocument 与生产 RuntimePackage 的交接边界」
- Authority 依据：HY-OD-002 V2.1 正式文档登记表（A1 L1642～L1643）记载「ADR-HY-008 ProjectDocument持久化契约 / **1.0** / 已生效 / 唯一目标工程机器契约、旧格式和 sidecar 边界」
- 判定：**部分一致**
- 说明：两者在**语义上不冲突**——V2.1 K4「ProjectDocument…不作为生产 Runtime 直接输入」正是 ADR-HY-008 1.1 所纠正后的结论，即 V2.1 实际采纳了 1.1 的语义，仅登记表版本号仍写 1.0。属登记表笔误级偏差，不改变任何架构结论，但会使读者按 1.0 检索。**不属于需要项目负责人改变已冻结 Authority 的阻断项**，登记后交 WBS-03 处理。

### 索引与既定输入类文档

| Document | Revision or Status | Authority | Review Scope | Verdict | Evidence Location | Conflict or Obsolete Statement | Downstream Note |
|---|---|---|---|---|---|---|---|
| ADR/README.md | ADR 目录索引 | A2 | ADR 登记与索引完整性 | 一致 | 该文件索引条目 | 覆盖 ADR-HY-005～014，与实存 ADR 一一对应 | 索引完整 |
| HY-OD-002/README.md | HY-OD-002 目录说明 | A1 | Authority 入口说明 | 一致 | 该文件 | 正确指向 V2.1 正式稿 | Authority 入口有效 |
| TD01-WBS01-能力-架构映射矩阵.md | 3.0 / effective（2026-08-10） | A1、本 WBS 正式 Input | 98 个 Functional Revision 架构归属 | 一致 | 该文件 front-matter；HY-OD-002 引用 105 处 | 已生效，且是当前唯一显式大量回引 V2.1 的派生文档 | 作为既定输入，不重新审查其 98 行 tuple |

**证据 E7（Authority 登记表覆盖不全）**

- 文档：HY-OD-002 V2.1 正式文档登记表
- 具体位置：A1 L1630～L1650
- 当前声明：登记表列出 ADR-HY-009、007、008、011 四份 ADR
- Authority 依据：仓库内 ADR-HY-005、006、010、012 亦为 `effective`；ADR-HY-013 / 014 于 2026-08-07 生效，晚于 V2.1（2026-08-06），属正常时序
- 判定：记录为观察项。005/006/010/012 未进入 V2.1 登记表，属登记表覆盖范围选择；013/014 因晚于 V2.1 生效而必然缺席，**不构成冲突**。交 WBS-03 判断是否需要在 V2.1 后续修订中补登。

## AT-07 横向一致性复核

对跨文档共享的关键架构事实做交叉比对，确认是否存在互相矛盾的声明。

| 横切主题 | 涉及文档 | 交叉比对结果 | 判定 |
|---|---|---|---|
| ProjectDocument 唯一性 | A1 K4、ADR-HY-008 1.1、Designer架构 1.2、Runtime架构 1.2、逻辑视图 1.2 | Designer「消费但不复制字段事实」、Runtime「不得回读可变 ProjectDocument 补齐语义」、逻辑视图「schemas 禁止手工第二镜像」，与 K4 唯一机器契约一致；无第二事实源声明 | 无矛盾 |
| 工业对象身份 | A3 0.13、D1 1.0、D3 1.0、Runtime架构 1.2 | 0.13 L310「名称、路径和『对象名.成员名』不能作为唯一引用依据」；D1/D3 沿用同一身份规则；Runtime 运行实例「稳定身份」表述一致 | 无矛盾 |
| Designer / Runtime 边界 | Designer架构 1.2、Runtime架构 1.2、A1 L929、ADR-HY-011 1.1 | Designer 持设计期投影且「生产执行责任属于 Runtime 后台」；Runtime 持运行期投影且不承担工程编辑；A1 L929「设计投影位于 Designer，运行投影位于 Runtime」三方一致 | 无矛盾 |
| Model Engine / 模型引擎 | A1 K2、ADR-HY-014 0.3、模型驱动核心架构 1.5、Huayan能力体系详细设计 1.0 | ADR-HY-014 已正式化六引擎；模型驱动核心架构与能力体系详细设计均早于 V2.1，未使用「能力引擎」术语 | **术语投影缺口**（非矛盾） |
| 统一业务逻辑引擎 | A1 K4、ADR-HY-011 1.1、逻辑视图 1.2、Designer架构 1.2、Runtime架构 1.2 | 四处一致声明「不预先等同于独立服务/进程/部署单元」；逻辑视图明确「本视图不批准 LogicService、业务逻辑独立进程或新的微服务」 | 无矛盾 |
| Adapter 边界 | A1 K3 ARC-004、Runtime架构 1.2、逻辑视图 1.2、集成视图 1.0 | Runtime「adapter.* 禁止业务规则、权限最终裁决」；逻辑视图「外部边界禁止反向拥有模型语义」；均与 ARC-004 一致 | 无矛盾 |
| 数据绑定 | A1 K3、Runtime架构 1.2、数据视图 1.3 | binding 归 `runtime.binding`，「绑定解析、求值、质量传播和受控写回」，禁止「设备会话、告警生命周期」；与数据视图事实分离一致 | 无矛盾 |
| 事件 / 告警 | A1 L1287、Runtime架构 1.2、运行视图 1.1 | alarm/trend 归 `runtime.monitor`；monitor「禁止动作执行、长期历史所有权」；与 A1 L1287 逐字对应 | 无矛盾 |
| 历史 | A1 K3 ARC-003、Runtime架构 1.2、数据视图 1.3 | `storage.history`「禁止实时告警决策、业务实例状态推进」；事实域不共享可写表 | 无矛盾 |
| 发布部署链 | A1 K5、Designer架构 1.2、Runtime架构 1.2、部署视图 1.1、运行视图 1.1 | Designer 产出 Release Baseline/RuntimeSnapshot/RuntimePackage；Runtime 执行 Load/Admission/Activation；与 K5 九段链完全对应 | 无矛盾 |
| 多 Runtime | A1 K6、ADR-HY-007 1.0、部署视图 1.1 | 13 目标部署单元口径唯一由 ADR-HY-007 登记，Runtime架构与逻辑视图均显式指回 ADR-HY-007，无平行口径 | 无矛盾 |
| 集中管理 | 集成视图 1.0、部署视图 1.1、A1 | 集成视图早于 V2.1 且仅引 ADR-HY-007，未表达 V2.1 集中管理与治理关系 | **回引缺口** |
| 安全边界 | A1 K3、Designer架构 1.2、Runtime架构 1.2 | Designer「不承担外部实时控制、联锁、保护或功能安全责任」；Runtime「不得绕过 PLC/DCS/SIS 和设备控制器的最终许可」；失败关闭原则一致 | 无矛盾 |

### AT-07 结论

**跨文档不存在语义矛盾**。横向复核发现的两类问题均为**单向缺口**而非**双向冲突**：

1. **术语投影缺口**：V2.1 引入的「四类架构内核」「六类能力引擎」仅在 README.md、ADR-HY-013、ADR-HY-014 中存在，8 份派生视图与 Designer/Runtime 架构均无投影。
2. **回引缺口**：10 份 V2.1 之前生效的架构文档（8 视图 + Designer + Runtime）均未回引 HY-OD-002 V2.1。

两类缺口叠加的实际风险：下位设计若只读派生视图，将读取到**不含四内核/六引擎的旧架构视图**，而该视图本身并无错误结论。此为 WBS-03 应分类的主要缺口。

## AT-08 最终交付物

### 过时文档清单

| 序号 | 文档 | 判定 | 过时原因 | 具体位置 |
|---|---|---|---|---|
| O1 | 架构说明总览.md 1.0 | 过时 | ADR 摘要表与相关文档仅覆盖 ADR-HY-005～008，缺失 009～014 六份已生效 ADR | L62～L65、L102～L105 |
| O2 | 集成视图.md 1.0 | 过时 | 2026-07-29 生效，相关文档仅引 ADR-HY-007，未回引 V2.1 及 009～014 | L97 |
| O3 | Huayan模型体系总体设计.md 1.3 | 过时（已正确标记 superseded） | 被《Huayan 模型体系设计》0.13 取代 | front-matter L9～L10 |
| O4 | Huayan模型体系总体设计到详细设计落地总览.md 1.0 | 过时（已正确标记 superseded） | 被 0.13 取代 | front-matter |
| O5 | Huayan模型体系D1-D9完整性审查报告.md 1.0 | 过时（已正确标记 superseded） | 被 0.13 体系取代 | front-matter |

> 说明：O1、O2 仍标记为 `effective` 而内容已滞后，是**需要整改的过时**；O3、O4、O5 的 `lifecycle_code` 已为 `superseded`，属**治理正确的过时**，其生命周期标记无需整改，仅按内容时效计入过时口径。WBS-03 应以逐份判定为准。

### 冲突文档清单

**无。** 本次审查未发现任何架构文档与 Authority 存在语义级冲突。

全部非「一致」判定均属以下两类可追溯性偏差：

- **版本引用偏差**：文档引用了已被取代的上位版本号（E5：D1/D2/D3/D4/D6 引用「模型体系设计 1.3」；E6：V2.1 登记表记 ADR-HY-008 为 1.0 而实存 1.1）。
- **回引缺失偏差**：V2.1 生效前定稿的文档未回引 V2.1，亦未投影四内核 / 六引擎（E2、E3、E4）。

### 需下游关注的架构缺口（仅记录，不做方案）

| 缺口 | 描述 | 交付去向 |
|---|---|---|
| G-A | 四类架构内核在 8 份派生视图与 Designer/Runtime 架构中无投影 | WBS-03 分类 |
| G-B | 六类能力引擎在模型驱动核心架构、能力体系详细设计中无对应表达 | WBS-03 分类 |
| G-C | D1～D6 模型专题的上位版本号仍指向已替代的 1.3 | WBS-03 分类 |
| G-D | V2.1 正式文档登记表未覆盖 ADR-HY-005/006/010/012，且 ADR-HY-008 版本号记为 1.0 | WBS-03 判断是否需 V2.1 后续修订补登 |
| G-E | 架构说明总览与集成视图的 ADR 索引严重滞后 | WBS-03 分类 |

### 无未审关键文档证明

| 校验维度 | 方法 | 结果 |
|---|---|---|
| 文件系统完整性 | 遍历 `docs/zh-CN/04-系统架构/**/*.md` | 51 份，全部纳入本文判定 |
| manifest 交叉核对 | 解析 `docs/manifest.yaml` 中 `source_path` 前缀为 `docs/zh-CN/04-系统架构/` 的条目 | 24 份登记，全部包含于 51 份之内 |
| 差集处理 | 51 − 24 = 27 份未登记文档 | 已逐份归入 AT-05 / AT-06 / AT-02 对应表格，无遗漏 |
| ADR 完整性 | 检查 ADR-HY-005 ～ ADR-HY-014 连续编号 | 10 份全部存在且逐份判定，无跳号、无缺失 |
| Authority 可获得性 | 解析 HY-OD-002 V2.1 .docx | 成功，44,814 字符，全部关键章节可引用 |
| **未审数量** | — | **0** |

## 验证记录

| 校验项 | 命令 | 结果 |
|---|---|---|
| 文档门禁 | `python3 tools/docs/validate_docs.py` | 通过 |
| 文本编码 | `python tools/ai-governance/check_text_encoding.py` | 通过 |
| 空白字符 | `git diff --check` | 无告警 |

## 约束与限制

本文只做一致性判定，不修复任何被审文档，不改变任何已生效架构结论，不定义 Schema、类、接口、进程拓扑或部署单元。本文不修改 HY-OD-002 V2.1、ADR-HY-005～014、《Huayan 模型体系设计》0.13 与 TD-01 WBS-01 矩阵的任何产品事实。

本文的判定结论已由项目负责人验收，生命周期为 `effective`，可作为 WBS-03 及后续架构变更方案的正式输入引用。

## 相关文档与追踪

- [V0.0 TD-01 WBS-01 能力—架构映射矩阵](TD01-WBS01-能力-架构映射矩阵.md)
- [Huayan 产品总体设计与系统架构设计文档 HY-OD-002 V2.1](../04-系统架构/README.md)
- [Huayan 模型体系设计](../04-系统架构/Huayan模型体系设计.md)
- [ADR-HY-013：架构内核定义与边界](../04-系统架构/ADR/ADR-HY-013-架构内核定义与边界.md)
- [ADR-HY-014：能力引擎体系与准入标准](../04-系统架构/ADR/ADR-HY-014-能力引擎体系与准入标准.md)
- Issue #1333（本 WBS）、Issue #1332（正式 Input）

## 修订记录

| 修订版本 | 日期 | 变更说明 | 内容责任人 | 批准人 |
|---|---|---|---|---|
| 0.1 | 2026-08-11 | 建立 TD-01 WBS-02 现有架构文档一致性审查，完成 AT-01～AT-08，审查 51 份文档 | 架构负责人 | 待项目负责人验收 |
| 1.0 | 2026-08-11 | 项目负责人验收通过，正式生效；lifecycle 切换为 effective，审查结论 51/19/27/0/5/0 不变 | 架构负责人 | 项目负责人 |
