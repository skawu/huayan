# 华颜 V1 构建-运行-打包指南

## 1. 正式入口与结构

- Designer root：`HyDesignerApp.qml`
- Runtime root：`HyRuntimeApp.qml`
- Designer 活跃实现：`designer/qml/components/`
- Runtime 活跃实现：`runtime/qml/components/`
- Shared 设计令牌：`shared/qml/theme/HySharedDesignTokens.qml`

## 2. 正式样例

- V1 正式样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- regression 样例：`examples/projects/regression/mvp-configuration-loop.huayan.json`

## 3. 开发与交付入口

- 本地构建推荐入口：`tools/product/Invoke-LocalBuild.ps1`
- 产品流水线入口：`tools/product/Invoke-ProductPipeline.ps1`
- 验证脚本入口：`tools/validation/`

## 4. 标准流程

1. `configure`
2. `build`
3. `install`
4. `smoke`
5. `regression`
6. `package`

后续所有活跃实现只进入正式目录，不再回填旧路径。
