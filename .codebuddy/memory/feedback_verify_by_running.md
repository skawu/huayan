---
name: Verify by running, not by compiling
description: compile-green + qml-lint green does NOT prove the Designer shell/UI loads; actually run it (Qt PATH + offscreen + reliable exit code)
type: feedback
---

不要把"编译通过 + qml-lint 干净"当成 Designer shell/UI"已验证"。必须真正跑起来看结果。

**Why:** 2026-10-23 发现真实回归——`HyP20PreviewSimulationPage.qml` 的重复属性名 `liveValues`（P20 切片 #3020 引入）让整个 Designer shell 运行期编译失败（QML 引擎才报 "Duplicate property name"），Designer 只能显示错误兜底页、根本起不来。但它在编译+qml-lint 下全绿，且 Designer.Shell 测试因构建目录缺 Qt DLL 一律 `0xc0000135`（从没跑到 QML 加载这步）而被掩盖。我曾多次以"编译绿=验证通过"汇报，等于假验证；用户一句"其它任务都能跑，到你不行了"戳破。

**How to apply:** 验证 Designer shell/UI 必须真正运行：
1. 构建产物在 `build/<preset>/bin/`；`build/` 被 gitignore，`list_dir`/`search_file` 看不到它——别误判"没产物/沙箱"。
2. 跑 Designer.Shell 测试/Designer 前：Qt bin 加进 PATH（`C:\Qt\6.8.3\msvc2022_64\bin`）+ `QT_QPA_PLATFORM=offscreen`（必要时 `QT_PLUGIN_PATH`/`QML2_IMPORT_PATH` 指同版本 Qt），否则 `0xc0000135`。
3. 取真实退出码别用 cmd 单行 `%ERRORLEVEL%`（解析期展开的假值）；用 Node `spawnSync` 或 PowerShell `$LASTEXITCODE`。
4. shell 是否加载可看 `%TEMP%/huayan-designer-startup.log`（Designer 把 QML warning/objectCreated 写那里）。
5. **QML 函数加参会悄悄打破 C++ `QMetaObject::invokeMethod` 调用方**：invokeMethod 要求参数个数精确匹配，少传就返回 false、函数根本不执行（无任何报错）。阶段 B 给 `addCanvasWidget`(4→5)/`insertSharedWidget`(2→3) 加 `widgetInfo` 参后，`shell_page_matrix_main.cpp` 仍按旧 arity 调用 → 函数没被调用 → after=0 / oid 空 → 断言失败、后续空列表越界 abort（exit 3、stdout 全缓冲丢失=零输出）。**改 QML 函数签名后必须 grep 所有 C++ invokeMethod 调用方同步补参**（PR #3027 修复）。
6. **诊断"零输出+非零退出"**：给 C++ 测试加 `fprintf(stderr,…)` 检查点（stderr 无缓冲，异常退出也留得下）+ `setvbuf(stdout,nullptr,_IONBF,0)`（防 stdout 全缓冲在 abort 时丢失）。注意 **QML `console.error` 不被 ctest 捕获**，探针要用 C++ stderr。PageMatrix 的"挂死/零输出"就是这么定位到"函数未被调用"的。
7. build.cmd 的 ctest 才是正规 Qt 测试环境（需在带 Qt 的 x64 Native Tools 提示符里跑， preset `hy-plat-win-msvc` 明说）；我手工 headless 环境对 PageMatrix 这类全 shell 走查会不稳。**`build.cmd dev --scope desktop-core` 全绿（47/47）才是可信基线**，别拿手工跑的红绿下结论。
8. **`build.cmd dev` 只跑 `unit` 标签（47 个）；`build.cmd verify` 才跑全链**（unit/contract/integration/boundary/smoke/validate + install + install-smoke）。contract/integration 级问题会被 dev 完全掩住（阶段 B 的重复属性名、invokeMethod arity、工业资产包 bytes/sha256/未解析套件引用都是 dev 绿、verify/contract 才红）。**要真实验证跑 `build.cmd verify --scope desktop-core`**；改带 bytes/sha256 清单的资产 JSON 后必须同步清单（用 Node crypto 重算），否则 contract 的 test_builtin_asset_package 挂。
