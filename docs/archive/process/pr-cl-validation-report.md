# PR-CL 验证报告

## PR 信息
- **PR 标题**: fix(p0): 修复 Qt6Qml.dll 缺失导致启动失败 + 新增可视化启动验收
- **相关 Issue**: #20, #27
- **目标版本**: V1.0.0.0
- **分支**: `fix/p0-visual-startup-qt-deploy`

## 变更清单

### 构建脚本
- [x] `tools/product/Invoke-V1Build.ps1` — 添加 runtime/qml 到 windeployqt --qmldir，添加 STEP 5 Compress-Archive 打包 ZIP
- [x] `tools/product/Invoke-ProductPipeline.ps1` — 添加 windeployqt 部署步骤，package 改用 Compress-Archive 从 install 目录打包

### 验证脚本
- [x] `tools/validation/visual/Invoke-VisualStartupCheck.ps1` — 新增可视化启动验收脚本
- [x] `tools/validation/regression/Invoke-WindowsDeployLayoutCheck.ps1` — 新增 Qt6Qml.dll 等 11 项 DLL/QML 检查

### 文档
- [x] `docs/release/release-gates-v1.md` — 新增可视化启动准入和 Qt 核心 DLL 部署完整性章节
- [x] `docs/release/screenshot-and-visual-evidence-policy.md` — 新增可视化启动验收与截图验收的区别
- [x] `docs/documentation-map.md` — 新增验证脚本导航章节

## 验证状态

| 验证项 | 状态 | 备注 |
|--------|------|------|
| Invoke-V1Build.ps1 | [ ] | 需要本地构建执行 |
| Invoke-DesignerSmoke.ps1 | [ ] | 需要 install 目录存在 |
| Invoke-RuntimeSmoke.ps1 | [ ] | 需要 install 目录存在 |
| Invoke-WindowsDeployLayoutCheck.ps1 | [ ] | 需要 install 目录存在 |
| Invoke-VisualStartupCheck.ps1 | [ ] | 需要桌面环境和 install/package 存在 |
| Invoke-EncodingCheck.ps1 | [ ] | 可执行 |

## 核心修复
1. **Qt6Qml.dll 缺失**：windeployqt 缺少 runtime/qml 的 --qmldir 参数，导致 windeployqt 未识别 QML 依赖，不部署 Qt6Qml.dll。已在 Invoke-V1Build.ps1 和 Invoke-ProductPipeline.ps1 中添加 runtime/qml 的 --qmldir 参数。
2. **ZIP package 不含 Qt DLL**：ProductPipeline 使用 CPack 打包，不包含 windeployqt 部署的 Qt DLL。已改为 Compress-Archive 从 install 目录打包。
3. **缺少 Qt 核心 DLL 检查**：DeployLayoutCheck 仅检查了 qt.conf/qwindows.dll/QtQuick qml 目录。已新增 Qt6Core.dll/Qt6Gui.dll/Qt6Qml.dll/Qt6Quick.dll/Qt6Network.dll 的显式检查。
4. **没有可视化启动验收**：过去的 smoke/offscreen 验证不能证明真实界面可运行。新增 Invoke-VisualStartupCheck.ps1 通过 MainWindowHandle 判断窗口可见性。

## 结论

待构建验证通过后合并。
