---
doc_id: ADR-HY-006
title: 源码目录、复用代码与进程装配边界
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: architecture-owner
reviewers: []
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
trace_links: ["#942", "#946", "#962", "#970"]
generated_from: null
---

# ADR-HY-006：源码目录、复用代码与进程装配边界

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-006 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

冻结顶层源码目录、可复用代码和独立进程的职责边界，消除旧 designer/runtime/shared 结构与现行 apps/services/src 结构并存造成的歧义，并为所有过渡目录建立唯一 Owner、目标层、迁移任务和退出条件。

## 适用范围

适用于仓库顶层目录规划、CMake 装配、模块依赖、跨进程契约、二次开发 SDK 和后续代码迁移。

## 目标读者

架构负责人、开发负责人、模块 Owner、构建维护者和代码评审人员。

## 决策

| 目录 | 唯一职责 | 禁止内容 |
|---|---|---|
| apps/ | 用户应用、Qt/QML UI、应用组合根与 UI Adapter | 可复用领域规则、后台服务实现 |
| services/ | 后台进程入口、配置、公开 API Adapter、健康检查与生命周期装配 | UI、可复用业务逻辑 |
| src/ | 可复用的标准 C++ 平台能力，不拥有独立产品进程身份 | 进程入口、产品 UI |
| schemas/ | 跨模块、跨进程、工程文件与适配器的机器契约 | 手工维护的第二份说明性镜像 |
| sdk/ | 面向二次开发者的稳定公开 SDK | 内部共享代码杂物 |
| deploy/ | 安装、编排、镜像、环境与现场交付资产 | 产品源码 |
| tests/ | 契约、单元、集成、系统测试与测试夹具 | 正式规范事实源 |
| tools/ | 构建、生成、迁移、质量与仓库治理工具 | 产品运行逻辑 |
| assets/ | 设计资产、产品资源与受控素材 | 运行逻辑 |

## src 依赖层级

依赖只允许由外向内：infrastructure、adapters、gateways、protocols、storage 可以依赖 application、runtime、domain、foundation；application 和 runtime 可以依赖 domain、foundation；domain 只能依赖 foundation；foundation 不依赖其他业务层。

src 中稳定的目标层包括 foundation、domain、application、runtime、gateways、protocols、storage、infrastructure 和 adapters。其他目录只能处于以下两类之一：

1. 经 ADR 明确职责和依赖方向的稳定专项目录；
2. 在机器治理表中登记 Owner、目标层、迁移 Issue 和退出条件的过渡目录。

不得继续由 common、shared、contracts、platform 或 model 等泛化名称兜底。

## 契约边界

- 跨进程和序列化契约只在 schemas 中建立机器事实源。
- C++ 端口与接口归入其所属领域或应用层，不建立无归属的第二公共层。
- services 可以依赖 src，src 不得依赖 services。
- apps 通过应用端口或公开契约使用核心能力，UI 类型不得进入领域层。
- Qt 接口只允许位于 apps 或职责明确的 Qt Adapter；Qt Adapter 不拥有领域规则。

## 过渡目录裁决

下表是人工可读裁决；`tools/architecture/boundaries.json` 的 `source_directory_governance` 是对应机器执行表。两者必须一致。

