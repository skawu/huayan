# 组件库 Phase 1（华颜）

## 1. 第一批产品化基础组件
- `HyPanelContainer`：基础面板容器
- `HyInfoCard`：基础信息卡片
- `HyStatusBadge`：状态徽标/状态点
- `HyAlertStripItem`：告警条目
- `HyMetricCardBase`：指标卡基础壳

组件路径：`runtime/qml/components/base/`

## 2. 活跃区块接入结果
- 已将第二张 P0 总览页的 **Header + KPI 区块** 切到新体系：
  - `IndustrialOverviewHeaderSection.qml`
  - `IndustrialOverviewKpiBand.qml`
- 改造点：
  - 面板壳改为 `HyPanelContainer`
  - 状态标签改为 `HyStatusBadge`
  - KPI 卡壳改为 `HyMetricCardBase`
  - 颜色/间距/圆角改为令牌读取

## 3. 旧硬编码替换策略
1. 先替换活跃页面主区块壳层组件。
2. 再替换组件内部的写死视觉值。
3. 最后统一到元数据默认样式和 Inspector 可见样式项。

## 4. 与工程结构联动
- 本轮同步进行场景拆分：模板选择逻辑拆到 `runtime/qml/app/RuntimeTemplateResolver.js`。
- `RuntimeProjectScene.qml` 保留组装与执行链职责，模板判定逻辑外移。

## 5. 下一轮计划
1. 再接入至少一个活跃区块（Summary Rail 或 Joint Band）。
2. 给基础组件补最小状态态变化支持（normal/warning/danger）。
3. 继续压缩 Runtime/Designer 壳层中的硬编码视觉块。
