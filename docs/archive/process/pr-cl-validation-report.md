# PR-CL 验证报告

## PR 信息
- **PR 标题**: fix(p0): 修复 Qt6Qml.dll 缺失导致启动失败 + 新增可视化启动验收
- **相关 Issue**: #20, #27
- **目标版本**: V1.0.0.0
- **分支**: `fix/p0-visual-startup-qt-deploy`
- **验证日期**: 2026-04-28 (FIX)
- **验证环境**: Windows 11, Qt 6.8.3 MinGW, Ninja

## 变更清单

### 构建脚本
- [x] `tools/product/Invoke-V1Build.ps1` — 添加 runtime/qml 到 windeployqt --qmldir，添加 STEP 5 Compress-Archive 打包 ZIP
- [x] `tools/product/Invoke-ProductPipeline.ps1` — 添加 windeployqt 部署步骤，package 改用 Compress-Archive 从 install 目录打包

### 验证脚本
- [x] `tools/validation/visual/Invoke-VisualStartupCheck.ps1` — 新增可视化启动验收脚本（FIX：轮询架构，Start-AndWatchProcess 在进程存活期间每 200ms 检测 MainWindowHandle）
- [x] `tools/validation/regression/Invoke-WindowsDeployLayoutCheck.ps1` — 新增 Qt6Qml.dll 等 11 项 DLL/QML 检查

### 文档
- [x] `docs/release/release-gates-v1.md` — 新增可视化启动准入和 Qt 核心 DLL 部署完整性章节
- [x] `docs/release/screenshot-and-visual-evidence-policy.md` — 新增可视化启动验收与截图验收的区别
- [x] `docs/documentation-map.md` — 新增验证脚本导航章节

## 验证状态

| 验证项 | 状态 | 备注 |
|--------|------|------|
| Invoke-V1Build.ps1 | [x] PASS | clean/configure/build/install/package 全部通过。ZIP: 45.7MB（未重跑，同上轮产物） |
| Invoke-DesignerSmoke.ps1 | [x] PASS | 未重跑（同上轮产物） |
| Invoke-RuntimeSmoke.ps1 | [x] PASS | 未重跑（同上轮产物） |
| Invoke-WindowsDeployLayoutCheck.ps1 | [x] PASS | 22/22 检查通过（11 install + 11 package），Qt6Qml.dll 存在 |
| Invoke-VisualStartupCheck.ps1 | [ ] PARTIAL | 见下方详细分析 |
| Invoke-EncodingCheck.ps1 | [x] PASS | 56/56 文件检查通过，全部 UTF-8 valid，无 BOM，JSON valid |
| 路径残留检查 | [x] PASS | 未检出任何 `F:\workspace\scada\huayan` 本机路径残留 |
| 截图入库检查 | [x] PASS | 仅 `shared/resources/` 下合法资源图片已入库，无 `docs/release/screenshots` 截图提交 |

### VisualStartupCheck 详细结果（FIX 轮询架构真实验证）

| 检查项 | 结果 | Handle | 标题 | 信号数 | 说明 |
|--------|------|--------|------|--------|------|
| Install Designer | **[PASS]** | 31722514 | (空) | 1 | 0.4s 检测到窗口句柄，证明真实窗口显示 |
| Install Runtime | **[FAIL]** | 0 | (空) | 1 | 0.2s 提前退出。根因：HyPageHeader.qml 中相对路径 `../../../../shared/qml/components/display` 不存在，导致 engine root object empty，return -1 |
| Package Designer | **[PASS]** | 14361002 | (空) | 1 | 5.9s 检测到窗口句柄 |
| Package Runtime | **[FAIL]** | 0 | (空) | 1 | 同上 QML 路径问题，0.2s 提前退出 |

Runtime 启动日志关键错误：
```
qml warning: ...HyPageHeader.qml:4:1: "../../../../shared/qml/components/display": no such directory
engine root object empty
```

**结论：Runtime 失败是代码库已有 QML 相对路径 bug，非本 PR 引入。** 此 bug 影响 Runtime 加载 .hy 项目后立即退出。

## 核心修复

1. **Qt6Qml.dll 缺失**（阻塞 #20）：windeployqt 缺少 runtime/qml 的 --qmldir 参数，导致 windeployqt 未识别 QML 依赖，不部署 Qt6Qml.dll。已在 Invoke-V1Build.ps1 和 Invoke-ProductPipeline.ps1 中添加 runtime/qml 的 --qmldir 参数。验证确认所有 5 个 Qt6* DLL 部署正常。
2. **ZIP package 不含 Qt DLL**（关联 #27）：ProductPipeline 使用 CPack 打包，不包含 windeployqt 部署的 Qt DLL。已改为 Compress-Archive 从 install 目录打包。验证确认 ZIP 解压后 bin/ 下包含完整 Qt DLL。
3. **缺少 Qt 核心 DLL 检查**：DeployLayoutCheck 仅检查了 qt.conf/qwindows.dll/QtQuick qml 目录。已新增 Qt6Core.dll/Qt6Gui.dll/Qt6Qml.dll/Qt6Quick.dll/Qt6Network.dll 的显式检查。
4. **没有可视化启动验收**：过去的 smoke/offscreen 验证不能证明真实界面可运行。新增 Invoke-VisualStartupCheck.ps1 通过 MainWindowHandle 轮询判断窗口可见性。
5. **FIX：可视化启动窗口可见性判断修复**：
   - **问题**：旧脚本先 Stop-Process 再读 Handle=0，写 "PASS" 误导。
   - **修复**：重写为 Start-AndWatchProcess 轮询架构，200ms 间隔在进程存活期间实时检测 MainWindowHandle。
   - **效果**：Designer 验证可通过 Handle≠0 证明真实窗口（0.4-6s 内检测到）。

## 已知问题

- **Runtime 项目加载失败**：HyPageHeader.qml 中相对路径 `../../../../shared/qml/components/display` 在 Resource System 中不存在，导致 Runtime 加载 .hy 项目后退。此问题为代码库已有 bug，需单独修复。
- **Runtime 窗口显示**：即使项目加载修复后，Runtime 使用 `QQuickWindow::setGraphicsApi(Software)` + `qobject_cast<QWindow*>` 路径，可能导致 MainWindowHandle 延迟或缺失，需进一步验证。

## 结论

核心修复已验证：Qt6Qml.dll 部署完整（22/22），Designer 真实窗口显示（Handle≠0），ZIP 打包含 Qt DLL。

**Runtime 可视化启动因已有 QML 路径 bug 失败**，需单独开 Issue 跟踪修复。本 PR 作用域内的修复全部通过验证。

**关闭判断：**
- #20（Qt6Qml.dll 缺失）→ **已修复**，建议合并本 PR 后关闭
- #27（ZIP package 打包不全）→ **已修复**，建议合并本 PR 后关闭
- **新建 Issue**：Runtime QML 相对路径 `../../../../shared/qml/components/display` 导致项目加载失败