| 现存目录 | 当前 target/形态 | 状态与 Owner | 目标层 | 允许依赖要点 | 迁移任务 | 退出条件 |
|---|---|---|---|---|---|---|
| src/common | HuayanShared | transition；architecture-owner | domain、application、runtime、infrastructure、显式 Qt Adapter、apps | foundation 与对应内层；Qt 仅限 Adapter | #973、#1020～#1025、#975 | HuayanShared 退役，职责分层后删除目录 |
| src/contracts | HuayanShared 源文件列表中的 C++ 接口 | transition；application-architecture-owner | application、显式 Qt Adapter | foundation、domain、application；Qt 仅限 Adapter | #1021、#975、#1036 | Binding、Action、认证接口按所有权迁移或删除，目录清零 |
| src/iec61499 | huayan_iec61499_model | transition-specialized；iec61499-owner | domain/application/runtime/Qt Adapter 的 IEC 61499 子层 | 对应内层；核心禁止 Qt/HuayanShared | #976～#978 | 领域、序列化、Runtime 与 Qt 包装分层，旧根目录退出 |
| src/storage/rustfs | huayan_rustfs_interface | transition-specialized；storage-owner | storage、infrastructure/storage | foundation、application/storage | #959 | 存储端口与本地实现标准 C++ 化，Qt 例外删除 |
| src/platform/common | hy_common；HyValue | transition；foundation-owner | foundation | 仅标准库 | #1033 | HyValue 归入 foundation，hy_common 与旧目录删除 |
| src/model/project-model | hy_project_model | transition；engineering-model-owner | domain/engineering、application/engineering、runtime | foundation；Schema 只经适配器消费 | #973 | 不再形成第二工程持久化模型，ProjectDocument/RuntimeSnapshot 分层后删除旧 target/目录 |
| src/messaging | hy_messaging；EmbeddedBus | transition；runtime-architecture-owner | application/messaging、runtime/messaging、infrastructure/messaging | foundation、application、runtime | #1034 | 消息端口与进程内实现分离，调用方迁移后删除旧 target/目录 |
| src/tags | hy_tags | transition；runtime-data-owner | domain/tag、application/tag、runtime/tag | foundation、消息端口 | #1020 | Tag 值/质量/订阅/状态分层，协议和具体总线依赖反转后退出 |
| src/binding | hy_binding | transition；runtime-binding-owner | domain/binding、application/binding、runtime/binding | foundation、Tag 端口、domain/application/runtime | #1021 | Binding 规则与编排归位，服务只装配，旧 target/目录删除 |
| src/uibridge | HuayanUiBridge | transition-qt-adapter；qt-adapter-owner | src/adapters/qt、apps | application/runtime 与 Qt Core/Gui/Quick | #975 | 核心规则移出，Qt 对象操作留显式 Adapter，解除 HuayanShared 依赖并归位 |

`src/SceneGraph` 不存在于当前受控源码树，也未参与 CMake，不得继续作为现存目录或目标层登记。SceneGraph 只可作为模型概念或历史迁移输入；若未来需要源码目录，必须另行通过 ADR 和 Atomic Task。

## 机器治理要求

每个过渡目录必须在 `source_directory_governance` 中具备：

- 唯一路径和 transition 类状态；
- 唯一 Owner；
- 当前 target；
- 一个或多个目标层；
- 允许依赖和禁止依赖；
- 至少一个具体 GitHub Issue；
- 可验证的退出条件。

所有 Qt legacy exception 必须同时登记治理事实。`src/` 下新增任何名为 common、shared 或 contracts 的目录，在未登记上述信息前由 CI 阻断。

## 验证与门禁

- 阻断 services 到 apps、src 到 services、内层到 Qt 的反向依赖。
- 阻断未登记 Owner 的 common、shared、contracts 兜底目录。
- 阻断缺少目标层、迁移 Issue 或退出条件的过渡目录。
- 目录移动必须在稳定端口和回归测试建立后执行，不以重命名冒充架构迁移。
- 迁移完成的 PR 必须同步删除治理表中的过渡项和相关 legacy exception，避免永久豁免。

## 后果

进程身份、复用逻辑、机器契约和 Qt Adapter 各有唯一归属。旧目录只可在登记的迁移周期内保留，不能再获得目标架构地位，也不能继续新增能力。

## 约束与限制

本 ADR 只裁决边界、所有权和迁移状态；实际源码移动由表中 Atomic Task 独立完成。ProjectDocument 机器字段仍只以正式 Schema 为准，本 ADR 不定义字段或工程实例。

## 相关文档与追踪

- 阶段 B：GitHub Issue #942
- D2：GitHub Issue #946
- 过渡目录裁决：GitHub Issue #962
- 架构切换 Parent：GitHub Issue #970
- src/README.md
- services/README.md
- tools/architecture/boundaries.json

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-07-29 | 逐项裁决过渡目录 Owner、目标层、迁移任务和退出条件，并建立机器治理表 | 架构负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 按 D2 Owner 裁决冻结目录和进程边界 | 架构负责人 | 项目负责人 |
