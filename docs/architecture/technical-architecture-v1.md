# 华颜 V1 技术架构

## 1. 顶层技术分层
- Designer：工程编辑、组件插入、属性编辑、绑定/动作配置入口。
- Runtime：工程实例消费、组件渲染、绑定执行、动作执行。
- Shared / Core：工程模型、元数据注册、共享令牌、公共基础能力。
- ProjectDocument：工程文件主模型与读写主链。
- Metadata Registry：组件元数据注册、Designer 读取、Runtime 运行入口映射。
- Validation / Product Pipeline：构建、install、smoke、regression、encoding、package。
- Packaging / Deploy：Qt deploy、install 布局、ZIP / 安装器产物。

## 2. Qt 6 / CMake 工程关系
- `designer/CMakeLists.txt`：Designer 可执行程序与其 QML 入口。
- `runtime/CMakeLists.txt`：Runtime 可执行程序与其 QML 入口。
- 根 `CMakeLists.txt`：共享资源、产品流水线、install/package 整体编排。

## 3. QML 根、组件层、模板层、共享层的依赖方向
- `designer/qml/app` -> `designer/qml/components` -> `shared/`
- `runtime/qml/app` -> `runtime/templates` -> `runtime/qml/components` / `runtime/components` -> `shared/`
- `shared/` 不依赖 Designer / Runtime 具体界面层。

## 4. 允许依赖与禁止依赖
### 允许
- Designer / Runtime 依赖 Shared / Core。
- 模板层依赖组件层。
- 产品脚本依赖 validation 脚本入口。

### 不允许
- Shared / Core 反向依赖 Designer / Runtime QML 壳层。
- Designer 直接依赖 Runtime 模板实现细节。
- validation 承载产品构建主逻辑。

## 5. 正式入口与兼容壳关系
- 正式 Designer root：`qrc:/designer/qml/app/DesignerApp.qml`
- 正式 Runtime root：`qrc:/runtime/qml/app/RuntimeApp.qml`
- 兼容壳：`src/DesignerShell.qml`、`runtime/RuntimeShell.qml`

当前策略是“正式入口优先，兼容壳逐步下沉与缩薄”，而不是立即删除历史壳层。

## 6. 当前技术边界
- ProjectDocument 是工程文件主链。
- Metadata Registry 是组件注册与运行入口映射主链。
- Designer 与 Runtime 通过工程文件和元数据闭环，不直接共享页面实例状态。

## 7. IEC 61499 / 4diac 的技术架构位置
- 位于 Shared / Core 之上的未来工业扩展边界。
- 未来可通过独立桥接层接入，不应直接侵入当前 Designer / Runtime 活跃层。
- 当前阶段只保留架构插槽与文档说明，不进入真实实现。

## 8. Phase 1 重构重点
1. 继续把活跃 QML 组件迁入正式 `designer/qml/` 与 `runtime/qml/`。
2. 继续压缩兼容壳职责。
3. 继续把 examples、tools、validation 收口成清晰的产品工程骨架。
