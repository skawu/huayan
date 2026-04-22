# 华颜 V1 技术架构

## 1. 顶层分层

- Designer：负责工程编辑、属性编辑、绑定/动作编辑、样例工程打开与保存。
- Runtime：负责页面加载、组件渲染、标签绑定与动作执行。
- Shared/Core：负责 ProjectDocument、元数据、标签服务、WidgetFactory 等共享能力。
- Validation / Product Pipeline：负责 smoke、regression、编码检查、产品流水线与打包入口。
- Packaging / Deploy：负责 install、deploy、ZIP/安装器产物。

## 2. 正式目录

- `designer/src/`
- `designer/qml/app/`
- `designer/qml/components/`
- `runtime/src/`
- `runtime/qml/app/`
- `runtime/qml/components/`
- `runtime/templates/`
- `shared/core/`
- `shared/qml/theme/`
- `shared/resources/`
- `examples/projects/`
- `tools/product/`
- `tools/validation/`

## 3. 依赖方向

- Designer 可依赖 `designer/qml/components/`、`shared/core/`、`shared/qml/theme/`
- Runtime 可依赖 `runtime/templates/`、`runtime/qml/components/`、`shared/core/`、`shared/qml/theme/`
- `shared/core/` 不依赖 Designer 或 Runtime 具体页面实现
- `tools/product/` 只编排产品流水线，不承载业务逻辑
- `tools/validation/` 只承载 smoke/regression/encoding 等验证脚本

## 4. 正式入口

- Designer 正式 root：`qrc:/designer/qml/app/HyDesignerApp.qml`
- Runtime 正式 root：`qrc:/runtime/qml/app/HyRuntimeApp.qml`
- 窗口主实现分别落在：
  - `designer/qml/app/HyDesignerWindow.qml`
  - `runtime/qml/app/HyRuntimeWindow.qml`
  - `runtime/qml/app/HyRuntimeScene.qml`

## 5. 命名体系 Phase 1

- 正式公共组件向 `Hy*` 收口
- 正式入口向 `HyDesigner*` / `HyRuntime*` 收口
- 共享设计令牌统一为 `HySharedDesignTokens.qml`
- 旧 `legacy/deprecated` 目录不再保留

## 6. IEC 61499 / 4diac 架构位置

后续若接入，将位于 Shared/Core 与 Runtime 扩展边界之间，作为工业控制扩展层，不进入当前 V1 正式主链实现。
