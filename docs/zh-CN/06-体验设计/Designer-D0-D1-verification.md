---
doc_id: "HY-UX-EVID-D0D1-20261105"
title: "Designer D0/D1 验证记录（#1177，2026-11-05）"
locale: "zh-CN"
document_type: "experience-evidence"
source_role: "canonical"
normative_level: "informative"
generation_mode: "manual"
lifecycle_code: "draft"
lifecycle: "草稿"
implementation_scope: "not-applicable"
document_revision: "1.0"
product_baseline: "历史原型（原文所列基线）"
owner: "ux-owner"
approver: "project-owner"
effective_on: null
approved_on: null
last_reviewed: "—"
review_due: null
classification: "internal"
retention_class: "product-lifecycle"
trace_links: ["#1177"]
---

# Designer D0/D1 验证记录（#1177，2026-11-05）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-D0D1-20261105 | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

历史 D0/D1 验证盘点，保留原始历史资料用于追溯。

## 适用范围

验证范围以内的构建与无头证据。

## 目标读者

研发与产品评审人员。

## 约束与限制

不得替代真实 GUI 验收。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


基线：`develop@7a56792f5a1974a73ab0455bc6e2db8278043ec9`（云端 compare 确认）。
本记录对应 #1177 comment 6648676666 的 D0/D1 任务。**本地构建、无头验证及源码盘点已执行；可见 GUI 与独立用户操作均为 NOT VERIFIED**。本记录是证据盘点，不是 D0/D1 产品验收通过证书。

## 执行环境与隔离探测
- 本地执行环境：Windows（具体版本及 Qt/MSVC Kit 的完整身份尚未在本记录提供）；CMake 工具路径 `C:/Qt/Tools/CMake_64`，构建 preset `win-msvc-debug-designer`。**CMake 工具目录不等于 Qt Kit 身份**。
- 隔离桌面探测：执行者报告 `qwinsta` 仅列出当前活动 `console` 与 `services`，**未发现可使用的第二个交互会话**。该命令本身不能证明机器上不存在 Hyper-V、VM 或其他隔离环境；这些环境是否可用尚无独立证据。
- **结论**：无隔离测试会话。按任务约束（不得未经允许抢焦点/覆盖 Human 桌面），**可见 GUI（D0/D1 真实 Qt 交互）由本 Agent 标 `NOT VERIFIED`，绝不冒充 PASS**；仅完成无头/安装/代码可完成事项，D0 候选交付 Human 独立隔离评审。

## 安装验证（D0 候选）
- `build.cmd dev --scope designer`：构建 + 安装成功，`install-smoke` OK，安装 1540 文件；安装报告 `build/reports/install-report.json`。
- **已构建的本地 DEBUG 程序**：`build/win-msvc-debug-designer/bin/HuayanDesigner.exe`（执行者报告约 5.5 MB，2026-11-05 构建）。该路径是本机输出位置，**不代表独立可分发的安装包或已通过真实可见启动**；当前不是经 D0 操作验收的候选制品。
- 注：当前为 DEBUG 预设；正式 D0/D1 安装候选如需 Release，需另跑 Release 预设（本任务未做，避免越界）。

## 工程闭环验证（无头，D1 可验证部分）
`build.cmd verify --scope designer`：**102 项全过，0 失败**（unit 54 + contract 6 + integration 7 + boundary 35，含 QML lint）。覆盖：
- 自动化条件下的工程磁盘往返与独立子进程加载（包括 binding_lifecycle 系列：P15 新增→保存→解绑→重开不复活；未访问页投影保真；Qt array-like 缓存分支）。这些测试**不等于用户通过真实 GUI 保存、完全退出并手动重开工程**。
- Binding 语义与来源/运行模式分离的代码层正确性。

## 产品级缺口盘点（代码层，可见交互 NOT VERIFIED）
| 切片/页面 | 状态 | 说明 |
|----------|------|------|
| P01/P02/P04 首屏/工程/模板 | 已实现（组件存在），**可见交互 NOT VERIFIED** | `HyWelcomePage`/`HyNewProjectDialog`/`HyHeaderToolBar` 已实现；视觉/截断/焦点待 Human 真实 GUI 评审 |
| P11 画布 | 已实现（组件存在），**可见交互 NOT VERIFIED** | `HyCanvasPanel` 工业资产/选择/属性检查器已实现 |
| P14 点位映射 | 已实现（prototype），**可见交互 NOT VERIFIED** | `point-import` prototype |
| P15 正式 Binding | 已实现 + 保存重开正确性已修复（#3073 已 merged） | 无头测试覆盖；可见交互 NOT VERIFIED |
| **P19 校验与问题中心** | **部分实现** | `runValidation()` 当前遍历 `objectBindings` 编辑投影，按 `tagManager.hasTag` 或固定 `tagCatalog` 检查 sourceRef，输出 `objectId` 和 `targetPageId:"P15"`，`jumpToIssue()` 可跳转到 P15。**这尚未证明能扫描未访问页面的全部正式 Binding，也未证明真实 GUI 的定位操作**；完整 Schema/引用/资产/发布校验仍未接入 |
| **P20 隔离模拟** | **实现路径有本地报告，真实交互 NOT VERIFIED** | 执行者报告有 MOCK 来源标识及 REAL 操作限制；本次没有可见界面或外部设备实测，不能仅据此宣布现场接入隔离已完成产品验收 |
| P23 构建/发布 | 显式 DEMO/Mock，非 D1 | 界面示例不代表真实产物 |

## D0/D1 可见 GUI（真实 Qt 操作）状态
- **D0（真实 GUI 3–5 分钟首屏/画布/Binding 导航、焦点/截断/误触）**：`NOT VERIFIED`——未获得可安全使用的隔离交互会话，本 Agent 不得抢 Human 桌面。DEBUG 程序已在本机产生；**尚未形成经 GUI 操作证明的 D0 候选交付**，待可用的独立桌面/设备完成实际演示。
- **D1（用户无命令行/源码/手工 JSON 的完整工程闭环 5–8 分钟）**：可见操作 `NOT VERIFIED`；自动化测试仅证明其覆盖的保存/跨进程加载、Binding 等局部工程契约，**没有证明完整用户动作链或真实 P19/P20 交互已通过**。

## 未验证部分（如实标注）
1. 可见 GUI 交互（D0/D1）——需 Human/未参与开发者在隔离桌面执行。
2. 真实非实现者试用——按任务要求必须由 Human 或独立开发者完成，CodeBuddy 自测不得冒充。
3. P19 完整 Schema/引用/资产校验——AT-02 壳未接入。
4. Release 安装候选——未构建。

## 约束遵守
未启用新增付费 API；未绕过权限；未改动 Designer 生产代码（本分支相对 develop 无源码 diff，仅此验证文档）；未关闭 #1177（仅 Refs）。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
