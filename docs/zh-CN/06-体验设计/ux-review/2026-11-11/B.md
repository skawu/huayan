---
doc_id: "HY-UX-EVID-20261111-B"
title: "包 B · D0 无打扰驻留 + 屏幕适配（2026-11-11）"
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

# 包 B · D0 无打扰驻留 + 屏幕适配（2026-11-11）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261111-B | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

窗口驻留与屏幕适配证据，保留原始历史资料用于追溯。

## 适用范围

当时的真实窗口运行及屏幕适配。

## 目标读者

研发与产品评审人员。

## 约束与限制

仅适用于原文构建与测试环境。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


构建：`build/win-msvc-debug-designer/bin/HuayanDesigner.exe`（17:40:46，含新图标）

## 持续驻留（无 `--screenshot-path`，真实 GUI，不抢焦点）
- PID 27280，启动 17:45:07，**65s 仍驻留 → PASS**；`WM_CLOSE`（PostMessage，不抢焦点）后 **66s 优雅退出**（rc 空），
  `huayan-designer-startup.log` 无 `ASSERT/FATAL/CRITICAL/!isEmpty`。
- 重开：PID 46664，**12s 仍驻留 → PASS**，`WM_CLOSE` 优雅退出。
- 旧 `QList !isEmpty()` 全真实窗口路径根因：**UNKNOWN**（未复现，不宣称修复）。

## 尺寸适配（仅进程窗口几何，不改系统 DPI/分辨率）
| 页 | --geometry | 实际客户区 PNG |
|---|---|---|
| P01 | 1280×720 | 1280×720 |
| P01 | 1920×1080 | 1920×1061 |
| P11 | 1280×720 | 1280×720 |
| P11 | 1920×1080 | 1920×1061 |
- 1280×720 下侧栏/内容可用、无截断（`B_P01_1280x720.png` / `B_P11_1280x720.png`）。
- **125% / 150% OS DPI：NOT VERIFIED**（需改系统缩放，会干扰 Human；不以 Qt 进程模拟缩放冒充 OS DPI）。

## 备注（记为后续整改项，不在本包）
- 状态栏显示的 “1928 × 1080” 为**设计分辨率标签**、非实际窗口尺寸（实际 1280×720 / 1920×1061）。
- P01 工程已开仍显示“开始新工程 / 继续开发”（UX-04 路由）、P11 画布图元偏右等属包 C/D，排查本包仅取证。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
