# 产品工程骨架 Phase 2（PR-BE 修复版）

## 1. 本轮目标
- 继续减少兼容壳负担，让正式活跃 root 承载真实入口配置。
- 在 ZIP 基线上补齐安装器级骨架（NSIS skeleton）。
- 增强 install/deploy/package 主链可验证性。
- 修复并固化中文文档/样例工程编码治理。

## 2. 兼容壳下沉结果
- Runtime：`title / visibility / flags` 从 `runtime/RuntimeShell.qml` 下沉至 `runtime/qml/app/RuntimeApp.qml`。
- Designer：`title` 从 `src/DesignerShell.qml` 下沉至 `designer/qml/app/DesignerApp.qml`。
- 旧壳继续保留兼容职责，正式 root 不再仅是空包装。

## 3. 安装器级骨架路线
- 采用 `CPack + NSIS` 骨架路线。
- `CMakeLists.txt` 中启用 `CPACK_GENERATOR=ZIP;NSIS`，并补最小 NSIS 配置：
  - `CPACK_NSIS_DISPLAY_NAME`
  - `CPACK_NSIS_PACKAGE_NAME`
  - `CPACK_NSIS_CONTACT`
  - `CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL`
  - `CPACK_NSIS_MODIFY_PATH`

## 4. install/deploy/package 收口
- `tools/product/Invoke-ProductPipeline.ps1` 增加 deploy 完整性检查：
  - `SCADADesigner.exe`
  - `SCADARuntime.exe`
  - `qml/`
  - `plugins/platforms/qwindows.dll`
  - `dxcompiler.dll`
  - `dxil.dll`
- 增加 ZIP 解包校验和安装器尝试结果汇总（成功路径或错误信息）。

## 5. PR-BE 编码回归与修复
- 回归根因：PowerShell 默认编码读取中文后再 UTF-8 回写，造成内容级乱码。
- 受影响文件：
  - `docs/architecture/product-engineering-phase-2.md`
  - `docs/product/configuration-mvp-phase-3.md`
  - `docs/product/mvp-sample-project.md`
  - `examples/projects/regression/mvp-configuration-loop.huayan.json`
- 修复动作：
  - 恢复并重写为正常中文内容。
  - 统一为 UTF-8 无 BOM。
  - 新增最小编码校验脚本并纳入验证链。

## 6. 本轮真实工程结构动作
- 收口 `designer/qml/app/` 与 `runtime/qml/app/` 入口职责。
- 收口 `tools/product/` 与 `tools/validation/` 验证边界：产品流水线统一串联 smoke/regression。

## 7. 下一轮建议
- 在具备 `makensis` 环境后验证 NSIS 实产物。
- 持续下沉入口邻近逻辑到正式 app root。
- 持续执行编码校验，避免中文文档再次回归乱码。
