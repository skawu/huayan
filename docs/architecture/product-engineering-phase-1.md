# 产品工程骨架 Phase 1

## 1. 本轮目标

本轮目标不是继续页面开发，而是把项目从“可运行的 Qt/QML 工程”继续收口到“更像可交付产品的 Qt 6 / CMake 工程”。

重点包括：

1. 收口正式活跃 QML root
2. 固化一键产品流水线
3. 生成并验证当前平台可用的 package 产物
4. 继续收口 UTF-8 无 BOM 规范
5. 推进一步工程目录职责清晰度

## 2. 正式入口与兼容入口边界

### Designer

- C++ 入口：`designer/src/designer_entry.cpp`
- 正式活跃 QML root：`qrc:/designer/qml/app/DesignerApp.qml`
- 兼容壳入口：`qrc:/src/DesignerShell.qml`

### Runtime

- C++ 入口：`runtime/src/main.cpp`
- 正式活跃 QML root：`qrc:/runtime/qml/app/RuntimeApp.qml`
- 兼容壳入口：`qrc:/runtime/RuntimeShell.qml`

当前策略是：先把正式活跃 root 收口到更清晰的目录，再逐步把旧壳里的活跃实现下沉到正式根附近。旧入口暂不直接删除，以保证现有验证链和兼容路径不回归。

## 3. 一键产品流水线包含哪些步骤

本轮新增 `tools/product/Invoke-ProductPipeline.ps1`，统一串起：

1. `cmake configure`
2. `cmake build`
3. `cmake install`
4. install 后 `Designer` 短时验证
5. install 后 `Runtime` 短时验证
6. MVP 正式样例工程闭环回归
7. `cpack -G ZIP` 生成当前平台 package 产物

输出结果统一为 JSON 摘要，便于后续作为本地产品流水线入口复用。

## 4. 本轮 package 产物与验证方式

当前平台产物为：

- Windows ZIP 包（通过 `CPack` 生成）

验证方式：

1. 运行 `tools/product/Invoke-ProductPipeline.ps1`
2. 检查 `PackagePath`
3. 解压 ZIP
4. 确认包内至少包含：
   - `bin/SCADADesigner.exe`
   - `bin/SCADARuntime.exe`
   - `qml/`
   - `plugins/platforms/qwindows.dll`

这一步的目标不是一次做到完整安装器，而是先形成一个可验证、可交付、可回归的 package 基线。

## 5. UTF-8 无 BOM 为什么必须严格执行

中文主文档已经成为主版本，如果继续混入 BOM 或本地遗留编码：

- PowerShell 和脚本读取容易出现乱码
- JSON / 文档在回归工具链中容易出现隐性差异
- 产品化文档无法作为稳定基线长期维护

因此本轮继续把涉及的中文主文档和样例工程统一到 UTF-8 无 BOM。

## 6. 本轮真实工程结构动作

本轮真实结构动作包括两项：

1. 建立 `designer/qml/app/` 与 `runtime/qml/app/`，明确正式活跃 QML root
2. 建立 `tools/product/`，把一键产品流水线从 `tools/validation/` 之上再抬一层

## 7. 下一轮推进方向

下一轮继续围绕“更稳定交付态”推进：

1. 继续把历史兼容壳逻辑往正式 root 下沉
2. 继续补 install / deploy / package 的平台差异细节
3. 继续把验证脚本和 package 验证纳入更稳定的本地回归链
