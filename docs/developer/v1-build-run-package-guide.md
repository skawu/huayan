# 华颜 V1 构建 / 运行 / 打包指南

## 1. 推荐入口

- 本地构建推荐入口：`tools/product/Invoke-LocalBuild.ps1`
- 产品流水线推荐入口：`tools/product/Invoke-ProductPipeline.ps1`
- 编码检查入口：`tools/validation/Invoke-EncodingCheck.ps1`

## 2. 正式主路径

- Designer 正式入口：`designer/qml/app/`
- Designer 活跃组件：`designer/qml/components/`
- Runtime 正式入口：`runtime/qml/app/`
- Runtime 正式组件：
  - `runtime/qml/components/base/`
  - `runtime/qml/components/common/`
  - `runtime/qml/components/process/`
  - `runtime/qml/components/overview/`
  - `runtime/qml/components/video/`
- 工程模型主路径：`shared/core/`

## 3. 只允许使用顶层 `build/`

V1 当前统一要求：

1. 清理旧 `build/`
2. 只使用顶层 `build/` 做 configure
3. 只使用顶层 `build/` 做 build
4. 只使用顶层 `build/` 做 install
5. 只基于 install 输出做 smoke / regression / package

## 4. 正式样例与回归样例

- 正式 V1 样例：
  - `examples/projects/v1/huayan-v1-baseline.huayan.json`
- regression 样例：
  - `examples/projects/regression/mvp-configuration-loop.huayan.json`

建议：

- 交付验证优先看正式 V1 样例
- 闭环回归优先看 regression 样例

## 5. 最小验证链

1. configure
2. build
3. install
4. Designer smoke
5. Runtime smoke
6. Runtime 加载正式 V1 样例
7. regression
8. package
9. encoding check

## 6. smoke / regression / package 的角色

- `smoke`
  - 验证 Designer / Runtime install 后可启动
- `regression`
  - 验证最小闭环链没有回归
- `package`
  - 验证 ZIP 产物可生成

## 7. 当前注意事项

1. `src/DesignerShell.qml` 仍是兼容壳，不要把新活跃实现继续堆回去。
2. `runtime/components/` 和 `runtime/qml/components/legacy/` 已不再是正式主路径。
3. 交付结论必须同时包含 install、smoke、regression、package、encoding check。
