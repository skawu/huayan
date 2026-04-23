# 产品工程骨架 Phase 1

## 1. 阶段目标
- 收口正式应用入口，区分正式路径与兼容路径。
- 建立一键产品流水线，统一 configure/build/install/smoke/package。
- 形成首个可验证 package 基线（ZIP）。

## 2. 入口与根路径收口
### Designer
- C++ 入口：`designer/src/designer_entry.cpp`
- 正式活跃 QML root：`qrc:/designer/qml/app/DesignerApp.qml`
- 兼容壳入口：`qrc:/src/DesignerShell.qml`

### Runtime
- C++ 入口：`runtime/src/main.cpp`
- 正式活跃 QML root：`qrc:/runtime/qml/app/RuntimeApp.qml`
- 兼容壳入口：`qrc:/runtime/RuntimeShell.qml`

## 3. 一键产品流水线
- 脚本：`tools/product/Invoke-ProductPipeline.ps1`
- 串联步骤：
  1. configure
  2. build
  3. install
  4. Designer install 后 smoke
  5. Runtime install 后 smoke
  6. MVP 样例工程回归
  7. ZIP package 生成

## 4. package 基线
- 当前已形成 ZIP 产物基线，可用于本地交付验证与回归。
- 验证最小要求：包内必须包含可执行文件、QML 根目录、平台插件。

## 5. 编码要求（与 PR-BE 修复联动）
- 所有中文主文档与样例 JSON 均使用 UTF-8（无 BOM）。
- 禁止使用未显式编码的批量回写脚本处理中文文件。
