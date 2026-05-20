> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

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
