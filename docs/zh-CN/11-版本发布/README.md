---
doc_id: HY-DOC-CAT-11
title: 版本发布
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-version-bound
document_revision: "1.0"
product_baseline: all
owner: release-owner
reviewers: [product-owner, security-compliance-owner, qa-owner, operations-owner]
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-07-29
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#932", "#948", "#1015", "#1037"]
generated_from: null
---

# 版本发布

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-11 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 发布负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 版本标识、兼容、支持、发布构建、制品验证和最终裁决的唯一中央入口。

## 适用范围

覆盖版本计划、候选、正式发布、补丁、兼容矩阵、支持声明、制品和发布证据。

## 目标读者

项目负责人、产品、开发、QA、安全、发布、交付、运维和用户文档维护者。

## 本类别内容

- [版本策略](版本策略.md)（已生效）
- [兼容策略](兼容策略.md)（已生效）
- [支持策略](支持策略.md)（已生效）
- [发布构建与制品验证规范](发布构建与制品验证规范.md)（已生效目标基线）

## 版本状态与获取

2026-12-23 公开仓库事实核对（状态快照，不构成新版本批准；实时记录见 [GitHub Releases](https://github.com/skawu/huayan/releases) 与 [Git tags](https://github.com/skawu/huayan/tags)）：

| 记录 | 可取得的内容与限制 |
|---|---|
| [V0.1.0.0 历史源码发行](https://github.com/skawu/huayan/releases/tag/v0.1.0.0) | 2026-05-27，源提交 `d3c0bf7`，Runtime 最小可信闭环，mock 数据。Release 未上传安装资产；无正式生产部署验证。 |
| [v0.3.0.0 历史标签](https://github.com/skawu/huayan/tree/v0.3.0.0) | 源提交 `7c10afa`，仅有 Git tag，没有对应 Release。不补造历史发行、不改动已存在标签。 |
| [D1 代表性历史开发预发布记录（1460622e）](https://github.com/skawu/huayan/releases/tag/d1-candidate-1460622e) | 原 SHA `1460622e`，Windows MSVC Debug / Qt 6.8.3；记录曾上传试用 ZIP、README、版本说明与 SHA-256 清单。真实 MQTT live link、生产签名及可见桌面人工体验未认定通过。仅作历史事实，不是最新或完整候选列表，不代表当前候选或正式产品；不建议下载或部署旧候选资产，2026-12-23 已撤下五项历史评测签名套件附件（原预发布记录及其他附件保留），它们不属于用户获取入口；撤下不代表旧副本或信任锚风险已经消除，禁止将历史评测套件以及仍信任旧评测锚的候选二进制用于现场或生产。 |
| 当前开发线 | 源码 CMake 构建标识 `0.8.2.1` 以及 CHANGELOG 中的历史研发标题不是发行状态；main/develop 源码配置仍为 Qt 6.8.3。Qt 6.12.1 迁移候选为独立开发基线，尚无正式发行产品包与支持矩阵。 |

历史标签对应的内部构建标识可能与标签不一致，只作为历史事实保留。对需要可安装软件的用户，不以源码 ZIP、临时 Actions 制品、Debug 试用包或旧候选替代正式安装包。发行渠道和支持口径未批准时不承诺生产使用、支持期限或 SLA。

## 正式版本交付准入索引

本节把已有[版本策略](版本策略.md)、[发布构建与制品验证规范](发布构建与制品验证规范.md)、[兼容策略](兼容策略.md)、[支持策略](支持策略.md)、[测试验收](../10-测试验收/README.md)和[部署运维](../09-部署运维/README.md)的要求组织为单一版本交付记录的核对入口，不另设审批体系、不改变已有批准门禁。

| 同一版本必须给出的可核查结果 | 事实源与准入边界 |
|---|---|
| 版本与范围 | 项目批准的四段版本号、功能和交付范围、源码 commit、CMake 产品版本/界面显示版本、Git tag、Release 及版本说明保持一致；迭代结束、路线图候选、构建号和 CHANGELOG 均不自动构成发行。 |
| 构建与制品 | 每个批准的平台/架构/编译器及 Qt Kit 使用同一冻结源码和统一 `build.cmd release` 路径，记录 CPack 包、安装文件清单、独立解包复验、SHA-256、SPDX SBOM、第三方许可证及依赖来源；缺实际包或摘要不得标记发布。 |
| 用户可操作产品 | Designer 真实工程创建、编辑、保存和完全退出重开；Runtime 消费正常发布链生成且通过接纳的 RuntimePackage，验证批准范围内的真实数据、断链及恢复；交付范围内的行业样例及公共 SDK（若该版本明确承诺）均须可获取、可运行/构建且逐项验证。不得把模拟、样例源码或内部测试程序当作已交付用户结果。 |
| 安装与维护 | 对每个承诺平台提供可照做的安装、启动、升级、数据备份、恢复、回退、卸载和诊断说明；在干净目标环境进行适用验证，不依赖核心研发人员直接修改内部文件。 |
| 安全与支持 | [SECURITY.md](../../../SECURITY.md) 与依赖/许可证审查、签名及信任边界、安全披露渠道、兼容和支持矩阵、已知限制/缓解措施、残余风险均按具体版本实证或明确未承诺。软件产品制品与工业应用 RuntimePackage 分开，不因软件包校验通过即授权现场发布/控制。 |
| 正式批准与公开入口 | 上述必要证据完整且实际通过后由 Human/项目负责人作最终发布裁决，按受控流程建立 tag 和 Release、上传同源正式资产与版本说明，并同步中英文 README、CHANGELOG 及版本化用户说明。未批准或证据不足时仍为开发/候选状态，不自动合并、签发或发布。 |

应用范围及具体功能按批准的版本路线决定，未承诺 SDK、现场部署、跨行业能力或其他平台不应为凑齐清单而虚构资产/测试。不为本表提前开全量测试；按正式候选的实际变更和批准范围收口后执行相称的集成与制品验证。

## 发布判定

具体版本必须同时满足批准范围、验证/UAT、兼容支持声明、制品/部署/安全证据和残余风险处置；最终由项目负责人或获授权代理作 GO / NO-GO / GO WITH RISKS 裁决。通用规范生效不代表版本已发布。

## 约束与限制

本类别不批准当前发布版本、日期、渠道、平台矩阵、支持期限、签名或自动更新；单版本记录不得复制并改写通用架构/运维事实。

## 相关文档与追踪

- [测试验收](../10-测试验收/README.md)
- [部署运维](../09-部署运维/README.md)
- [安全合规](../08-安全合规/README.md)
- GitHub Issue #1037

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 建立 C15 版本发布入口并关闭 P0-REL | 发布负责人 | 项目负责人 |
| 0.3 | 2026-07-29 | 根据 D6 更新发布构建规范状态 | 发布负责人 | 项目负责人 |
