# 华颜 V1 业务-技术-目录映射

## 1. 业务域到技术层

| 业务域 | 技术层 | 正式目录 |
| --- | --- | --- |
| 工程配置域 | Designer + ProjectDocument | `designer/src/` `designer/qml/app/` `designer/qml/components/` `shared/core/project/` |
| 运行监控域 | Runtime + Templates | `runtime/src/` `runtime/qml/app/` `runtime/templates/` |
| 组件与页面域 | 组件库 + 设计系统 | `runtime/qml/components/` `designer/qml/components/` `shared/qml/theme/` |
| 数据绑定与动作域 | 元数据 + 执行链 | `shared/core/metadata/` `shared/core/widgets/` `shared/core/project/` |
| 项目交付与部署域 | Product / Validation / Package | `tools/product/` `tools/validation/` `examples/projects/` |

## 2. 正式主路径

- Designer 正式 root：`designer/qml/app/`
- Designer 活跃组件：`designer/qml/components/`
- Runtime 正式 root：`runtime/qml/app/`
- Runtime 活跃组件：`runtime/qml/components/`
- Shared/Core：`shared/core/`
- Shared 设计令牌：`shared/qml/theme/`
- 正式样例：`examples/projects/v1/`
- 回归样例：`examples/projects/regression/`

## 3. 已退出主路径的旧目录

- `src/`
- `runtime/components/`
- `runtime/qml/components/legacy/`
- `shared/components/`
- `shared/designtokens/`
- `qml/`
- `tests/`

这些路径已经不再承担任何活跃主实现。

## 4. 命名体系映射

- 正式入口：`HyDesignerApp` / `HyDesignerWindow` / `HyRuntimeApp` / `HyRuntimeWindow` / `HyRuntimeScene`
- Runtime 公共活跃组件：逐步收口为 `Hy*`
- 共享设计令牌：`HySharedDesignTokens`
- 兼容的 `Industrial*` 组件 kind 仅保留为元数据与样例工程兼容名，不代表文件主路径

## 5. 后续非阻断收口点

- 继续把元数据 kind 与文件命名进一步统一到更完整的 `Hy*` 体系
- 继续把设计器侧核心组件逐步纳入统一品牌命名
