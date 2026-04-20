# 设计令牌 V1（华颜）

## 1. 目标
- 建立可复用、可落地的样式令牌入口，避免页面内硬编码视觉值。
- 为 Runtime 与后续 Designer 统一视觉语义提供基础。

## 2. 令牌入口
- 路径：`runtime/qml/theme/HyDesignTokens.qml`
- 当前为 Phase 1，覆盖颜色、间距、圆角、描边、字号层级。

## 3. 令牌分层与命名
- 颜色：`colorBg* / colorBorder* / colorAccent / colorSuccess / colorWarning / colorDanger / colorText*`
- 间距：`spaceXs / spaceSm / spaceMd / spaceLg / spaceXl`
- 圆角：`radiusSm / radiusMd / radiusLg / radiusXl`
- 描边：`borderThin / dividerThin`
- 字号：`fontXs / fontSm / fontMd / fontLg / fontXl`

## 4. 使用规则
- 新基础组件必须优先使用令牌，不允许写死颜色和圆角。
- 页面层组件允许保留少量过渡值，但需逐步替换到令牌。
- 同一语义（例如状态色）只能使用统一令牌，避免同义多值。

## 5. 下一轮计划
1. 把 Designer 活跃信息面板接入同一套令牌入口或映射层。
2. 扩展阴影、边框透明度和层级对比令牌。
3. 给组件元数据增加“样式令牌推荐项”字段。
