# 华颜 V1 构建、运行与打包指南

## 1. 目标
这份指南对应华颜 V1 商业化工业 SCADA 的最小开发者工作流，覆盖本地构建、install 后运行、验证与打包。

## 2. 角色分工
- `tools/product/Invoke-LocalBuild.ps1`：推荐的本地开发构建入口。
- `tools/product/Invoke-ProductPipeline.ps1`：V1 交付链入口，面向完整验证与 package。
- `tools/validation/smoke/`：Designer / Runtime 短时 smoke。
- `tools/validation/regression/`：样例工程闭环回归。
- `tools/validation/Invoke-EncodingCheck.ps1`：中文文档与样例编码检查。

## 3. 本地构建
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-LocalBuild.ps1 -BuildDir build/local-dev -BuildType Debug
```

## 4. install 后运行
```powershell
build/local-dev/install/bin/SCADADesigner.exe
build/local-dev/install/bin/SCADARuntime.exe --project examples/projects/regression/mvp-configuration-loop.huayan.json
```

## 5. smoke / regression
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-DesignerSmoke.ps1 -InstallRoot build/local-dev/install
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-RuntimeSmoke.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-MvpRegression.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
```

## 6. ZIP package
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-ProductPipeline.ps1 -BuildDir build/product-dev -BuildType Debug
```

流水线会在构建目录中生成 ZIP 产物，并做解包校验。

## 7. V1 开发者最小路径
1. 用 `Invoke-LocalBuild.ps1` 完成首次构建与 install。
2. 用 smoke/regression 验证本地修改不回归。
3. 用 `Invoke-ProductPipeline.ps1` 做交付链验证与 ZIP 生成。
4. 提交前运行编码检查。
