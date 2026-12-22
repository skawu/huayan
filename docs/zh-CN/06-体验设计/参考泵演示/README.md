---
doc_id: "HY-UX-EVID-PUMP-DEMO-INDEX"
title: "参考泵原型演示物料（#1177 阶段 B）"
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

# 参考泵原型演示物料（#1177 阶段 B）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-PUMP-DEMO-INDEX | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

历史参考泵演示物料索引，保留原始历史资料用于追溯。

## 适用范围

原文列出的演示与验收辅助物料。

## 目标读者

研发与产品评审人员。

## 约束与限制

参考泵不是产品能力边界。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


本目录收录 Huayan Designer 可交互原型「参考泵演示」的录制与验收物料，供 Human 验收使用。

- [参考泵演示录制脚本-阶段B.md](./参考泵演示录制脚本-阶段B.md)：阶段 B 资产/套件/专属预览真实渲染的录屏检查单（≈5–8 分钟）。
- [参考泵原型-能力边界说明.md](./参考泵原型-能力边界说明.md)：做了什么 / 模拟了什么 / 没做什么 的诚实边界说明。
- [参考泵工程闭环-5-8分钟演示脚本.md](./参考泵工程闭环-5-8分钟演示脚本.md)：U1–U5 真实工程闭环（工程会话 / 画布 / 数据 / 绑定 / 趋势 / 持久化）的完整 Human 演示脚本。

> 代码基线：`develop` @ `917e8549`（阶段 B：组件切片 #3021 / 套件切片 #3022 / 预览扩展 #3023，含 P20 #3020）。
> 构建与验证：`build.cmd dev --scope desktop-core`（编译/qml-lint 全绿；`Designer.Shell.PageMatrix`/`Evidence` 等 Shell 测试在该域编译并可在本机沙箱 offscreen 运行，CI 正常）。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
