---
name: Designer 构建与验证入口
description: 当前 Designer 构建、QML 资源重嵌与关联测试的可用入口
type: reference
---

- 构建入口：`build.cmd dev --scope designer --config Debug`。
- 当前 Designer exe：`build/win-msvc-debug-designer/install/bin/HuayanDesigner.exe`。
- QML 改动若未被 exe 吸收，touch `resources.qrc` 后重新构建。
- 关联测试从顶层测试目录运行：`ctest --test-dir build/win-msvc-debug-designer -R 'Designer\.Shell\.(PageMatrix|RealPageBehavior|CanvasInsertContract|NewProject|UiCanvasJourney)$' --output-on-failure`。
- 真机截图与 UIA 操作用 `designer-ux-audit/scripts/uia_probe.ps1`，不强制前台。
- 不再使用旧 `build/2716`、旧 `desktop-core` 测试域结论或旧 G1–G5 进度条目。
