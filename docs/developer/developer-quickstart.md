# 华颜开发者快速上手

## 1. 环境前提
- Windows 11 + PowerShell 7 或 Windows PowerShell 5.1
- Qt 6.8.3 MinGW：`C:/Qt/6.8.3/mingw_64`
- Ninja：`C:/Qt/Tools/Ninja`
- MinGW：`C:/Qt/Tools/mingw1310_64`

## 2. 推荐入口
- 本地开发入口：`tools/product/Invoke-LocalBuild.ps1`
- 产品流水线入口：`tools/product/Invoke-ProductPipeline.ps1`
- 编码检查入口：`tools/validation/Invoke-EncodingCheck.ps1`

## 3. 本地最小构建
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-LocalBuild.ps1 -BuildDir build/local-dev -BuildType Debug
```

## 4. install 后运行
- Designer：`build/local-dev/install/bin/SCADADesigner.exe`
- Runtime：`build/local-dev/install/bin/SCADARuntime.exe`

## 5. smoke / regression
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-DesignerSmoke.ps1 -InstallRoot build/local-dev/install
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-RuntimeSmoke.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-MvpRegression.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
```

## 6. 产品流水线
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-ProductPipeline.ps1 -BuildDir build/product-dev -BuildType Debug
```

该入口会串起 configure、build、install、Designer smoke、Runtime smoke、MVP regression、编码检查和 ZIP package。

## 7. 样例工程
- 正式回归样例：`examples/projects/regression/mvp-configuration-loop.huayan.json`
- 用途：验证 Designer → ProjectDocument → Runtime 的闭环。

## 8. 提交前最小检查
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-EncodingCheck.ps1
```

所有中文主文档与样例 JSON 均要求 UTF-8 无 BOM。
