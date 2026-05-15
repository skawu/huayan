# Huayan Qt Build Verify Skill

## Description

Huayan Qt / QML 本地构建与验证规则。deepseek-tui / 本地 AI Worker 在修改 Huayan 代码或构建脚本前，必须遵守本 Skill。

## Project Baseline

- Qt / QML 主线不可漂移。
- Huayan 是 Qt 6.8.x / QML / C++ 本地工业 SCADA 项目。
- Runtime First，不得用 Web / Electron / React / Vue 替代 Designer 或 Runtime 主线。
- 构建与验证必须优先服务 Runtime、Designer、样例工程和产品流水线。

## Build Rules

必须遵守：

- 唯一构建目录：仓库顶层 `build/`。
- 推荐入口：`tools/product/Invoke-V1Build.ps1`。
- 优先使用 CMake + Ninja。
- 不提交 `build/`、`dist/`、本地日志或产物。

禁止：

```text
cmake ..
make
nmake
Visual Studio 生成器随意构建
build-windows/
build-linux/
build-debug/
```

## Verification Chain

根据任务范围选择验证级别：

```text
docs-only        -> Markdown / 文档检查
qml-only         -> QML 语法 / import / 资源影响检查
shared-core      -> C++ / schema / shared tests
runtime          -> Runtime smoke + sample load
release-deploy   -> Invoke-V1Build + ProductPipeline
```

重要变更建议执行：

```text
Invoke-V1Build
Designer smoke
Runtime smoke
SampleProjects
ProductPipeline
EncodingCheck
```

## Required Report

回写 PR 时必须说明：

```text
验证级别：
执行命令：
通过项：
失败项：
未执行项及原因：
是否影响 Runtime：
是否影响 Designer：
是否影响 V1.0.0.0：
```

## Forbidden

- 不得因为本地环境缺失而随意改构建系统。
- 不得绕过 smoke / product pipeline 声称完成。
- 不得把截图或日志产物提交进仓库。
- 不得为一次任务创建多个临时构建目录。