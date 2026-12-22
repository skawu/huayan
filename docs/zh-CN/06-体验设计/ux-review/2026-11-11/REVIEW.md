---
doc_id: "HY-UX-EVID-20261111-REVIEW"
title: "Designer UX 专项审查（UX-01～UX-14）· 第一轮真实窗口审查"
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

# Designer UX 专项审查（UX-01～UX-14）· 第一轮真实窗口审查

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261111-REVIEW | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

第一轮 UX 专项审查记录，保留原始历史资料用于追溯。

## 适用范围

原文候选和 UX-01 至 UX-14。

## 目标读者

研发与产品评审人员。

## 约束与限制

审查意见不等同产品验收。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


- 审查对象：PR #3077（Draft）exact HEAD `5b586ca7cba952abe4e79e7a5d097218fafa9d6b`
- 依据：HY-UX-DES-001 V1.4 / HY-UX-DES-002 V1.2 / HY-UX-DS-001 V1.0；#1177 用户要求
- 证据：本目录 `*.png`（真实 exe `grabWindow()` 原图，1904×1041，逐图 SHA 见 `INDEX.md`）
- 原则：先完整审查 + 系统整改设计，再大范围实施；本文件为**审查结论**，不是 UI 实施，也不是产品验收通过。

## UX-01 启动与稳定性（P0）— **PASS（稳定性）/ P0 根因 UNKNOWN**
- 正式要求：普通用户启动后窗口持续存在、可操作、正常关闭/重开，出错有自取证据。
- 实测（真实窗口，无 `--screenshot-path`）：`.\build\2716\bin\HuayanDesigner.exe` PID 12988，**20s 仍驻留**（resident=True），`WM_CLOSE`（无焦点抢占）后 **26s 正常退出**；`huayan-designer-startup.log`：`designer startup → window shown → objectCreated → lastWindowClosed → aboutToQuit`，**无 ASSERT/CRITICAL**。
- Human“程序就退出”根因：此前交付的是 `--screenshot-path` 取证启动，`apps/designer/src/main.cpp:683-719` 在延时 `grabWindow()` 后调用 `app.quit()`，属**取证模式设计行为**，不是崩溃。
- 旧 `QList !isEmpty()` P0：当前构建在全部真实窗口路径（打开/遍历 P01–P23/闭环新建→实例化→绑定→保存→重开→导航/改尺寸/长驻）**均未复现 → 记 UNKNOWN，不宣称修复**（诊断钩子保留待抓栈）。
- 修订：交付 Human 的入口固定为**无 `--screenshot-path`** 的 `HuayanDesigner.exe`；取证启动与交互启动分离（已满足）。
- 复验：无参数启动驻留 ≥60s、可操作、关闭重开。

## UX-02 第一眼视觉品质（P0）— **FAIL**
- 正式要求：1920×1080 / 1280×720 / 125%/150% DPI 下层级/留白/字体/颜色/图标/工业专业感。
- 实测（20 张 1904×1041 原图，见 `INDEX.md`）：与 Human“很拉胯”反馈一致，具体：
  1. **浅色壳 + 深色编辑区混搭**（P04 深色驾驶舱+亮属性面板、P08 深色表单、Runtime 全黑），视觉不统一；`设计系统.md` 的浅色令牌未被一致应用。
  2. **信息密度低、大片空白**：P15/P19/P20/P02 主区空旷，字号/字重层级弱，无明确视觉锚点。
  3. **工业图元质量不足**：P11 泵仅文字卡片，无真实泵/阀/罐/管道图形；Runtime“光数据”为纯黑块、低对比。
  4. **画布未 fit/居中**：P11_tank 图元以极小方块聚左上（跨工程布局不一致）。
- 判定：VISUAL **FAIL**。未测 1280×720 与 DPI 缩放（改系统缩放会干扰 Human）→ `UI-SCALE NOT VERIFIED`。
- 修订方向：统一浅色 DesignSystem 令牌 + 4/8 间距栅格 + 字号阶梯 + 卡片/图元视觉规范；消除深浅混搭；提高密度与层次；画布 fit/居中。**先系统设计后实施**。
- 复验：1920×1080 + 1280×720 + 125/150% DPI 逐屏对照设计系统。

## UX-03 导航与上下文（P0）— **FAIL（结构性）**
- 实测：全局左栏第二层是**固定 P01–P23 页面目录**（P01 组：新建工程向导/工程导入与迁移/项目驾驶舱/工程结构与导航配置/项目设置），非随 `currentProject` 变化的真实资源树；真实资源树仅出现在 P05 页内且为**硬编码**“北翼中央泵站监控工程”（含 总览画面/泵站监控画面/参数画面，与打开的泵工程单页不符）。页签只追加、无关闭/溢出管理。
- 修订：左栏第二层改为随工程变化的资源树（工程/画面/模型/数据/逻辑）；页签可关闭/溢出；P05 改为读取真实工程。

## UX-04 工程起步（P0）— **FAIL / PARTIAL**
- 实测：P01 工程已开仍显示“开始新工程/继续开发”（当前工程徽标虽在）；“继续开发”历史用伪路径；P02 新建向导近空白（“模板 页面”）。
- 修订：打开工程后进入工作台而非欢迎落地；继续开发用真实路径；新建向导填充真实模板。

## UX-05 画布编辑（P0）— **PARTIAL（真人连续操作 NOT VERIFIED）**
- 实测：P11 加载真实图元、可选中（`select-widget pump-01 ok=1`）并联动 Inspector；但储罐工程图元聚左上未 fit；拖放/移动/缩放/撤销/删除/跨页的真人连续操作与保存连续未见证据。
- 修订：画布 fit/居中/缩放一致；补拖放→移动→缩放→撤销→删除→保存→重开反馈。

