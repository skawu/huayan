---
doc_id: "HY-UX-EVID-PROTOTYPE-CAPACITY"
title: "Designer 可交互原型能力清单与体验路径"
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

# Designer 可交互原型能力清单与体验路径

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-PROTOTYPE-CAPACITY | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

原型能力与体验路径盘点，保留原始历史资料用于追溯。

## 适用范围

原文记录的原型版本和 P01–P23。

## 目标读者

研发与产品评审人员。

## 约束与限制

不得将原型能力作为当前已发布功能。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


> 范围：#1177 可交互 Designer 原型（截至 2026-10-22，develop tip 含 PR #3000–#3007、#3010）。
> 授权边界：**原型优先、不碰冻结架构**。正式新特性（如 #2939）仍 gated behind #2945。

## 1. 可达性 — 23/23 页路由闭环
按七工作区分组，全部可达、归属正确、页面组件类型正确（无死链接）：

| 工作区 | 页面 |
|---|---|
| project | P01 欢迎 / P02 模板入口 / P03 导入迁移 / P04 项目驾驶舱 / P05 结构导航 / P06 项目设置 |
| model | P07/P08/P09 设备模型原型 |
| screen | P10 页面管理 / P11 画面编辑器 / P12 组件库 |
| data | P13 数据源 / P14 点位导入 |
| logic | P15/P16 绑定与动作 |
| run | P17 告警规则 / P18 历史趋势 / P19 校验 / P20 预览仿真 / P21 在线诊断 |
| publish | P22 部署目标 / P23 构建发布 |

跨工作区上下文保持已验证（P04 → 切 model → 回 project 仍恢复 P04）。

## 2. 五类场景状态可见性
错误数据源 / 无点位 / Binding 失效 / 断线 / 权限 —— 均以明确占位状态呈现，不用假数据冒充能力。

## 3. 画布 P11 可交互闭环（壳内自包含）
- 默认渲染（不再卡 "No Project" 空态）
- **Insert** 增件（循环 Button/Text/Indicator/Gauge）
- **点击选中** → 同步 `selectedItem`，工具条 Delete/Duplicate/Front/Back 启用
- **拖拽移动**、Delete / Duplicate / **层级 Front/Back** 本地模型
- **Zoom / Fit / Reset** 接 `canvasZoom`/pan
- **属性反射卡**：选中后显示类型/坐标/可改名（`renameSelectedWidget` 写回本地模型）
- **组件放置**：P12 组件库双击组件 → 跳 P11 并真实注入画布本地模型

## 4. 模型驱动设计流
P12 组件库双击 → 壳层记录组件名（`pendingCanvasWidgetLabel`）→ 跳 P11 → `pageHost.onLoaded` 调用 `P11.addCanvasWidget` 注入。P11 保留自包含模型，无跨页共享状态。

## 5. 面板自给（无宿主可演示）
P11 / P15 / P16 在壳内无宿主控制器时仍能演示：样例节点默认选中、commit 写回本地模型、画布增删改本地模型。

## 6. 机器走查证据
`build.cmd dev --scope designer` → **43/43 ctest 通过**，关键断言：
- 23/23 页路由 + 归属 + 页面类型正确
- 五类场景可见、跨工作区上下文保持
- 导航死链接已接线（P01/P02/P06/P12 → 目标页）
- 面板自给：P15 `commitBinding` 写回、`P11.addCanvasWidget` / `renameSelectedWidget` 写回
- `P12.doubleClicked` 真实放置组件到 `P11.canvasWidgets`

## 7. 推荐体验路径（demo walkthrough）
1. **全页可达**：从 P01 逐工作区点至 P23，确认无空白死链。
2. **画布编辑**：P11 Insert → 选中 → 改名（属性卡）→ 拖移 → Duplicate → Front/Back → Delete。
3. **设计流**：P12 双击「按钮」→ 自动跳 P11 且画布出现该组件。
4. **面板自给**：P15 填属性→Apply，列表新增一行（无宿主承接）。
5. **场景状态**：触发错误数据源/无点位等，确认占位状态而非崩溃。

## 8. 已知限制 / 后续门控
- 唯一遗留 `assets/designer-g2/` 三张 SVG 锚点已补齐（PR #3006）。
- 下一跟踪特性 **#2939（Metadata/Generated Catalog/Case Trace Prototype）被 #2945（Role Machine Migration）门控**，整条产品路线图同理；需 #2945 先解门方可正式立项。

## 9. 交付 PR 清单
#3000 路由矩阵 · #3001 场景复核 · #3002 双路径/死链接 · #3003 面板自给 · #3004 画布可交互 · #3005 走查交付物 · #3006 SVG 锚点 · #3007 属性反射 · #3010 P12→P11 放置。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
