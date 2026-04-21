# 华颜产品设计系统 V1（Huayan）

## 1. 产品定位与命名
- 品牌中文名：华颜
- 产品定位：工业组态平台（Designer + Runtime）
- 命名口径：中文优先，英文用于技术标识或发布产物补充

## 2. 颜色体系
### 2.1 基础色
- 深色背景基线：`#07111a` / `#0d1722`
- 面板层级色：`#102637` / `#0b1722`
- 分隔与边线：`#214767` / `#17364d`

### 2.2 语义色
- 强调（Accent）：`#2dc6ff`
- 成功（Success）：`#4bd6a3`
- 警告（Warning）：`#ffb24d`
- 危险（Danger）：`#ff6f6f`
- 状态（status）语义必须全局一致：运行、待机、告警、故障、离线。

## 3. 字体与层级
- 标题层：页面标题 > 分区标题 > 区块标题
- 正文层：主信息 > 辅助信息 > 注释信息
- 数字层：关键指标数字需要高对比、等宽风格优先
- Runtime 深色页保持文本对比度可读，避免灰阶过度靠近

## 4. 组件视觉原则
### 4.1 面板与卡片
- 面板负责区域边界，卡片负责信息承载
- 禁止无层级并列堆块；必须有主次、节奏、间距策略

### 4.2 表格与列表
- 告警表格优先状态、时间、对象三要素
- 列表项必须支持状态色与可扫读结构

### 4.3 告警与状态点
- 状态点统一语义（运行/告警/故障/离线）
- 告警样式优先可识别，不以装饰为主

## 5. 工业图标与设备语义
- 图标必须有设备语义，不允许纯抽象占位替代关键设备
- 相同设备在不同页面应保持轮廓和状态语义一致
- 视频、总览、流程三类页面共享图标语义库

## 6. 商业化页面质量标准
- 可读：关键指标与状态 3 秒内可扫读
- 可判：异常对象可快速定位与分级
- 可追：页面行为与动作有可追踪反馈
- 可复用：组件风格、字段口径、语义标签可跨页复用

## 7. 与工程落地关系
- 设计系统不是静态规范，需映射到组件元数据与 Inspector 分组
- 新增组件必须补齐：语义色、状态口径、字段分组、默认样式

## 8. 组件库进展

### Phase 1
- `HyPanelContainer`：基础面板容器
- `HyInfoCard`：基础信息卡片
- `HyStatusBadge`：状态徽标/状态点
- `HyAlertStripItem`：告警条目
- `HyMetricCardBase`：指标卡基础壳

### Phase 2
- `HySectionHeader`：Section Header / 标题条壳
- `HySummaryRailItem`：Summary Rail Item / 侧栏摘要项壳
- `HyBottomSummaryBand`：Bottom Summary Band / 底部摘要带壳
- `HyAlarmTableRow`：Table / Alarm Row 基础壳
- `HyToolbarStrip`：Toolbar / Info Strip 基础壳
- `HyDataField`：Data Field / Labeled Value 壳

组件路径：`runtime/qml/components/phase2/`

## 9. 设计令牌进展

### Phase 1 令牌
- 颜色、间距、圆角、描边、字号

### Phase 2 令牌新增
- 阴影/层级对比：`shadowElevation*`、`shadowBlur*`、`shadowAlpha*`
- 透明度层级：`opacityDisabled`、`opacityIdle`、`opacityNormal`、`opacityHover`、`opacityActive`、`opacityEmphasis*`
- 状态变化：`stateNormal`、`stateSuccess`、`stateWarning`、`stateDanger`、`statePulseSpeed`、`stateTransitionMs`

## 10. 中长期主线纳入

### IEC 61499 / eclipse 4diac 路线
已正式纳入中长期主线，详见 `docs/architecture/iec61499-4diac-integration-roadmap-v1.md`。
当前阶段为架构预埋，不影响主线推进。
