---
doc_id: HY-USER-DES-001
title: Huayan Designer 用户指南
locale: zh-CN
document_type: designer-user-guide
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: user-documentation-owner
reviewers:
  - product-owner
  - architecture-owner
  - qa-owner
  - operations-owner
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
  - "#1214"
  - "#930"
  - "#1039"
generated_from: null
---

# Huayan Designer 用户指南

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-USER-DES-001 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 用户文档负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

指导应用工程师按已批准的工程价值流使用 Designer，并清楚区分当前入口、目标工作区和受控联机边界。

## 适用范围

覆盖工程会话、页面与对象编辑、模型/资产消费、校验、预览、发布、长任务和受控联机。

## 目标读者

应用工程师、模板/资产维护者、系统集成人员、交付工程师和验收人员。

## 使用前准备

从对应版本文档确认支持平台、安装方式、启动入口、制品摘要、示例/模板、已知限制和验证状态。准备可写工作区及批准的工程/资产来源；不要把客户秘密、现场连接或机器绝对路径写入工程。

## 工作区与流程

Designer 的目标一级工作区为 #930 冻结的七项工作区；具体名称、页面数量和可用性以版本说明为准。通用流程为：

1. 建立或打开工程会话，读取校验与兼容结果。
2. 在批准工作区导航，不以 QML 文件结构理解产品功能。
3. 通过编辑命令修改页面、组件、点位、规则或其他工程事实。
4. 从受控资产包选择定义并显式实例化；实例与来源资产不隐式双向同步。
5. 持续校验引用、Schema、冲突和发布前条件。
6. 预览仅消费当前会话的可验证快照，不替代发布。
7. 发布先固定 Release Baseline，再派生 RuntimeSnapshot 并构建 RuntimePackage，供生产 Runtime 只读装载；Runtime 不直接装载 Designer 工作副本。

## 工程会话与保存

编辑应进入命令/事务与撤销重做边界；界面控件不能直接持久化。保存前检查未提交编辑、引用、冲突和校验结果；保存采用原子替换与可判断恢复。出现未知字段、版本不兼容或引用损坏时停止并保留原工程，不静默补值或丢失语义。

## 资产与模板

资产具有来源、版本、兼容与完整性。用户选择资产后创建工程实例；后续升级必须显式比较、评审和应用。内置示例、行业材料和模板不定义平台唯一边界，也不能直接充当正式 ProjectDocument 实例事实源。

## 校验、预览与发布

- 校验：报告错误、警告、来源和修复位置；没有结果时不能称通过。
- 预览：用于检查布局和行为，仍处于 Designer 会话边界。
- 发布：固定 Release Baseline，派生 RuntimeSnapshot 并构建 RuntimePackage；构建、部署、接纳和激活分别留证，成功不由界面提示单独证明。

## 离线与受控联机

离线工程构建是基线。联机读取/调试必须通过 Runtime/Backend 和批准契约；写入或在线变更必须经过身份、权限、影响确认、外部安全联锁结果与审计。Designer 不直接连接设备、数据库、对象存储或工业协议，也不承担功能安全。

ChangeSet 回流必须显式比较、评审和应用到工程会话，不允许运行状态自动改写工程事实。

## 错误与长任务

长任务显示输入、阶段、进度、取消/重试和最终结果；关闭界面不能伪造取消成功。失败至少区分工程/Schema、引用/资产、兼容、权限/连接、发布/制品和基础设施。保留最小脱敏诊断，按故障指南升级处理。

## 当前、目标与版本限定

- current：应用入口、工程模型和部分编辑/运行桥接可证明存在，成熟度以版本证据为准。
- target：G1-G7 页面/工作区、Application Service、ViewModel、QML hard seam、ChangeSet 和发布流程。
- transition：QML/JS 直连、控制器直连、字段镜像和阶段性在线桥接需要迁移。
- version-bound：具体启动命令、菜单名称、快捷键、示例、支持平台和在线连接。

## 约束与限制

本指南不保证当前版本实现所有目标工作区，不提供生产连接、秘密或 ProjectDocument 实例，不授权绕过校验、权限、Runtime/Backend 或外部安全系统。

## 相关文档与追踪

- [用户文档总览](用户文档总览.md)
- [Designer 架构](../04-系统架构/Designer架构.md)
- [Designer 核心详细设计](../05-软件设计/Designer核心详细设计.md)
- [配置管理指南](../09-部署运维/配置管理指南.md)
- GitHub Issue #1039

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-08-03 | 对齐发布基线、RuntimeSnapshot 与 RuntimePackage 使用说明 | 用户文档负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 Designer 角色任务与受控联机指南 | 用户文档负责人 | 项目负责人 |
