---
doc_id: ADR-HY-010
title: IEC 61499 控制扩展边界与 4diac FORTE 采用策略
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
reviewers:
  - product-owner
  - requirements-owner
  - software-design-owner
  - security-compliance-owner
  - qa-owner
approver: project-owner
approved_on: 2026-07-31
effective_on: 2026-07-31
last_reviewed: 2026-07-30
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1148"
generated_from: null
---

# ADR-HY-010：IEC 61499 控制扩展边界与 4diac FORTE 采用策略

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-010 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-31 | 2026-07-30 |
<!-- DOC-CONTROL:END -->

## 目的

裁决 IEC 61499 在 Huayan 产品与架构中的长期边界，明确现有自研 IEC 61499 实现的治理原则，以及未来采用 4diac FORTE 的条件，避免旧路线继续反向约束业务逻辑引擎和模型驱动主线。

## 适用范围

适用于 Huayan 产品定义、系统架构、软件设计、Runtime 实现、旧代码治理和未来控制扩展决策。本文不删除或修改现有代码。

## 目标读者

产品、架构、软件设计、Runtime、安全合规、测试和项目管理角色。

## 背景

仓库中已经存在 IEC 61499 类型、功能块、ECC、设备模型、SIFB 注册、序列化和 Runtime 集成等代码及旧路线材料。这些资产证明项目曾探索 IEC 61499 方向，但不自动构成当前产品主线或交付承诺。

Huayan 的核心目标是模型驱动工业应用的构建、运行、诊断和交付。业务逻辑引擎承担系统级业务组织，而 PLC、DCS、SIS 和设备控制器继续承担实时控制、安全联锁、保护和最终动作许可。

## 决策

IEC 61499 退出 Huayan 当前核心产品主线和默认业务执行链。

Huayan 不继续以自研完整通用 IEC 61499 Runtime、工程编辑器和第三方私有功能块兼容生态为主要方向。已有 IEC 61499 代码不再作为业务逻辑引擎、ProjectDocument 或 Runtime 核心架构的默认前提。

未来确有 IEC 61499 控制运行需求时，优先评估通过成熟 Runtime 集成；4diac FORTE 是当前优先候选，但任何正式采用仍须满足明确产品场景、部署边界、接口契约、安全责任、维护成本和验证证据。

## 当前产品边界

Huayan 当前主线为：

```text
模型驱动工程语义
  → Designer 工程构建与验证
  → 业务逻辑引擎和其他发布语义
  → Runtime 受控执行与运行解释
  → Binding、Action、Alarm、Trend、History 和 Adapter
```

IEC 61499 不作为：

- 普通用户默认业务设计语言；
- Designer 当前核心工程模型；
- Runtime 默认业务逻辑执行机制；
- Huayan 必须兼容的第三方控制器生态；
- 当前版本交付能力或对外承诺。

## 未来 4diac FORTE 采用条件

4diac FORTE 只有在以下条件同时满足时，才可进入正式产品或项目基线：

1. 存在明确的边缘控制节点、自研控制器或可部署控制 Runtime 场景；
2. 该场景确需 IEC 61499 事件驱动分布式控制语义，不能由现有控制器或业务逻辑引擎合理承担；
3. FORTE 作为独立控制责任边界部署，不把安全联锁和功能安全责任转移给 Huayan Designer 或 Runtime UI；
4. Huayan 与 FORTE 之间使用版本化、可测试、可诊断的受控 Adapter 或发布接口；
5. 自定义功能块、SIFB、设备资源和部署模型具有来源、版本、兼容和验收依据；
6. 目标硬件、工具链、运行稳定性和维护责任得到版本验证；
7. 经产品、架构、安全和发布评审批准。

## 与业务逻辑引擎的关系

业务逻辑引擎负责工业应用系统级业务，IEC 61499 Runtime 可能负责特定控制节点中的设备级或分布式控制逻辑。两者不得维护同一业务或控制事实的双重权威定义。

如未来集成 FORTE：

- Designer 可通过受控扩展或发布接口配置允许公开的控制能力，但不默认成为完整 4diac IDE 替代品；
- 业务逻辑引擎通过工程对象、Action、Event 和 Adapter 使用已批准控制能力，不直接解释功能块网络；
- FORTE 执行其批准的控制应用，并通过受控接口返回状态、事件和结果；
- 控制节点的实时性、保护、资源部署和功能块执行由对应控制 Runtime 负责；
- Huayan 继续提供上层运行呈现、系统级协同、诊断、版本和交付追踪。

## 现有代码治理

本 ADR 不直接删除、移动或重写现有 IEC 61499 代码。后续独立治理任务必须逐项盘点：

- 是否参与默认构建；
- 是否参与 Runtime 默认启动和装载；
- 是否进入 ProjectDocument 或发布契约；
- 是否被测试、发布门禁、OpenSpec、旧路线图或 Agent 任务引用；
- 是否具有可复用的通用类型、算法或测试价值；
- 继续保留、隔离为实验、迁移到可选扩展或删除的成本与风险。

在专项治理完成前：

- 禁止新增以自研通用 IEC 61499 Runtime 为目标的功能；
- 禁止将现有目录和构建目标表述为当前产品能力；
- 禁止让旧路线图和 OpenSpec 覆盖当前中文 canonical 文档；
- 允许为解除默认依赖、修复构建和保留可验证实验基线进行必要维护。

## OpenSpec 与旧路线

`docs/zh-CN/` 继续作为中文人类可读 canonical 文档体系。OpenSpec、旧 roadmap、归档方案和历史任务只能作为迁移输入、工具适配材料或变更提案，不得与当前产品和架构文档平行维护第二套 IEC 61499 主线事实。

后续治理应为旧路线增加替代、撤销或迁移指针，并检查 Agent 是否仍以旧规格生成任务。

## 后果

- 业务逻辑引擎和模型驱动主线不再依赖自研 IEC 61499 内核。
- 现有 IEC 61499 代码进入专项盘点和治理，不因本 ADR 自动删除。
- 当前版本不承诺 IEC 61499 工程编辑、执行或第三方生态兼容。
- 未来采用 FORTE 属于可选控制扩展，必须独立立项和验证。
- Huayan 与外部控制 Runtime 通过受控工程对象、Action、Event、Adapter 或发布接口协作，不形成持久化双写。

## 约束与限制

本文不选择具体 FORTE 版本、通信协议、部署硬件、功能块库、SIFB 接口或发布格式；不修改现有代码和构建配置；不声明任何 IEC 61499 或功能安全认证。

## 相关文档与追踪

- [业务逻辑引擎定位与架构边界](ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- [产品边界与非目标](../../02-产品定义/产品边界与非目标.md)
- [Runtime 架构](../Runtime架构.md)
- [集成视图](../集成视图.md)
- GitHub Issue #1148
- `src/iec61499/`
- `apps/runtime/src/core/iec61499/`

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-30 | 裁决 IEC 61499 退出当前主线并建立 4diac FORTE 可选扩展条件 | 架构负责人 | 项目负责人（已通过） |