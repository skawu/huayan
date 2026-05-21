# 华颜 V1.0.0.0 发布准入门槛

## 1. 功能清单对齐
发布前必须与当前产品基线 `docs/01-product/product-rebaseline.md` 对齐，确保 V1.0.0.0 必做项满足开箱即用目标。

## 2. 工程与运行准入
1. 顶层 `build/` 可完成 `configure / build / install`。
2. Designer 正式 exe 启动并通过 smoke。
3. Runtime 正式 exe 启动并通过 smoke。
4. Runtime 可加载主样例：`examples/projects/v1/huayan-v1-baseline.hy`。
5. 工程闭环验证通过（Designer 保存后，Runtime 可加载保存结果）。

## 3. 样例准入（PR-CB）
1. `examples/projects/v1/scenarios/` 不少于 5 个场景样例。
2. 每个样例至少满足：
   - 5 个组件实例
   - 3 条绑定
   - 1 条动作
3. `tools/validation/regression/Invoke-V1SampleProjects.ps1` 批量验证通过。

## 4. 可视化启动准入
1. `tools/validation/visual/Invoke-VisualStartupCheck.ps1` 通过（MainWindowHandle 非 0，无启动关键错误）。
2. install 目录下的 Designer 启动后可见窗口（MainWindowHandle 非 0）。
3. install 目录下的 Runtime 启动后可见窗口（MainWindowHandle 非 0）。
4. ZIP 解压目录下的 Designer 启动后可见窗口（MainWindowHandle 非 0）。
5. ZIP 解压目录下的 Runtime 启动后可见窗口（MainWindowHandle 非 0）。
6. 可视化启动验收默认不截图，截图仅通过 `-CaptureScreenshot` 参数启用。

## 5. 交付准入
1. Product pipeline 通过。
2. ZIP package 生成成功。
3. ZIP 内必须包含：
   - `README_CN.md`（或 `docs/user/quick-start-from-package-v1.md`）
   - `examples/projects/v1/huayan-v1-baseline.hy`
   - `examples/projects/v1/scenarios/*.hy`
   - `docs/user/sample-projects-v1.md`
   - `docs/user/quick-start-from-package-v1.md`
4. 编码检查通过（UTF-8 无 BOM）。
5. 最终提交已 push，且 `git status --short --branch` 干净。

## 6. 安装器判定（V1.0.0.0）
1. ZIP package 为必需发布形态。
2. NSIS installer 在当前版本不是阻断项。
3. 如果构建环境缺少 `makensis`，必须在发布说明中明确"已提供 ZIP，NSIS 后续补齐"。

## 7. 截图资产准入规则

1. 所有入库截图必须符合 `docs/07-release/screenshot-and-visual-evidence-policy.md` 规范。
2. 自动化 smoke / regression 测试默认不生成截图。
3. 截图只允许在 release 视觉资产验收任务中生成。
4. 截图必须只包含产品窗口内容，不得包含桌面、IDE、本机路径、用户名、终端命令、个人信息或无关窗口。
5. 不合格截图不得入库。
6. 截图入库前必须经过人工审核。
7. 临时调试截图必须放在 `build/` 或临时目录，不得提交。

## 8. Qt 核心 DLL 部署完整性
1. `tools/validation/regression/Invoke-WindowsDeployLayoutCheck.ps1` 通过（检查 Qt6Core.dll、Qt6Gui.dll、Qt6Qml.dll、Qt6Quick.dll、Qt6Network.dll、platforms/qwindows.dll、qml/QtQuick/*）。
2. install 目录和 ZIP 解压目录均通过检查。

## 9. 阻断项
1. 样例数量不足或样例加载失败。
2. ZIP 缺少 quick start / 主样例 / 场景样例 / 样例说明任一项。
3. build/install/pipeline/package 任一失败。
4. 文档或样例出现乱码、JSON 非法。
5. 最终未 push 或仓库不干净。
6. Qt6Qml.dll 缺失，导致 Designer/Runtime 启动失败。
7. 可视化启动验收未通过。
