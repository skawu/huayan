# 华颜 V1 构建、运行与打包指南

## 1. 推荐入口

- 本地构建入口：`tools/product/Invoke-LocalBuild.ps1`
- 产品流水线入口：`tools/product/Invoke-ProductPipeline.ps1`
- smoke 入口：`tools/validation/smoke/`
- regression 入口：`tools/validation/regression/`
- 编码检查入口：`tools/validation/Invoke-EncodingCheck.ps1`

## 2. 正式路径认知

- Designer 正式 QML root：`designer/qml/app/`
- Runtime 正式 QML root：`runtime/qml/app/`
- Designer 活跃组件主路径：`designer/qml/components/`
- Runtime 活跃组件主路径：
  - `runtime/qml/components/base/`
  - `runtime/qml/components/common/`
  - `runtime/qml/components/overview/`
  - `runtime/qml/components/video/`

## 3. 只允许使用顶层 `build/`

V1.0.0.0 当前阶段统一要求：

- 只使用顶层 `build/`
- 不再使用散落的子构建目录

## 4. 本地构建

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-LocalBuild.ps1 -BuildDir build -BuildType Debug
```

## 5. install 后运行

- Designer：从顶层 `build/` 的 install 输出运行
- Runtime：从顶层 `build/` 的 install 输出运行

正式 V1 样例路径：

- `examples/projects/v1/huayan-v1-baseline.huayan.json`

正式回归样例路径：

- `examples/projects/regression/mvp-configuration-loop.huayan.json`

## 6. 本地验证链

推荐顺序：

1. Designer smoke
2. Runtime smoke
3. Runtime 加载正式 V1 样例
4. MVP regression
5. 编码检查
6. 产品流水线

## 7. 产品流水线

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-ProductPipeline.ps1 -BuildDir build -BuildType Debug
```

当前产品流水线负责：

- configure
- build
- install
- Designer smoke
- Runtime smoke
- regression
- encoding check
- ZIP package
- git 状态检查

## 8. 正式样例与实验样例边界

- `examples/projects/v1/`
  - 正式 V1 交付样例
- `examples/projects/regression/`
  - 正式回归样例
- `examples/projects/experimental/`
  - 临时或实验样例

## 9. 当前交付形态

- 当前正式可交付基线：ZIP package
- 安装器骨架继续推进，但不影响当前 ZIP 基线

## 10. 仓库干净要求

- 每次提交后必须 push
- 最终仓库必须干净
- 校验命令：

```powershell
git status --short --branch
```
