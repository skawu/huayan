# 华颜 V1 构建、运行与打包指南

## 1. 推荐入口
- 本地构建入口：`tools/product/Invoke-LocalBuild.ps1`
- 产品流水线入口：`tools/product/Invoke-ProductPipeline.ps1`
- smoke 入口：`tools/validation/smoke/`
- regression 入口：`tools/validation/regression/`
- 编码检查入口：`tools/validation/Invoke-EncodingCheck.ps1`

## 2. 本地开发构建
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-LocalBuild.ps1 -BuildDir build -BuildType Debug
```

## 3. install 后运行
```powershell
build/install/bin/SCADADesigner.exe
build/install/bin/SCADARuntime.exe --project examples/projects/regression/mvp-configuration-loop.huayan.json
```

## 4. 本地验证链
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-DesignerSmoke.ps1 -InstallRoot build/install
powershell -ExecutionPolicy Bypass -File .\tools\validation\smoke\Invoke-RuntimeSmoke.ps1 -InstallRoot build/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-MvpRegression.ps1 -InstallRoot build/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
```

## 5. V1 产品流水线
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\product\Invoke-ProductPipeline.ps1 -BuildDir build -BuildType Debug
```

流水线默认串起 configure、build、install、Designer smoke、Runtime smoke、MVP regression、encoding check、ZIP package 和 git 状态检查。

## 6. 干净仓库检查

- **脚本化检查**：`tools/product/Invoke-ProductPipeline.ps1` 末尾会自动检查 git 状态
- **要求**：每次 commit + push 后仓库必须干净
- **验证命令**：`git status --short --branch`

## 7. 正式样例位置
- 正式回归样例：`examples/projects/regression/mvp-configuration-loop.huayan.json`
- 正式 V1 样例目录：`examples/projects/v1/`
- 实验样例目录：`examples/projects/experimental/`

## 7. 打包与交付
- 当前交付基线：ZIP package
- 验证方式：走 `Invoke-ProductPipeline.ps1` 并校验 ZIP 内 Designer/Runtime/QML root/平台插件
- 安装器骨架：后续继续推进，但不影响当前 ZIP 可交付基线

## 8. V1 硬规则
- 只允许使用顶层 `build/` 目录进行构建
- V1 首个可发布版本号固定为 `V1.0.0.0`
- 每次 commit + push 后仓库必须干净
