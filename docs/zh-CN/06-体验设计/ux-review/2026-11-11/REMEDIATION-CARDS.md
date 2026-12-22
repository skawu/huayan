---
doc_id: "HY-UX-EVID-20261111-REMEDIATION"
title: "Designer UX 整改设计收口 · 核心页面整改卡（D-UX）"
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

# Designer UX 整改设计收口 · 核心页面整改卡（D-UX）

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-EVID-20261111-REMEDIATION | 1.0 | 草稿 | 历史原型（原文所列基线） |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | — |
<!-- DOC-CONTROL:END -->

## 目的

历史 UX 整改分析卡，保留原始历史资料用于追溯。

## 适用范围

当时的发现、设计与待落实项。

## 目标读者

研发与产品评审人员。

## 约束与限制

不作为当前任务入口；未验证项仍为未验证。本次只补充文档控制信息，不重新签认原文，不赋予历史资料当前规范效力。

## 相关文档与追踪

关联历史研发线 #1177；具体源提交、验证与文档引用见下方原文。


- 依据：PR #3077 exact HEAD `da37e76b3c7e3bd6ad1ce6bfa72ce5e3f51937bc`；#1177 评论 6791588597（S1–S6）+ 6791618064（G2 三张冻结参考实际解码）+ 6791740316（收口指令）。
- 原则：**不是新设计，而是“恢复并正确实现已批准 G2/G3 基线 + 清除 QML 原型残留 + 完成真实用户任务”**。冻结：七工作区/P01–P23 身份、三层导航、ProjectDocument 权威、Designer 浅色主题。仅当与已批准方案确有重大偏离才报 Human。
- 范围：仅列出已查到 concrete 源码证据的项；标注 `待源码对照` 的是需进一步读源落实处（NOT VERIFIED，非阻塞）。
- 复用资产（应保留/接回）：`qml/components/industrial/` 已有 `IndustrialPump/MetricCard/StatusLight/LabeledValue` × Preview+Runtime —— 画布/Inspector/组件库须接回这些，不得用白卡/文字代替工业图元。

---

## 0. 公用壳层（W1 骨架，所有页依赖）
- **冻结要求**：左活动栏 + 真实工程资源树（搜索+具体工程节点）→ 中央可关闭多编辑器页签/工具条/浅色画布 → 右单一检查器 → 底部可合并问题/输出面板；面板条件显隐。
- **当前实现/残留**：
  - 左第2层是固定 P 页目录：`HyDesignerShell.qml:1189` `workspaceCatalog`（P01–P23 写死，非随工程变化的资源树）。
  - 页签只追加：`openTabs`(shell:1186) 无关闭/溢出/脏态。
  - 右 Inspector 在多数页固定空占位（P11 选中才填充）；底部问题面板常显空白（cloud：P19 前）。
  - `problemsVisible`(shell:1187) 恒 true，未条件显隐。
- **保留**：`HyMultiPageTabBar.qml`、`HyLeftPanel.qml`、`HyInspectorPanel.qml`、`HyBottomPanel.qml` 骨架与主题令牌 `HyTokens`。
- **删除/改**：用 `currentProject` 真实资源树替换 workspaceCatalog 第二层；页签支持关闭/溢出/脏态；Inspector/问题面板按上下文条件显隐。
- **目标行为**：打开工程后左栏显示 工程/画面/模型/数据/逻辑 资源节点；多页签可关、可溢出、脏标记；无选中时 Inspector 给轻量指引而非固定空占位。
- **真实数据**：`projectDocumentController` 当前工程（pages/models/dataSources/bindings）。
- **验收**：截图标出 工程资源树随泵/储罐不同工程变化；多页签可关；Inspector 在未选中时不占大块空白。

## 1. P01 启动与项目选择（real）
- **冻结**：欢迎/落地随“是否已打开工程”分流；有工程进工作台；继续开发用真实最近列表（name/真实路径）。
- **残留**：`HyWelcomePage.qml:47-52` `displayProjects` 当前工程 `path:"当前 canonical 工程"`（伪路径，点击无法打开）；`publishBoundary.real`（`HyDesignerShell.qml:1173-1177`）把 `ProjectDocumentController：listProjects/getProject/createProject` 内部 API 名渲染到“能力边界”面板（UX-14 外露）。
- **保留**：`realRecentProjects`(shell:1146-1150) 已用 `listProjects` 真实路径；`HyNewProjectDialog.qml` 真实创建走 `createProject`。
- **改**：当前工程项 path 改 `root.currentProjectFilePath`；`publishBoundary.real` 改为用户态能力描述（见 W1 首批修复）。
- **验收**：P01 显示真实最近工程（有效路径），点击打开真实工程；界面无 `ProjectDocumentController`/内部函数名。

