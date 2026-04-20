# 华颜开发者快速上手

## 1. 环境前提（Windows）
- Qt：`C:/Qt/6.8.3/mingw_64`
- Ninja：`C:/Qt/Tools/Ninja`
- MinGW：`C:/Qt/Tools/mingw1310_64`
- PowerShell：建议使用 `-ExecutionPolicy Bypass` 运行项目脚本

## 2. 最小构建流程（configure/build/install/package）
### 方式 A：本地快速构建
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-LocalBuild.ps1 -BuildDir build/local-dev -BuildType Debug
```

### 方式 B：完整产品流水线
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-ProductPipeline.ps1 -BuildDir build/product-dev -BuildType Debug
```

该流水线默认串联：
1. configure
2. build
3. install
4. Designer install 后 smoke
5. Runtime install 后 smoke
6. MVP 样例工程 regression
7. ZIP package 生成与校验

## 3. 如何运行 Designer / Runtime
优先使用 install 后目录运行，避免本地依赖污染：
- Designer：`<build>/install/bin/SCADADesigner.exe`
- Runtime：`<build>/install/bin/SCADARuntime.exe`

也可用 smoke 脚本快速检查：
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-DesignerSmoke.ps1 -InstallRoot build/product-dev/install
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-RuntimeSmoke.ps1 -InstallRoot build/product-dev/install -ProjectPath examples/projects/mvp-configuration-loop.huayan.json
```

## 4. 如何跑 smoke / regression
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-MvpRegression.ps1 -InstallRoot build/product-dev/install -ProjectPath examples/projects/mvp-configuration-loop.huayan.json
```

## 5. 样例工程验证
- 样例路径：`examples/projects/mvp-configuration-loop.huayan.json`
- 最小验证：
  1. Designer 打开样例工程并保存一次
  2. Runtime 加载同一样例工程
  3. 确认 binding/action 可见生效

## 6. 编码与文档要求
- 中文主文档与样例 JSON 必须 UTF-8 无 BOM
- 提交前执行：
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-EncodingCheck.ps1
```

## 7. 新开发者最小上手路径
1. 跑 `Invoke-LocalBuild.ps1` 完成首次构建安装
2. 跑 `Invoke-ProductPipeline.ps1` 确认全链路通过
3. 阅读 `docs/product/mvp-sample-project.md` 与样例工程
4. 在小范围组件上开发并复用验证脚本回归
