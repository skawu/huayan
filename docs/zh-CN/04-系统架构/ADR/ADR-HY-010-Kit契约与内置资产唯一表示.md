---
doc_id: ADR-HY-010
title: Kit 契约与内置资产唯一表示
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, software-design-owner, qa-owner, security-compliance-owner]
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-07-30
review_due: 2027-01-30
classification: internal
retention_class: permanent-record
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#930", "#1000", "#1155"]
generated_from: null
---

# ADR-HY-010：Kit 契约与内置资产唯一表示

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-010 | 1.0 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | 2026-07-30 |
<!-- DOC-CONTROL:END -->

## 状态

**提议 / 待验收。** 本 ADR 随 Draft PR #1166 进入评审。只有 #1166 完成真实构建与契约测试、通过评审并合入 `main` 后，才允许将本文转为 `effective`；在此之前不得把本文描述为已批准或已生效事实。

## 目的

提出并验证 Kit、Template、Component、模型/对象定义、GraphicResource 与 AssetPackage 的稳定关系，消除 Schema、C++ 类型、硬编码 catalog、QRC 资源和工程资产仓储之间的并列事实源，使 AT-03 能够在本决策通过后基于唯一机器契约建立资产加载与视觉呈现。

## 适用范围

适用于 `schemas/assets/`、标准 C++ 资产领域投影、AssetRepository、AssetPackage、Designer 资产目录、Runtime 发布解析、内置资产交付和离线加载。

本提议不修改 ProjectDocument，不定义 RuntimePackage 物理格式，不批准插件、脚本或在线市场。

## 背景

当前仓库存在三类不一致：

1. `schemas/assets/kit.schema.json` 已定义 `objectTypes`、`methods` 和 `stateMachines`，但 `domain::assets::KitDefinition` 未形成完整投影；
2. Kit 和 Template 的 C++ 类型使用带版本的 `AssetReference`，Schema 仍使用无版本字符串引用；
3. 内置泵站资产同时由硬编码 `IndustrialAssetCatalog.h`、QRC/文件资源和工程资产仓储表达，缺少唯一目标表示。

若继续并存，Designer、Runtime、资产服务和测试可能读取不同内容，并以相同 Asset ID 产生不同语义。

## 备选方案

### 以硬编码 C++ catalog 作为内置资产事实源

不建议采用。行业资产内容属于版本化产品数据，不应通过重新编译才能更新，也不能绕过 Schema、Manifest、摘要和许可证校验。

### 以 QRC 目录和 QML 文件名作为资产事实源

不建议采用。QRC 是资源运输与只读挂载机制，不具备资产身份、版本、来源、依赖、兼容和完整性语义。

### 以 AssetRepository 数据模型替代 Component/Kit/Template Schema

不建议采用。`EngineeringAsset` 与 `AssetPackage` 是仓储和交付信封，应承载 canonical 定义及资源，而不是重新定义每类资产字段。

### 采用 Schema 唯一契约、C++ 完整投影、AssetPackage 统一交付

建议采用。持久化定义由 Schema 管理，C++ 提供无 Qt 的完整类型投影，AssetRepository 管理版本与来源，内置内容通过只读 AssetPackage 交付。

## 拟议决策

### 1. 唯一机器契约

- `schemas/assets/component.schema.json`、`kit.schema.json`、`template.schema.json` 作为对应资产定义的唯一持久化与交换机器契约。
- `domain::assets` 作为这些 Schema 的标准 C++20 类型投影，不得遗漏已批准字段，也不得独立增加持久化语义。
- Schema、C++ 投影和契约测试必须在同一 Atomic Task 中同步修改。

### 2. 稳定关系

| 概念 | 稳定职责 | 允许引用 | 禁止承担 |
|---|---|---|---|
| Component | Designer/Runtime 入口、可编辑属性、可绑定属性、动作和默认尺寸 | GraphicResource、模型/对象要求 | 工程实例、现场值、资产包元数据 |
| Kit | 场景级组合与能力入口，聚合版本化 Component 引用、Tag 模板、告警/趋势配置、对象类型、方法和状态机 | Component、对象/能力定义、资源依赖 | 用户工程、页面实例、RuntimePackage |
| Template | 生成工程或页面内容的复用定义 | 版本化 Kit 和 Component 引用 | 示例工程、可编辑工程根、运行包 |
| GraphicResource | SVG/PNG/QML 资源及锚点、尺寸、状态变体等资源元数据 | Component 或 AssetPackage | 模型语义、对象行为、工程事实 |
| AssetPackage | Manifest、canonical 资产定义、资源、依赖、兼容、摘要和许可证的交付容器 | Component/Kit/Template/GraphicResource | ProjectDocument、RuntimePackage、插件执行环境 |
| EngineeringAsset | AssetRepository 中的版本化资产记录信封 | 一个 canonical 定义载荷及资源引用 | 复制一套 Component/Kit/Template 业务字段 |

