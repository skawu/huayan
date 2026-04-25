# 华颜 V1 构建-运行-打包指南

## 1. 正式入口与目录

- Designer root：`HyDesignerApp.qml`
- Runtime root：`HyRuntimeApp.qml`
- Designer 活跃实现：`designer/qml/components/`
- Runtime 活跃实现：`runtime/qml/components/`
- Shared 设计令牌：`shared/qml/theme/HySharedDesignTokens.qml`

## 2. 样例工程

- V1 正式样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- regression 样例：`examples/projects/regression/mvp-configuration-loop.huayan.json`

## 3. 推荐入口

- 本地构建：`tools/product/Invoke-V1Build.ps1`
- 产品流水线：`tools/product/Invoke-ProductPipeline.ps1`
- 验证脚本：`tools/validation/`
- 模型执行规则：`docs/developer/model-execution-rules.md`

## 4. VSCode 工作流

在 VSCode 中按 `Ctrl+Shift+P`：

1. `CMake: 配置`
2. `CMake: 生成`
3. `CMake: 安装`
4. `CMake: 清理`

## 5. 标准流程

1. `configure`
2. `build`
3. `install`
4. `smoke`
5. `regression`
6. `package`

后续所有活跃实现只进入正式目录，不再回写旧路径。
