# 华颜设计令牌 V1

## 1. 目标
设计令牌是华颜产品化 UI 的最小统一入口，服务于 Runtime、Designer 与共享组件，不再允许页面内继续散落硬编码颜色、字号、圆角与间距。

## 2. 代码入口
- Runtime：`runtime/qml/theme/HyDesignTokens.qml`
- 共享映射：`shared/designtokens/HySharedDesignTokens.qml`

## 3. 令牌分层
- 颜色：`colorBgBase`、`colorBgPanel`、`colorBgPanelAlt`、`colorBorder`、`colorAccent`、`colorSuccess`、`colorWarning`、`colorDanger`
- 间距：`spaceXs`、`spaceSm`、`spaceMd`、`spaceLg`、`spaceXl`
- 圆角：`radiusSm`、`radiusMd`、`radiusLg`、`radiusXl`
- 描边：`borderThin`、`dividerThin`
- 字号：`fontXs`、`fontSm`、`fontMd`、`fontLg`、`fontXl`

## 4. 使用原则
1. 新组件优先读取令牌，不允许先写死再补替换。
2. Designer 与 Runtime 使用同一套语义值，不允许两套口径分裂。
3. 中文主文档统一 UTF-8 无 BOM。

## 5. 当前接入情况
- `DesignerBottomPanel`
- `DesignerCanvasToolbar`
- `IndustrialVideoP0JointBand`
- 第二张 P0 总览页的 summary rail / bottom summary 正式组件路径