## 2. P02 新建工程向导（prototype→real）
- **冻结**：空白/模板/输入→新工程向导，产出真实 canonical 工程。
- **现状**：`ux_P02` 近整片蓝底 + 左上“从模板创建页面”+ 底部“创建页面”，非已批准向导形态（cloud UX-04 FAIL）。
- **保留**：`HyNewProjectDialog.qml` 已能真实创建工程（经 `createProject`+`DesignerLogic.js:1208`）。
- **改**：落地已批准向导骨架（项目名/位置/模板/确认），复用 HyNewProjectDialog 真实创建路径；删蓝底占位。
- **验收**：截图 P02 为可用向导，完成后进入真实工程；不留“从模板创建页面”空壳。

## 3. P04 项目驾驶舱（prototype→real）
- **冻结**：标题与打开工程一致，显示真实工程健康度/任务进度/下一步/目标 Runtime/问题可定位入口，**不是另一套 SCADA 画布**。
- **残留（硬编码领域）**：`HyOverviewPage.qml:122` “Huayan Designer · 煤矿皮带运输总览”；`HyCanvasPanel.qml:2520`、`HyOverviewScene.qml:105`、app `HyDesignerOverviewPage.qml:63/136` “煤矿皮带运输系统”+ 3#皮带机 等固定演示；嵌套深色属性侧栏（cloud UX-02/14）。
- **改**：驾驶舱绑定 `currentProject` 真实元数据（名称/健康/告警摘要/最近校验），移除固定 PLC/HMI 温压演示与深色侧栏；回归已批准驾驶舱任务形态（非换色）。
- **验收**：P04 标题=打开工程名；显示真实工程状态；无“煤矿皮带运输”“PLC-01”固定串。

## 4. P05 工程结构与导航配置（prototype→real）
- **残留**：`HyP05StructureNavPage.qml:15-17` 硬编码 `北翼中央泵房监控工程` mock 树（与打开工程不符，UX-03 FAIL）。
- **改**：结构树由 `currentProject` 真实资源（画面/模型/数据源/绑定）生成；导航关系编辑落 `ProjectDocument`。
- **验收**：P05 树随打开工程变化；无“北翼中央泵房”。

## 5. P07–P09 模型浏览器/定义/实例（real，视觉 PARTIAL）
- **现状**：`HyP07ModelTypeDefinitions.qml` 4 类工业构件可实例化；`HyP08ReusableCatalog.qml` 类型定义表单；但列表/表单深色、字号偏小，与浅色工作台割裂（UX-02/07）。
- **保留**：模型类型/实例/继承数据已由 `projectDocumentController` 承载；资产目录 `DesignerComponentLibrary.qml`/`HyComponentLibraryPanel.qml`。
- **改**：套用浅色 DesignSystem 令牌与字号阶梯；P08 技术字段（类型 id/JSON）移入高级区，不面向基础操作。
- **验收**：模型页与整体浅色一致；多实例/升级/冻结交互有用户可证证据（W2）。

## 6. P10–P12 画面/画布/检查器 + 工业图元（W2 重点）
- **冻结**：画布为可辨 储罐/泵/阀/管路/数据卡/状态 工业图形；Inspector 合并已批准资产/类型/实例/继承/差异化。
- **残留**：`HyCanvasPanel.qml`(~148KB) 多数白卡/“冻结”遮盖/标签、边缘裁切；非泵工程 `ux_P11_tank` 图元聚左上未 fit；右侧 Inspector 仅选中后填充、`ux_P11` 白块叠“冻结”（UX-02/05/06）。
- **复用（关键）**：`qml/components/industrial/IndustrialPump(Preview|Runtime).qml`、`IndustrialMetricCard*`、`IndustrialStatusLight*`、`IndustrialLabeledValue*` 已存在 —— 画布图元与 Inspector 预览须接回，禁白卡/文字卡。
- **改**：画布 fit/对齐/缩放一致；真实设备可辨外形+管路连接+质量/状态色；Inspector 字段补单位/校验/只读/脏态；未选中给轻量指引。
- **验收**：P11 显示可辨工业泵/阀/罐与连接；选中后 Inspector 含单位与绑定标记；储罐工程图元自动 fit。

