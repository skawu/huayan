# 华颜设计令牌 V1

## 1. 正式令牌文件

- Runtime：`runtime/qml/theme/HyDesignTokens.qml`
- Shared：`shared/qml/theme/HySharedDesignTokens.qml`

## 2. 令牌范围

- 颜色
- 间距
- 圆角
- 描边
- 文本层级
- 状态语义

## 3. 命名约定

- 间距令牌：`spaceXs`、`spaceSm`、`spaceMd`、`spaceLg`、`spaceXl`
- 字号令牌：`fontXs`、`fontSm`、`fontMd`、`fontLg`、`fontXl`

## 4. 使用规则

- 正式组件优先使用令牌，不再手写散落颜色和间距。
- 共享令牌承担品牌映射，Runtime 令牌承担运行界面语义。
- 已退役的 `shared/designtokens/` 不再保留。
