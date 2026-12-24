---
name: huayan-ui-ux
description: Huayan-local Qt/QML industrial UI and UX design guidance for scoped Designer, Runtime, component, interaction, state, and visual-review tasks.
---

# huayan-ui-ux

> Identity: Huayan 项目本地维护的适配/重写 Skill。它吸收通用 UI/UX 方法，但不是任何外部 Skill 的原文 vendor 副本，也不自动继承外部项目的版本、许可证或运行能力。

## Purpose

为 Huayan 的 Designer、Runtime 和共享 Qt/QML 组件提供可实施、可验收的界面结构、交互、状态、视觉和无障碍设计方法。

Huayan 的产品定位是**模型驱动工业应用平台**，不是普通 SCADA/HMI。它可以承载工业监控、HMI、工程组态和运行操作场景，但 UI 设计不得把某一种展示形态反向定义为整个产品。

本 Skill 负责 UI/UX 设计与专项审查，不替代产品需求、冻结体验基线、Coding、Validation 或 Code Review。

## When to use

仅在 Registry `ui.qml` route 的条件触发满足时使用：

- 视觉层级、布局、信息密度或交互流程发生变化；
- 新增/修改组件状态、空态、加载、错误、禁用、告警、离线或权限状态；
- Designer/Runtime 页面、Inspector、Canvas、Toolbar、Panel、Editor、Dialog、Dashboard 等需要设计或验收；
- 高保真原型、截图或 QML 实现需要 Huayan 工业体验专项审查；
- 任务会改变冻结 UX 基线并需要 Owner/PO 裁决。

纯后端、协议、数据库、CI、发布和无视觉影响的 QML 缺陷不加载本 Skill。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| 禅道需求/任务/Bug；GitHub PR | 禅道项目管理；GitHub工程证据 | 目标、范围、非范围、验收和 Owner Gate |
| Product surface | 禅道需求 / UX baseline | Designer、Runtime、组件、对话框或具体页面 |
| User / scenario | 正式需求 | 工程师、操作员、集成人员等角色与任务 |
| Effective UX facts | 正式体验设计 | 冻结流程、页面行为、视觉与交互边界 |
| QML machine facts | QML/qmldir/qrc/CMake/tests | 当前实现、资源、状态与组件边界 |
| Evidence | 截图、原型、运行 UI、PR diff | 必须对应当前版本和任务 |
| Required states | 禅道需求/用例 | normal/hover/pressed/selected/disabled/loading/error/alarm/offline 等 |

输入不足时回写事实缺口，不从通用设计趋势或历史截图补造产品行为。

## Outputs

- 页面/组件信息架构和区域划分；
- 视觉层级、密度、对齐、间距和可读性要求；
- 状态矩阵、状态转换和错误恢复；
- 点击、双击、拖拽、键盘、焦点、选择、确认、撤销等交互约束；
- 可复用 QML 组件、theme token、model/view 与状态边界建议；
- 可验证 UI acceptance criteria；
- 设计/截图/QML 的 findings 与 GitHub handoff；
- 无法裁决的产品/安全/冻结体验问题。

## Steps

1. **确认任务和事实边界**
   - 读取禅道需求/任务/Bug、GitHub PR、产品 surface、用户场景、冻结 UX 和 Owner Gate；
   - 确认任务是设计提案、设计审查、QML 实现审查还是验收标准编写；
   - 产品流程或冻结基线变化时停止并等待裁决。

2. **建立用户任务和信息层级**
   - 明确用户在当前界面的主要目标、关键判断和高风险操作；
   - 划分导航、工具、工作区、Canvas、Inspector、状态、反馈等区域；
   - 优先工业可读性、状态清晰和工程效率，不用装饰效果替代层级。

3. **定义状态与反馈**
   - 列出正常、交互、禁用、只读、空、加载、校验、警告、告警、离线和运行错误状态；
   - 关键状态不能只依赖颜色，补充文本、图标、形状、位置或层级；
   - 明确进入/退出条件、用户反馈和恢复路径。

4. **定义交互与安全边界**
   - 说明鼠标、触控、键盘、焦点、选择、拖拽、编辑、确认、取消、撤销和错误恢复；
   - 关键/破坏性操作要有明确 affordance、确认和后果反馈；
   - 不把关键操作隐藏在 hover-only 或 gesture-only 行为中。

5. **检查 Qt/QML 可实施性**
   - 识别可复用组件、property、signal、model/view、state 和 theme token；
   - 核对布局约束、焦点链、键盘导航、资源注册和性能风险；
   - 不默认引入 Web/Mobile 框架或新的 UI 技术栈。

6. **形成验收与 handoff**
   - 将结构、状态、交互、视觉和 QML 边界转换为可测 acceptance criteria；
   - 指定截图、运行状态、视觉对比、键盘/焦点和错误场景证据；
   - Designer 产品变更必须执行 [产品级自审 Checklist](../../templates/DESIGNER_PRODUCT_REVIEW_CHECKLIST.md)，独立判定设计、实现、技术验证和实机体验；Human 否决不能被CI或部分用例覆盖；
   - 最终决策、验收与偏差写回禅道；GitHub PR 只关联工程证据，不建平行项目台账。

## Validation

- 输出明确引用当前 Issue/PR、surface、用户和版本；
- 没有把 Huayan 定义为普通 SCADA/HMI；
- 冻结 UX、产品流程和安全关键交互没有被自行改变；
- 关键状态和恢复路径完整，且不只依赖颜色；
- 交互、焦点、键盘和破坏性操作有明确约束；
- QML 组件/状态/资源建议可实施，不引入未批准技术栈；
- acceptance criteria 可从运行 UI、截图、PR diff 或测试复核；
- 限制和 NOT-RUN 证据明确。

## 禅道与 GitHub 回写

在当前禅道需求、任务、测试、Bug 记录验收与偏差，GitHub PR 只记录可追溯工程证据：

- Surface / user / scenario；
- Structure and hierarchy；
- State matrix；
- Interaction and recovery；
- QML implementation boundary；
- Acceptance criteria and evidence；
- Findings、Owner Gate 和未决问题。

Chat、Adapter 或设计工具输出只作附件，不能替代禅道正式验收记录；GitHub工程证据不能替代产品裁决。

## Forbidden

- 把 Huayan 定义为普通 SCADA/HMI，或用通用 SaaS/电商/移动端假设替代产品事实；
- 默认采用 React、Vue、Flutter、Tailwind、HTML/CSS 或其他非 Qt/QML 技术栈；
- 未经 Owner Gate 改变产品流程、视觉身份、冻结 UX、组件体系或安全关键交互；
- 仅提供漂亮截图而缺少状态、交互、错误和实现边界；
- 隐藏关键操作、只靠颜色表达告警或牺牲工业可读性；
- 声称已实现/验证但没有当前运行 UI、截图、diff 或验证证据；
- 把过程记录写成正式产品事实或保存到非 canonical Adapter 目录。

## Stop conditions

- 无禅道目标需求/任务、关联工程证据、surface、用户任务或验收标准；
- 正式需求、冻结 UX 与当前实现互斥；
- 需要改变产品、模型、架构、权限、视觉身份或安全策略；
- 需要新 UI 技术栈、外部组件或未批准依赖；
- 安全关键运行行为不明确；
- 缺少必要截图、原型、QML 或当前运行证据，无法形成可靠结论；
- 任务越过 UI/UX 职责，应转 Coding、Validation、Code Review 或 Owner Gate。
