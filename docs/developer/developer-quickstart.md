# 华颜开发者快速上手

## 1. 先认正式骨架
- 正式 Designer 入口：`designer/src/designer_entry.cpp` -> `qrc:/designer/qml/app/DesignerApp.qml`
- 正式 Runtime 入口：`runtime/src/main.cpp` -> `qrc:/runtime/qml/app/RuntimeApp.qml`
- 正式回归样例：`examples/projects/regression/mvp-configuration-loop.huayan.json`

## 2. 推荐工作流入口
- 本地构建：`tools/product/Invoke-LocalBuild.ps1`
- 产品流水线：`tools/product/Invoke-ProductPipeline.ps1`
- smoke：`tools/validation/smoke/`
- regression：`tools/validation/regression/`
- 编码检查：`tools/validation/Invoke-EncodingCheck.ps1`

## 3. 最小本地构建
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-LocalBuild.ps1 -BuildDir build/local-dev -BuildType Debug
```

## 4. install 后运行
```powershell
build/local-dev/install/bin/SCADADesigner.exe
build/local-dev/install/bin/SCADARuntime.exe --project examples/projects/regression/mvp-configuration-loop.huayan.json
```

## 5. 基本验证
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-DesignerSmoke.ps1 -InstallRoot build/local-dev/install
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-RuntimeSmoke.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-MvpRegression.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-EncodingCheck.ps1
```

## 6. 推荐理解顺序
1. 先看 `docs/product/v1-commercial-scada-definition.md`
2. 再看 `docs/product/business-architecture-v1.md`
3. 再看 `docs/architecture/technical-architecture-v1.md`
4. 最后看 `docs/architecture/repository-structure-v1-map.md`

## 7. 对新开发者的最低要求
- 不直接从历史壳层开始理解项目。
- 优先使用产品脚本，不手拼零散命令。
- 优先使用正式回归样例，不自己临时造验证路径。
