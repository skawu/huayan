---
doc_id: "HY-UX-EVID-20261111-ICON"
title: "包 A · Designer 应用图标与品牌一致性（2026-11-11）"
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

# 包 A · Designer 应用图标与品牌一致性（2026-11-11）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261111-ICON | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

应用图标与品牌一致性证据，保留原始历史资料用于追溯。

## 适用范围

当时的矢量源、图标和窗口证据。

## 目标读者

研发与产品评审人员。

## 约束与限制

不构成新的商标或正式设计批准。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


## 交付物
- **可编辑矢量源**：`assets/branding/huayan-designer-icon.svg`
  - 母题取自已批准品牌 `assets/branding/huayan-logo-single.png`（蓝色等轴立方体 + 开口门洞），
    **仅派生应用图标，未改动公司正式商标**（顶栏 Logo 仍用正式图）。
  - 品牌蓝：顶 `#2E9BFF` / 左 `#1B4FD8` / 右 `#2E7BF0`；透明底，粗几何面 + 白色“门洞”负空间。
- **多尺寸透明 ICO**：`apps/designer/huayan-designer.ico`
  - 含 **16/20/24/32/48/64/128/256** 真实逐尺寸帧（非单图缩小），脚本解析确认 8 条目。

## 一致性入口（同一 .ico，杜绝多图标）
- `apps/designer/app_icon.rc`：`IDI_ICON1 ICON "huayan-designer.ico"` → EXE 资源（Explorer / 任务栏 / Alt-Tab）。
- `resources.qrc:232`：`alias huayan-designer.ico` → `:/huayan-designer.ico`。
- `apps/designer/src/main.cpp:101`：`app.setWindowIcon(QIcon(":/huayan-designer.ico"))`（Qt 窗口图标）。
- 工作台顶栏 Logo：仍为正式品牌图 `huayan-logo-single.png`（未改；同源同色，视觉一致）。
- 打包（可选 NSIS，仅当存在 `makensis`）：`cmake/package/Packaging.cmake` 已设
  `CPACK_NSIS_MUI_ICON` / `CPACK_NSIS_MUI_UNIICON` 指向该 .ico；快捷方式指向 exe，自动继承新图标。

## 验证（真实 Windows exe，构建 `17:40:46`）
- ICO 结构：8 尺寸 + 透明底（脚本头解析）。
- **EXE 内嵌图标**：`System.Drawing.Icon.ExtractAssociatedIcon(HuayanDesigner.exe)` → 32×32，
  白/深底样张确认为新图形（`exe_icon_white.png` / `exe_icon_dark.png`）。
- **小尺寸真像素样张**：`icon_evidence_white.png` / `icon_evidence_dark.png`（16/20/24/32/48/64），
  `icon_256.png`。旧图标为“深黑实心底 + 细蓝线微缩”，新图标为透明底粗几何蓝色立方体 + 白色门洞，16px 仍可辨。
- **真实任务栏固定/未固定 + Alt-Tab 实时抓取**：**NOT VERIFIED**（需前台焦点；按指示不抢 Human 桌面，
  先验证 EXE/Qt 图标资源）。安装包图标：已配置，若未运行 `makensis` 则 **NOT VERIFIED**。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
