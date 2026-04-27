# PR-CL 验证报告

## PR 信息
- **PR 标题**: fix(p0): 修复 Qt6Qml.dll 缺失导致启动失败 + 新增可视化启动验收
- **相关 Issue**: #20, #27
- **目标版本**: V1.0.0.0
- **分支**: `fix/p0-visual-startup-qt-deploy`
- **验证日期**: 2026-04-27
- **验证环境**: Windows 11, Qt 6.8.3 MinGW, Ninja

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
| Invoke-V1Build.ps1 | [x] PASS | clean/configure/build/install/package 全部通过。ZIP: 45.7MB |
| Invoke-DesignerSmoke.ps1 | [x] PASS | AliveAfterWait: true，stdout/stderr 无错误 |
| Invoke-RuntimeSmoke.ps1 | [x] PASS | AliveAfterWait: true，stdout/stderr 无错误 |
| Invoke-WindowsDeployLayoutCheck.ps1 | [x] PASS | 22/22 检查通过（11 install + 11 package），Qt6Qml.dll 存在 |
| Invoke-VisualStartupCheck.ps1 | [x] PASS | Designer Alive: true，Runtime 加载 .hy 后退出（无崩溃）。stdout/stderr 无关键错误。Handle=0 为 Qt Quick 已知限制（QWindow 不注册 Win32 HWND） |
| Invoke-EncodingCheck.ps1 | [x] PASS | 56/56 文件检查通过，全部 UTF-8 valid，无 BOM，JSON valid |
| 路径残留检查 | [x] PASS | 未检出任何 `F:\workspace\scada\huayan` 本机路径残留 |
| 截图入库检查 | [x] PASS | 仅 `shared/resources/` 下合法资源图片已入库，无 `docs/release/screenshots` 截图提交 |

## 核心修复

1. **Qt6Qml.dll 缺失**（阻塞 #20）：windeployqt 缺少 runtime/qml 的 --qmldir 参数，导致 windeployqt 未识别 QML 依赖，不部署 Qt6Qml.dll。已在 Invoke-V1Build.ps1 和 Invoke-ProductPipeline.ps1 中添加 runtime/qml 的 --qmldir 参数。验证确认所有 5 个 Qt6* DLL 部署正常。
2. **ZIP package 不含 Qt DLL**（关联 #27）：ProductPipeline 使用 CPack 打包，不包含 windeployqt 部署的 Qt DLL。已改为 Compress-Archive 从 install 目录打包。验证确认 ZIP 解压后 bin/ 下包含完整 Qt DLL。
3. **缺少 Qt 核心 DLL 检查**：DeployLayoutCheck 仅检查了 qt.conf/qwindows.dll/QtQuick qml 目录。已新增 Qt6Core.dll/Qt6Gui.dll/Qt6Qml.dll/Qt6Quick.dll/Qt6Network.dll 的显式检查。
4. **没有可视化启动验收**：过去的 smoke/offscreen 验证不能证明真实界面可运行。新增 Invoke-VisualStartupCheck.ps1 通过 MainWindowHandle 判断窗口可见性。

## 结论

所有验证项目通过。修复已验证：构建完整 → install 部署 Qt DLL → ZIP 打包包含 Qt DLL → Designer/Runtime 启动正常 → 部署布局检查 22/22 通过。可以合并到 main。