## UX-06 工业组件与资产（P1）— **PARTIAL / 视觉未达标**
- 实测：P07 展示 4 类可复用工业构件（工业泵/指标卡片/状态指示灯/标签数值）可实例化；但渲染为极简深色行，工业图形专业度不足，资产目录状态/元数据弱。

## UX-07 模型复用与差异化（P1）— **PARTIAL**
- 实测：P08 可复用类型定义表单（类型ID/显示名/默认尺寸/属性/绑定/导出导入 JSON）；UI 级“一次定义多实例 + 参数覆盖 + 升级/冻结”闭环未取证。

## UX-08 属性检查器（P0）— **PARTIAL**
- 实测：P11 选中 pump-01 后 Inspector 填充（1#排水泵、设备编号 p-01、出口压力 1.28 可绑定、流量 86.5、X/Y/宽/高）；未选中时为空仅提示。字段可读、可绑定标记清晰；缺单位/校验/错误恢复。

## UX-09 数据/Tag/Binding（P0）— **PARTIAL（semantic risk）**
- 实测：P14 点位定义 + “未选中对象（先在 P11 选择画面控件…）” + 数据预览表（表内文本疑似编码不一致，需核实样例数据 vs 渲染）；P15 绑定/动作编辑器。工程存在性/类型/质量校验需真实 Tag ComboBox 复验。

## UX-10 操作状态/恢复（P0）— **PARTIAL**
- 实测：Shell 有 `projectDirty`/`onClosing` 确认；真实退出/错误对话/失败恢复未逐项取证；P01“能力边界”泄露内部 API（见 UX-14）。

## UX-11 校验/仿真与诊断（P1）— **PARTIAL**
- 实测：P19 真实校验（已校验 1 画面页/6 图元/3 点位；阻断 0，警告 1：点位缺少单位 motor_status）；P20 隔离仿真诚实标注“模拟运行态投影，不是现场采集，也不代表 RuntimePackage/State 激活”。功能在，但问题定位层级/可视引导弱。

## UX-12 发布→Runtime（P0）— **PARTIAL**
- 实测：P23 已接回正式 `RuntimePackage` 发布（面板+目标+[发布运行包]），真实窗口可渲染；Runtime 真实窗口接纳泵包（`canonical-project-loaded`）并渲染。**残留**：目标输入 `placeholderText` 仍“目标 .hy 路径”；正文仍暴露 `contentHash/manifestJson`/协议术语；完整 Baseline→Snapshot→接纳/激活 未接线（已声明边界）。| 需整体发布体验设计（准备/阻断/目标/结果分层），不只改一个提示串。

## UX-13 尺寸/性能/输入（P1）— **NOT VERIFIED / 结构性风险**
- 实测：固定 活动栏72 / 侧栏248 / Inspector320 / 问题栏156，无可调 splitter；1280 宽下中央区理论 ~640px。DPR/缩放/快捷键/持续运行未实测。

## UX-14 产品完整性与诚信（P0）— **FAIL**
- 实测：`workspaceCatalog` 8 页 `real` / 14 页 `prototype` / 1 页 `placeholder`，但实测 **P04 硬编码“煤矿皮带运输总览”（泵工程下仍显示 PLC-01/HMI-03/温度 78.5°C/压力 4.2 MPa）**、**P05 硬编码“北翼中央泵站监控工程”树**、**P13“北翼皮带”域串**、**P01“能力边界”泄露 `createProject/services/importProject/getProject` 内部 API**。原型/真实混用且未清楚隔离，直接破坏可信度。
- 修订：硬编码领域内容全部改为读真实工程；`prototype` 页面明确标注且不影响主链；移除内部 API 术语；P04/P05 改为真实工程驾驶舱/结构。

## 汇总（去重分级，供整体整改设计）
| 级别 | 项 | 问题 |
|---|---|---|
| P0 | UX-02 | 视觉专业度/一致性/密度不足（浅深混搭、空白多、图元弱）|
| P0 | UX-03 | 全局左栏非真实资源树；页签不可管理；P05 硬编码树 |
| P0 | UX-14 | 硬编码领域内容（煤矿/北翼）+ 内部 API 泄漏；原型/真实混用 |
| P0 | UX-04 | 已开工程仍显示开始/继续；新建向导空白 |
| P0 | UX-08 | Inspector 需选中才填充，缺校验/错误恢复 |
| P0 | UX-09 | 点位/绑定存在性/类型/质量校验与编码一致性待验 |
| P1 | UX-05/06/07/10/11/12 | 画布连续操作、工业图元、模型升级闭环、错误恢复、发布术语/占位 |
| — | UX-01 | 稳定性 PASS；P0 根因 UNKNOWN |
| — | UX-13 | 多分辨率/DPI 未测 |

## 下一步（按计划顺序）
1. 先给离屏/独立验证：多分辨率 1920×1080 / 1280×720（不改系统 DPI，用窗口尺寸模拟），产对照图。
2. 出**统一整改设计**（信息架构 / 页面骨架 / 视觉规范 / 交互反馈 / 工程闭环），内部反例自审后再提交 Human 一次重要设计评审。
3. 评审通过后分组实施 P0（视觉一致性 + 真实资源树 + 去硬编码 + 起步/Inspector），每批附 exact HEAD + 真机对比 + 回归。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
