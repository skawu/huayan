---
doc_id: HY-PROD-DEF-001
title: Huayan 产品定义
locale: zh-CN
document_type: product-definition
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: current-and-target
document_revision: "1.2"
product_baseline: all
owner: product-owner
reviewers:
  - architecture-owner
  - engineering-management-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-08-10
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes:
  - docs/01-product/product-definition.md
  - docs/01-product/product-rebaseline.md
  - docs/00-project/product-target_CN.md
trace_links:
  - "#1209"
  - "#1216"
  - "#986"
generated_from: null
---

# Huayan 产品定义

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-DEF-001 | 1.2 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-08-10 |
<!-- DOC-CONTROL:END -->

## 目的

建立 Huayan 产品定位、核心问题、价值主张、产品组成和演进原则的唯一正式定义，为需求、架构、设计、实现、交付和对外表达提供上位依据。

## 适用范围

适用于 Huayan 全产品生命周期。具体版本范围、实现状态、接口字段和发布承诺分别由需求、机器契约、测试证据和发布基线定义，不在本文重复维护。

## 目标读者

项目负责人、产品与业务人员、架构与开发人员、体验设计人员、测试与交付人员、生态扩展者和对 Huayan 进行说明的维护者。

## 产品定位

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。

Huayan 采用组态方式构建工业应用的用户交互界面，并提供设计器（Designer）与运行时（Runtime）两种形态。Designer 面向工业应用的设计、配置、校验与发布准备，Runtime 面向已发布工业应用的加载、运行与现场交互。

Designer 与 Runtime 共享统一的模型、工程、发布和运行语义，共同构成工业应用从设计到运行的完整生命周期。

## 核心问题

Huayan 解决的核心问题是：如何让工业应用从场景与需求出发，经由统一工程模型进入设计、运行和验证，并最终沉淀为可复用、可诊断、可交付的工程资产。

产品主链为：

```text
工业场景与需求 → 工程模型 → 设计与配置 → Runtime 执行与验证 → 发布交付 → 资产复用
```

任何进入产品主线的能力都应能够落到上述链路中的明确位置，并具有模型承载、运行语义、验证方式或交付价值；不能形成闭环的孤立功能不作为平台核心能力。

## 核心价值

| 价值 | 定义 |
|---|---|
| 模型一致 | Designer、Runtime 和平台服务围绕同一工程事实协作，减少画面、配置、运行逻辑和交付资料之间的分叉。 |
| 工程可验证 | 模型、数据、事件、动作和运行结果具有明确校验与诊断入口，使“能编辑”进一步成为“能运行、能证明”。 |
| 本地可运行 | 核心工程构建和运行不以持续连接云服务为前提，适应工业现场、边缘设备和受限网络环境。 |
| 资产可复用 | 页面、组件、模型、模板、适配器和交付规则可受控沉淀，降低同类工程重复建设成本。 |
| 平台可扩展 | 通过稳定模型、契约、适配边界和服务边界扩展行业能力，避免把项目特例固化为平台内核。 |

## 产品组成

| 组成 | 产品职责 |
|---|---|
| Designer | 面向工业应用工程的设计与配置环境，负责工程建模、界面与资产编排、数据/绑定/动作等配置、校验和发布准备。 |
| Runtime | 接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，负责运行呈现、状态订阅、动作闭环、诊断及现场运行相关能力；不直接装载可变 ProjectDocument。 |
| 工程模型与契约 | 规定跨 Designer、Runtime、服务和工具共享的工程语义；字段级事实只由 `schemas/` 等机器源定义。 |
| 平台服务 | 为工程、资产、运行、适配、存储、发布和治理提供受控的进程与能力边界。 |
| 工程与行业资产 | 承载可复用组件、模板、模型、适配与交付资产；具体成熟度由能力地图和验证证据判定。 |

## 当前态与目标态

- 当前态：仓库已经形成 Designer、Runtime、工程契约、分层源码和目标服务目录等平台骨架；各能力的完整性和可交付性并不相同，不能因存在目录、目标或文档即宣称已经实现。
- 目标态：围绕统一工程模型形成从构建、运行、验证到交付和复用的稳定闭环，并允许行业能力通过受控资产与扩展边界进入平台。

当前实现成熟度以《产品能力地图》及其引用的机器源、测试和发布证据为准；路线图和 Backlog 不得替代当前事实。

## 产品原则

1. 模型先于界面特例：跨工程能力先形成模型和契约，再进入 Designer、Runtime 或服务。
2. Runtime 可执行：设计能力必须有清晰的运行语义或交付语义，不能停留在孤立编辑效果。
3. 当前与目标分离：目标能力、规划能力和实验能力必须显式标识，不包装成当前已交付能力。
4. 本地优先而非本地限定：核心可离线运行，同时允许通过适配器和服务集成外部系统。
5. 行业复用而非单行业绑定：优先用真实行业场景验证，但平台定义不被任一单一行业、单一界面或单一部署模式窄化。
6. 契约唯一：持久化格式、接口和字段以机器事实源为准，正式产品文档不复制具体实例或示例载荷。

## 约束与限制

- 本文不构成具体版本的功能承诺、性能承诺、生产适用声明或行业合规声明。
- 本文不定义 ProjectDocument 字段、服务部署清单、构建参数或测试数量。
- 本文以模型驱动工业应用平台的统一定位为准，不以单一行业、单一界面或单一部署模式替代平台整体定位。
- 产品定位变化必须由项目负责人裁决，并同步评估需求、架构、README、能力地图和对外表达。

## 相关文档与追踪

- [产品边界与非目标](产品边界与非目标.md)
- [角色与利益相关方](角色与利益相关方.md)
- [产品能力地图](产品能力地图.md)
- [ProjectDocument 持久化契约 ADR](../04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md)
- `docs/manifest.yaml`
- GitHub Issue #986

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.2 | 2026-08-10 | 统一产品定位与 Designer/Runtime 形态表述，承接 Owner 冻结三段文字 | 产品负责人 | 评审中 |
| 1.1 | 2026-08-03 | 统一产品定义中的 RuntimePackage 生产装载语义 | 产品负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 合并旧产品定义、目标规格和重基线材料，建立唯一产品定位与价值链 | 产品负责人 | 项目负责人 |
