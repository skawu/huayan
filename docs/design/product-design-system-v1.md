# 华颜产品设计系统 V1

## 1. 品牌口径

- 中文主品牌：华颜
- 产品口径：华颜 SCADA / Huayan SCADA
- 目标风格：工业场景、发布交付、现代监控界面

## 2. 正式令牌入口

- 共享令牌：`shared/qml/theme/HySharedDesignTokens.qml`
- Runtime 令牌：`runtime/qml/theme/HyDesignTokens.qml`

## 3. 命名体系

- 正式基础组件逐步收口到 `Hy*`
- 正式入口收口到 `HyDesigner*` / `HyRuntime*`
- 不再保留 `legacy`、`deprecated` 命名作为正式主路径

## 4. 组件设计原则

- 面板、卡片、状态、摘要、告警必须依赖统一令牌
- 页面中的块级区域应优先复用基础壳，而不是继续手写视觉块
- 运行监控与设计器侧都要遵守统一品牌和层级规则