### 3. 版本化引用

- Component、Kit、Template 之间的引用至少包含稳定 `id` 与明确 `version`。
- 解析时不得静默选择最新版本；缺失版本、版本不匹配或相同 ID/版本内容摘要不同必须失败关闭。
- 来源与内容摘要由 AssetRepository/AssetPackage 信封管理，不写入页面显示名或文件名。

### 4. 内置资产唯一表示

内置资产的目标表示建议为随安装介质或离线资产库交付的只读 AssetPackage：

```text
Builtin AssetPackage
├── manifest
├── definitions/
│   ├── component*.json
│   ├── kit*.json
│   └── template*.json
├── resources/
├── licenses/
└── integrity evidence
```

- Manifest 登记包身份、版本、定义入口、资源、依赖、兼容、摘要和许可证；
- definitions 必须通过 `schemas/assets/` 校验，再转换为 `domain::assets` 投影；
- QRC 可以承载只读资源，但 Asset ID、版本、关系和兼容事实只能来自已验证定义与 Manifest；
- 内置资产只读；用户派生资产必须获得新的来源和身份，不覆盖安装资产；
- 离线模式使用同一包、同一 Schema 和同一校验链，不依赖在线服务。

### 5. 仓储信封与定义载荷

`domain::engineering::EngineeringAsset` 和 `AssetPackage` 继续负责来源、状态、依赖、资源、兼容、摘要和仓储生命周期。其定义载荷应明确声明资产类型，并且只包含一个通过相应 Schema 校验的 canonical 定义。

不得同时在仓储字段和定义 JSON 中维护两套名称、版本、依赖或入口事实；存在重复字段时必须指定单向派生规则并由测试验证。

### 6. 硬编码 catalog 的迁移身份

`IndustrialAssetCatalog.h` 与 `BuiltinRuntimeAssets.h` 仅作为当前过渡 bootstrap：

- 不再接受新增产品资产；
- 必须与 canonical Schema 投影保持一致并由契约测试覆盖；
- AssetPackage loader 可提供同等离线解析和 Runtime plan 后，应删除硬编码定义；
- 过渡代码不得被 AT-03 当作最终资产仓储或资产包格式。

## 兼容与验证要求

1. Schema 能验证 Component、Kit、Template 定义及版本化引用。
2. C++ 投影完整覆盖 Kit 的对象类型、变量、方法和状态机。
3. Validator 拒绝缺失依赖、版本不匹配、重复 ID、未知状态机和空状态。
4. 同一内置包在无网络环境中可重复加载并得到相同内容摘要与投影。
5. QML 只消费只读目录投影，不读取磁盘、不解析深层 JSON、不建立第二 catalog。
6. Runtime 只消费发布阶段锁定的资产结果，不从 Designer 可写目录执行任意资产。

## 后果

### 正向后果

- Kit Schema、C++ 和仓储职责形成单向映射；
- 内置与用户资产共享同一契约和校验链；
- AT-03 可以实现真实加载、错误状态和视觉证据，而无需硬编码假资产；
- 离线交付、版本锁定、升级和供应链验证拥有统一入口。

### 成本与迁移

- 现有字符串引用需要迁移为 `id + version`；
- 硬编码泵站 catalog 需要先补齐语义投影，再由 AssetPackage loader 替换；
- AssetRepository 信封与定义载荷的重复字段需要后续逐项消除；
- 现有 QRC 资源需补 Manifest、摘要、许可证和 definition 入口。

## 实施顺序

1. 对齐 `KitDefinition`、Validator 与 Kit/Template Schema；
2. 增加契约和版本引用测试；
3. 建立内置 AssetPackage 目录、Manifest 和离线验证；
4. 由 AT-03 将 Designer/Runtime bootstrap 切换到受控消费适配；
5. 删除硬编码产品资产定义；
6. 解锁并完成 AT-03 的状态合成和视觉资产交付。

## 约束与限制

本 ADR 不冻结 AssetPackage 文件扩展名、压缩格式、签名算法、生产存储、远端协议或插件 ABI。工程文件和 RuntimePackage 物理契约由 #1154 单独裁决。

## 相关文档与追踪

- [Huayan 模型与资产详细设计](../../05-软件设计/模型与资产详细设计.md)
- [ADR-HY-009：模型体系总体设计基线](ADR-HY-009-模型体系总体设计基线.md)
- `schemas/assets/component.schema.json`
- `schemas/assets/kit.schema.json`
- `schemas/assets/template.schema.json`
- GitHub Issue #1000、#1155
- Draft PR #1166

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-30 | 提议 Kit 契约、版本化引用与内置资产唯一表示，等待 #1166 验收和批准 | 架构负责人 | 待审核 |
