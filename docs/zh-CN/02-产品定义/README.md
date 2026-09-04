---
doc_id: HY-DOC-CAT-02
title: 产品定义
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.4"
product_baseline: all
owner: product-owner
reviewers:
  - requirements-owner
  - architecture-owner
  - ux-owner
approver: project-owner
approved_on: 2026-08-28
effective_on: 2026-08-28
last_reviewed: 2026-09-04
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes:
  - docs/01-product/README.md
  - docs/01-product/README_CN.md
trace_links:
  - "#932"
  - "#986"
  - "#988"
generated_from: null
---

# 产品定义

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-02 | 1.4 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | 2026-08-28 | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 产品定位、边界、角色、能力和场景/业务架构的统一入口，回答 Huayan 为什么做、为谁做、承担什么以及当前与目标能力如何区分。

## 适用范围

覆盖 L0 产品事实与 L1 场景业务入口。必须级软件需求、技术架构、实现细节和动态路线图分别进入需求、架构、设计与 GitHub 协作载体。

## 目标读者

项目负责人、产品与业务人员、需求与架构人员、体验设计人员、交付人员和生态扩展者。

## 已生效产品事实

- [Huayan 产品定义](Huayan产品定义.md)：平台定位、核心问题、价值、组成和产品原则。
- [产品边界与非目标](产品边界与非目标.md)：平台责任、外部系统边界、SCADA/HMI 边界和需求准入。
- [角色与利益相关方](角色与利益相关方.md)：核心用户、扩展角色、利益相关方和任务链。
- [产品能力地图](产品能力地图.md)：稳定能力域、成熟度口径、当前基线和目标关系。

上述四份文档共同闭环 P0-PROD，但每个事实主题仍只有一份 canonical 文档；摘要不得替代源文档。

## 已生效场景与业务事实

- [场景架构总览](场景架构总览.md)：场景定义、分类维度、生命周期、行业治理与准入。
- [业务架构总览](业务架构总览.md)：端到端价值流、业务能力、业务对象及核心/行业/交付边界。
- [行业覆盖与场景产品化](行业覆盖与场景产品化.md)：行业覆盖轴（门类→细类→完整应用场景）及其与场景抽象轴、资产轴的正交关系和产品化闭环。

上述三份文档闭环 P0-BIZ。旧 `docs/01-product/`、`docs/huayan/` 与归档材料已退出当前树，只作为 Git 与 Issue/PR 中的历史迁移证据，不承担当前产品或业务架构事实。

行业覆盖的**行业门类/行业细类**是市场分类，不是场景层级；场景抽象层级仍以《场景架构总览》的"平台参考/行业模式/项目实例"为准，二者不可混用。

## 已生效 V1.1 产品详细设计与资产事实

- [V1.1 产品详细设计基线](V1.1产品详细设计基线.md)：V1.1 五个功能需求下 18 个 Feature 的已冻结产品语义、DDG-00~06、事实所有权模型、G-D1/G-D2/G-D3、生命周期与关系总表、实施交接边界。
- [V1.1 行业资产与可复制交付基线](V1.1行业资产与可复制交付基线.md)：V1.1 六类通用 Kit、通用 UI 资产、三套商业行业模板、聚焦验证资产、Adapter/Plugin 契约基线与 Promotion/兼容性规则。

上述两份文档是 V1.1（V1.1.0.0）版本级产品事实入口，语义来自 GitHub Issue `#2456`、`#2457`–`#2483`（设计侧）与 `#2437`、`#2486`（资产侧）。它们不修改 V1.1 五个功能需求及 V1.1→V1.3/14 的功能需求边界，也不引入任何实现 WBS 或 Atomic Task。

## V1.1 行业映射、Asset、Adapter 与 Solution 产品详细设计事实

- [目标行业场景与 Huayan 产品能力映射](目标行业场景与Huayan产品能力映射.md)（`HY-PROD-INDMAP-001`）：13 个目标行业场景簇的逐场景技术特征与产品能力映射、跨行业复用清单、技术特征→60 Feature 追踪矩阵与 Gap 分类规则。
- [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）：14 个跨行业参考资产候选、依赖图、公共 UI/组件资产与 10 类公共 Case 模板、3 套商业模板与 5 套 Track-B 模板装配关系、资产强制定义项与晋升规则。
- [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）：Tier A 6 类完整产品契约、Tier B 5 类标准 profile、Tier C 4 类进入模板、三商业样板 Adapter 矩阵与 Runtime 降级行为。
- [煤矿生产运行与调度中心 Solution Product DDG](煤矿生产运行与调度中心SolutionProductDDG.md)（`HY-PROD-SOL-COAL-001`，样板 A1）。
- [水务厂站网联合运行与调度 Solution Product DDG](水务厂站网联合运行与调度SolutionProductDDG.md)（`HY-PROD-SOL-WATER-001`，样板 A2）。
- [港口干散货生产运行协同 Solution Product DDG](港口干散货生产运行协同SolutionProductDDG.md)（`HY-PROD-SOL-PORT-001`，样板 A3）。

上述六份文档是 V1.1 行业产品化事实入口，语义来自 GitHub Issue `#2440`–`#2442`、`#2538`–`#2543`。它们不修改 V1.1 五个功能需求及 V1.1→V1.3 / 14 的功能需求边界，不创建任何产品版本或 Feature 实体，也不引入实现 WBS 或 Atomic Task。

行业分组 Track A / Track B / Expansion 只是规划与交付批次分组，**不构成**行业覆盖轴或场景抽象轴的层级；行业覆盖层级仍以《行业覆盖与场景产品化》为准。

## 约束与限制

- Huayan 必须定义为模型驱动工业应用平台，不得降格为普通 SCADA/HMI。
- 当前能力、目标能力和版本承诺必须分开；路线图、目录和构建目标不证明已经交付。
- 本目录不得复制 ProjectDocument 字段、具体工程实例、服务细目或动态任务清单。

## 相关文档与追踪

- [需求规格](../03-需求规格/README.md)
- [系统架构](../04-系统架构/README.md)
- [中文文档中心](../README.md)
- `docs/manifest.yaml`
- GitHub Issue #986

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.4 | 2026-09-04 | 增加行业映射、行业 Asset 产品基线、Adapter/Plugin 约束与煤/水/港三份 Solution Product DDG 入口（HY-PROD-INDMAP-001、HY-PROD-ASSET-002、HY-PROD-ADAPTER-001、HY-PROD-SOL-COAL-001、HY-PROD-SOL-WATER-001、HY-PROD-SOL-PORT-001） | 产品负责人 | 项目负责人 |
| 1.3 | 2026-08-31 | 增加 V1.1 产品详细设计基线与 V1.1 行业资产与可复制交付基线入口（HY-PROD-DESIGN-001、HY-PROD-ASSET-001） | 产品负责人 | 项目负责人 |
| 1.2 | 2026-08-28 | 增加行业覆盖与场景产品化入口，说明行业覆盖轴与场景抽象轴的正交关系 | 产品负责人 | 项目负责人 |
| 1.1 | 2026-07-29 | 增加 P0-BIZ 场景与业务架构入口 | 产品负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立四项 P0-PROD 唯一事实入口并隔离后续 P0-BIZ | 产品负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立产品定义类别入口 | 文档治理负责人 | 待审核 |