## 7. P13–P14 数据/Tab 与点位（prototype→real，UX-09）
- **残留**：`HyP13DataSourcePage.qml:5/26` 硬编码“北翼中央泵房实时点位”示例数据源；`ux_P14` 数据预览表**多行文本明显叠压**、表头与记录区不匹配（原图清晰，非编码推断）；一项“已连接”但无独立连接权威证据。
- **保留**：数据源/Tag 由 `projectDocumentController` + TagService 承载；`HyDataSourceConfigPanel.qml`/`HyMqttConnectionPanel.qml` 真实连接 UI。
- **改**：P13 数据源来自 `currentProject`（非北翼硬编码）；P14 表布局修叠压、列宽/行高对齐；连接状态以真实 TagService 权威显示，区分演示/真实来源。
- **验收**：P13 无“北翼”；P14 表无叠压、可读；连接状态可定位。

## 8. P15–P16 逻辑/Binding（real，UX-09）
- **现状**：`HyBindingsActionsPanel.qml`(~47KB) 绑定/动作编辑器可用；需真实 Tag ComboBox 校验存在性/类型/质量（cloud：语义 PARTIAL）。
- **改**：绑定目标 Tag 经真实 TagService 校验；无效/缺失给明确错误。
- **验收**：无效 Tag 绑定被拦截并提示。

## 9. P19 校验与问题（UX-11 VISUAL FAIL）
- **残留**：`HyValidationErrorPanel.qml` + cloud：`ux_P19` 显示“错误 0”却用醒目红色大条“错误(0)”；真实 1 项警告仅在底部微小提示，无法定位（状态语义色误用）。
- **改**：状态色按语义（0 错误不红）；问题列表可定位跳转；空态不占大块。
- **验收**：P19 0 错误时不出现红色错误条；警告可见可点。

## 10. P20 预演与仿真（UX-11 PARTIAL）
- **残留**：`HyP20PreviewSimulationPage.qml` 右下巨大空白“画面回放”，文字直露 objectId→Tag、RuntimeSnapshot 内部名词（cloud：不能冒充专业仿真）。
- **改**：隔离仿真诚实标注（已做 MOCK 角标），回放区给出真实可理解的运行态投影，不露内部名词。
- **验收**：P20 无内部名词外露；隔离/模拟边界清楚。

## 11. P22–P23 发布与 Runtime（UX-12）
- **残留**：`HyP23BuildReleasePage.qml` 目标输入 `placeholderText` 仍“目标 .hy 路径”（UX-12 残留），正文仍含 `contentHash/manifestJson` 协议术语；P22 可见“可发起发布”绿色边框但真实授权/激活未接通；顶部全局“发布（未实现）”——相互矛盾。
- **保留**：`exportRuntimePackage`(shell:1143) 已真生成 RuntimePackage；Runtime 真实接纳渲染（前轮已证）。
- **改**：明确分层“本地生成运行包 / 生产部署 / 激活”，UI 不混写“已发布/可部署”；未接线动作禁用并标注；移除 .hy 占位与协议术语（保留必要技术回执于高级区）。正式签名/部署授权合同**不擅改**。
- **验收**：P23 无“目标 .hy 路径”占位；生成包后给出真实回执；未接线动作禁用。

## 12. Runtime（保留真实能力）
- **现状**：`ux_runtime.png` 真实接纳泵包渲染（SIMULATED 角标诚实）；但全黑面板、低对比（UX-02）。
- **改**：套浅色/高对比；保留 canonical→RuntimePackage→独立 Runtime 真正加载渲染（多工程正反例持续核验）。
- **验收**：Runtime 与 Designer 视觉一致；泵/非泵/空白新建均真运行。

---
## 首批可立即实施的“无设计决策”工程缺陷（W1 起点）
1. **UX-14 内部 API 外露**：`HyDesignerShell.qml:1173-1177` `publishBoundary.real` 改为用户态能力描述（删 `ProjectDocumentController：listProjects/getProject/createProject` 内部名）。
2. **UX-04 伪路径**：`HyWelcomePage.qml:49` 当前工程 `path` 改 `root.currentProjectFilePath`。
3. （接回工业组件、真实资源树、驾驶舱/结构去硬编码、P14 叠压、P19 状态色 等为 W1 后续成组项，需 rebuild 后逐页真机对照。）
- **注意**：QML 经 qrc 嵌入 `build/2716/bin`，改 QML 须 `build.cmd` 重建后再用真实 exe 截图核验（不得仅编译通过即称修复）。


## 修订记录

- 1.0（2026-12-22）：仅补齐历史资料的文档外壳；原始正文、结果及证据引用保持不变。未新增批准或验收结论。
