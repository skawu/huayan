---
doc_id: HY-SEC-THREAT-001
title: Huayan 威胁模型
locale: zh-CN
document_type: threat-model
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: security-compliance-owner
reviewers:
  - requirements-owner
  - architecture-owner
  - development-owner
  - qa-owner
approver: project-owner
approved_on: 2026-08-03
effective_on: 2026-08-03
last_reviewed: 2026-08-03
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1209"
  - "#1216"
  - "#991"
  - "#992"
  - "#1026"
generated_from: null
---

# Huayan 威胁模型

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-SEC-THREAT-001 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 安全合规负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

建立跨版本稳定的资产、信任边界、威胁和控制追踪，为安全需求、架构设计、测试与发布风险提供统一输入。

## 适用范围

覆盖工程与资产、Designer、Runtime/Backend、平台服务、协议适配、外部控制系统、扩展、AI 辅助、构建供应链和诊断材料。

## 目标读者

安全、需求、架构、开发、测试、发布、交付和运维人员。

## 保护目标

- 工程事实、模型、AssetPackage、Release Baseline、RuntimeSnapshot、RuntimePackage 及其版本和兼容关系。
- 身份、权限、凭据引用、信任材料和安全配置。
- Runtime 受控动作、在线变更、部署和审计链。
- 外部数据、协议连接、设备状态与控制结果。
- 构建依赖、安装树、发布制品和供应链材料。
- 日志、审计、故障诊断和用户可见状态。

## 信任边界

| 边界 | 不可信或较低信任侧 | 受保护侧 |
|---|---|---|
| B1 工程与资产导入 | 外部工程、Template、Sample Project、AssetPackage | Designer 文档会话与隔离资产候选 |
| B2 发布交接 | 可编辑 ProjectDocument 工作副本与未锁定依赖 | 固定工程修订、Release Baseline、RuntimeSnapshot 与 RuntimePackage 构建链 |
| B3 运行装载 | RuntimePackage 候选、部署配置、扩展与外部资源 | RuntimePackage 验证、Admission、Activation 与 RuntimeSnapshot 只读执行 |
| B4 联机写入 | Designer/用户请求 | Runtime/Backend、权限、外部控制约束 |
| B5 协议与数据 | 设备、网络、数据源 | Gateway/Adapter 与领域端口 |
| B6 扩展 | 插件、组件、脚本或模型资产 | 平台进程和工程事实 |
| B7 AI | 外部模型输入输出 | 决定性工程与运行路径 |
| B8 供应链 | 上游源码、制品与许可证 | 构建、安装与发布链 |
| B9 诊断导出 | 日志、审计、工程摘要 | 外部问题报告与支持渠道 |

## 包与发布信任边界

- AssetPackage 只承载资产、资源、依赖和兼容声明，进入工程前必须隔离、验证和登记；不得作为生产 Runtime 输入。
- RuntimePackage 是生产 Runtime 的唯一运行交付容器；ProjectDocument、固定工程修订、Release Baseline 和 RuntimeSnapshot 均不得绕过包构建与 Admission 直接进入生产执行。
- CPack 软件产品安装/分发包承载 Huayan 软件自身，不等于工业应用 RuntimePackage；软件安装成功不证明某个 RuntimePackage 已接纳或激活。
- 相同显示名称或版本字符串不能替代各对象的稳定身份、摘要、来源和完整性证据。

## 威胁目录

| ID | 威胁 | 主要边界 | 主要控制 | 需求追踪 |
|---|---|---|---|---|
| HY-THR-001 | 未授权主体执行敏感写入、部署或权限管理 | B4 | 可识别主体、最小权限、确认、审计、失败关闭 | HY-SEC-001～004 |
| HY-THR-002 | 工程、AssetPackage、RuntimePackage、扩展或软件产品包被篡改、替换、混淆或降级 | B1～B3、B6、B8 | 来源、稳定身份、摘要/签名能力、版本、兼容、包类型校验、拒绝导入/构建/接纳/加载 | HY-SEC-005、012 |
| HY-THR-003 | Designer 绕过 Runtime/Backend 直接连接现场设备 | B4、B5 | 离线基线、受控适配、外部许可与审计 | HY-SEC-004、006 |
| HY-THR-004 | 外部数据无效、重放、超时或依赖失效导致错误状态 | B5 | 输入校验、时效、序列、诊断与失败关闭 | HY-SEC-007、012 |
| HY-THR-005 | 凭据、客户数据或现场信息进入工程、日志、仓库或制品 | B1、B8、B9 | 分离引用、最小披露、扫描能力与导出审查 | HY-SEC-010、011 |
| HY-THR-006 | 审计被遗漏、伪造、篡改或无法关联主体和版本 | B2～B5、B9 | 结构化审计、完整性、访问控制与保留 | HY-SEC-003 |
| HY-THR-007 | 扩展获得过度权限或跨越进程/存储边界 | B6 | 能力声明、隔离、兼容、撤销、最小权限 | HY-SEC-005、011 |
| HY-THR-008 | 外部 AI 影响运行控制或泄露受保护数据 | B7 | 无控制权、数据边界、来源标识、确定性校验、可禁用 | HY-SEC-008 |
| HY-THR-009 | 不受控依赖、许可证或构建输入污染发布链 | B8 | 受控来源、锁定、离线准备、许可证与发布证据 | HY-SEC-005、010 |
| HY-THR-010 | 普通软件功能被错误宣传为功能安全或认证控制 | 全部 | 产品边界、声明审计、版本适用性和 Owner Gate | HY-SEC-009 |

## 威胁分析规则

1. 每个高影响变更必须判断是否新增资产、入口、信任边界或攻击面。
2. 控制必须连接需求、设计、实现和测试；文档声明不能代替执行证据。
3. 无法验证身份、权限、完整性或外部许可时必须失败关闭。
4. 运行安全与功能安全责任必须分开，不得把 UI 确认视为联锁。
5. 具体协议、算法、端口和部署拓扑由版本化威胁分析补充。

## 验证输入

- 权限和敏感操作场景测试。
- 无效、超时、重放、依赖失效与恢复测试。
- 工程、资产、插件和制品完整性/兼容测试。
- 日志、审计和诊断导出的敏感信息审查。
- 依赖来源、许可证、锁定和离线构建审计。
- 无 AI 运行与 AI 无控制权验证。

## 残余风险

无法在当前版本实现的控制必须记录影响、临时缓解、责任人、验证限制和后续 Issue；只有获得规定裁决后才可形成带风险发布结论。

## 约束与限制

本文是跨版本威胁基线，不包含可利用载荷、生产端点、客户拓扑、具体密码算法、端口清单或风险数值。版本、部署和行业差异必须由专项威胁分析补充。

## 相关文档与追踪

- [安全需求](../03-需求规格/安全需求.md)
- [安全开发生命周期规范](安全开发生命周期规范.md)
- [依赖与许可证基线](依赖与许可证基线.md)
- [系统上下文视图](../04-系统架构/系统上下文视图.md)
- [集成视图](../04-系统架构/集成视图.md)

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-08-03 | 区分 AssetPackage、Release Baseline、RuntimeSnapshot 与 RuntimePackage 信任边界 | 安全合规负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立跨版本资产、信任边界与威胁基线 | 安全合规负责人 | 项目负责人 |
