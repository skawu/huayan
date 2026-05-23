# 华颜 V1 技术架构

## 1. 顶层技术分层

- Designer：负责工程编辑、属性编辑、Binding/Action 编辑、样例工程打开与保存。
- Runtime：负责页面加载、组件渲染、标签绑定与动作执行。
- Shared/Core：负责 ProjectDocument、Metadata Registry、标签服务、WidgetFactory 等共享能力。
- Validation / Product Pipeline：负责 smoke、regression、编码检查、产品流水线与打包入口。
- Packaging / Deploy：负责 install、deploy、ZIP/安装器产物。

## 2. 正式目录与分层关系

- `designer/src/`：Designer C++ 正式入口。
- `designer/qml/app/`：Designer 正式 QML root。
- `designer/qml/components/`：Designer 活跃组件主路径。
- `runtime/src/`：Runtime C++ 正式入口。
- `runtime/qml/app/`：Runtime 正式 QML root。
- `runtime/qml/components/`：Runtime 活跃组件主路径。
- `runtime/templates/`：Runtime 页面模板层。
- `shared/core/`：ProjectDocument、Metadata Registry、ProjectModel、WidgetMetaRegistry。
- `shared/qml/theme/`：共享设计令牌与品牌主题。
- `tools/validation/`：smoke、regression、encoding 检查。
- `tools/product/`：本地构建、产品流水线、package 入口。

## 3. 依赖方向

- Designer 可以依赖 `designer/qml/components/`、`shared/core/`、`shared/qml/theme/`。
- Runtime 可以依赖 `runtime/templates/`、`runtime/qml/components/`、`shared/core/`、`shared/qml/theme/`。
- `shared/core/` 不依赖 Designer 或 Runtime 的具体页面实现。
- `tools/product/` 只编排产品流水线，不承载业务逻辑。
- `tools/validation/` 只承载 smoke / regression / encoding 等验证脚本。

## 4. 正式入口

- Designer 正式 root：`qrc:/designer/qml/app/HyDesignerApp.qml`
- Runtime 正式 root：`qrc:/runtime/qml/app/HyRuntimeApp.qml`
- 窗口主实现分别位于：
  - `designer/qml/app/HyDesignerWindow.qml`
  - `runtime/qml/app/HyRuntimeWindow.qml`
  - `runtime/qml/app/HyRuntimeScene.qml`

## 5. 命名体系统一

- 正式入口统一收口到 `HyDesigner*` / `HyRuntime*`。
- 共享设计令牌统一为 `HySharedDesignTokens.qml`。
- Runtime 公共核心组件逐步收口到 `Hy*`。
- `Industrial*` 仅作为样例工程和兼容元数据 kind 保留，不再作为主文件路径命名。

## 6. IEC 61499 / 4diac 的技术位置

IEC 61499 / 4diac 预留在 Shared/Core 与 Runtime 扩展边界之间，作为后续工业扩展层接入；当前 V1 不进入真实功能实现，只保留架构位置。
