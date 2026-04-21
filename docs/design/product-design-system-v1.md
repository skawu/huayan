# 华颜产品设计系统 V1

## 1. 定位
华颜 V1 不是页面原型集合，而是工业 SCADA 商业化第一版。设计系统的目标是让 Designer、Runtime、组件库和样例工程共享统一的产品语言。

## 2. 品牌口径
- 中文主品牌：华颜
- 英文辅名：Huayan SCADA
- UI 文案默认中文优先，必要时保留英文术语。

## 3. 设计系统骨架
- 共享令牌：`shared/designtokens/HySharedDesignTokens.qml`
- Runtime 令牌：`runtime/qml/theme/HyDesignTokens.qml`
- 基础组件：面板、信息卡、状态徽标、告警条、指标卡等
- 业务壳层：总览页、视频页、Designer Inspector / 模板入口等活跃区块

## 4. 当前活跃接入
- Designer：`DesignerBottomPanel`、`DesignerCanvasToolbar`、`DesignerBindingsActionsPanel`
- Runtime：`IndustrialVideoP0JointBand`、`IndustrialVideoP0OperationsRail`、总览页 overview 组件组

## 5. 商业化质量标准
- 统一令牌，而不是继续页面内手写颜色、边框、圆角、间距。
- 统一基础壳层，而不是每个页面自己定义面板与卡片结构。
- 统一主次与状态语言，而不是只追求“能显示”。
- 所有活跃区块都要逐步进入正式组件体系。

## 6. 下一步
1. 扩大 V1 必需组件落地范围。
2. 继续把 Designer / Runtime 活跃区块切到统一设计系统。
3. 让设计系统成为页面交付主线的上层约束，而不是附属文档。
