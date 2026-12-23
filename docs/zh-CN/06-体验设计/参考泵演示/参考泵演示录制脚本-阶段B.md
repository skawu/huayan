---
doc_id: "HY-UX-EVID-PUMP-DEMO-STAGEB"
title: "参考泵演示录制脚本（阶段 B · 资产/套件真实渲染）"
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

# 参考泵演示录制脚本（阶段 B · 资产/套件真实渲染）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-PUMP-DEMO-STAGEB | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

历史阶段 B 演示录制脚本，保留原始历史资料用于追溯。

## 适用范围

原文资产、套件及预览渲染路径。

## 目标读者

研发与产品评审人员。

## 约束与限制

不将原型或录屏作为正式交付证据。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


> 当前合并基线：`develop` @ `917e8549`（PR #3023 预览扩展，含 PR #3022 套件切片 + PR #3021 组件切片 + PR #3020 P20）。
> 构建门禁：`build.cmd dev --scope desktop-core` 编译/qml-lint 全绿；`Designer.Shell.PageMatrix`/`Evidence` 等 Shell 测试在该域编译并可在本机沙箱 offscreen 运行（需确保 Qt 运行时在 PATH；已实测 `RouteContract`/`PageMatrix`/`Evidence`/`ClosedLoop`/`AuthoritySession` 全绿），CI 正常。历史备注的「0xc0000135 DLL 部署限制」系 Qt 运行时未进 PATH 所致，非构建/代码缺陷；`win-msvc-debug-designer` 域不编译这些测试 exe，故该域 CTest 显示 Not Run（构建域差异，非回归）。

## 演示主线（≈5–8 分钟）
1. **开场（30s）**：一句话定位——Huayan 是模型驱动工业应用平台；本演示证明「设计器内可拖拽复用行业资产/套件，并按 catalog 真实渲染」，不是静态占位。
2. **资产库接入（1min）**：进入 P12 资产组件库（或左栏「资产套件」区）。指出组件库现由规范资产目录 `assetCatalog()` 驱动，列出 4 个工业资产组件（工业泵 / 指标卡 / 状态灯 / 标签值）与 3 个套件（泵站监控 / 输送带监控 / 视频联动），带 ASSET / KIT 标记。
3. **组件真实渲染（2min）**：从库依次拖拽/双击 4 个工业资产（工业泵 / 指标卡 / 状态灯 / 标签值）到 P11 画布 → 各自按 catalog 的 `designerEntryUri` 用 `HyComponentHost` 真实渲染其**专属设计预览**：泵显示运行/压力 0.42 MPa/流量 125 m³/h，指标卡显示大数值+单位+状态，状态灯显示状态点+状态文本，标签数值显示 标签+数值+单位+状态点。强调：4 类资产均已按 catalog 专属预览真实渲染（不再是通用占位卡、不再是 mock 形状），是 catalog 指定的设计预览（真实资产组件）。
4. **套件整组复用（2min）**：拖拽/双击「泵站监控」套件到 P11 画布 → 画布**整组**放置工业泵 + 指标卡，并按各自 `designerEntryUri` 真实渲染。点明：这是「可复用资产片段/方案包一次性落组」闭环，最贴近路线头条「资产/构件在 Designer 内可拖拽复用」（对标 LongWallMind6.0）。
5. **边界诚实（1min）**：顶栏「模拟预览 · PROTOTYPE MOCK」角标仍在；说明资产预览是 catalog 真实设计预览（属于资产复用能力），而模拟预览是隔离 mock 数据（不冒充真实运行）。无 MOCK 角标于资产组件本身。
6. **收尾（30s）**：回放——从资产目录拖资产/套件 → 画布真实渲染，证明端到端资产复用闭环。

## 录制中「这是真的吗」应答（照念）
- **资产/套件渲染**：真。组件按规范资产目录（`assetCatalog()` 只读投影）的 `designerEntryUri` 由 `HyComponentHost` 加载其 catalog 设计预览，是目录驱动的真实组件，非占位。
- **模拟预览角标**：真有。顶栏「PROTOTYPE MOCK」标识隔离模拟数据，绝不冒充真实运行；资产复用能力与模拟预览边界分明。
- **未做部分**：真实 Runtime 包发布、现场设备接入、跨页绑定联调仍属后续；本次为设计器内资产复用能力闭环。

## 价值释放闸门（录完自检）
- ✅ 拖可复用行业资产/套件 → 画布真实渲染（覆盖 LongWallMind6.0 资产/构件拖拽复用对标点）。
- ✅ 套件整组一次性落组（资产片段/方案包复用）。
- ✅ 模拟/真实边界仍显式诚实标注。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
