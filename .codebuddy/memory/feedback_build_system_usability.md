---
name: 构建体系须"可用"——单命令构建并体验运行 GUI
description: Huayan 构建改进须以日常可用为目标：一条命令构建并真实启动 GUI，避免反复手拼脚本/复杂指令
type: feedback
---

改进 Huayan 构建体系时，优先保证**日常开发可用**：一条命令应完成"构建 + 安装 + 真正启动 GUI 供体验"，不要让开发者反复手拼脚本或复杂指令组合。

**Why:** 用户明确抱怨"最近一段时间从未看到过 Huayan Designer 运行起来的形态"。根因不是缺部署——`cmake/package/QtDeploy.cmake` 的 `huayan_deploy_qt_app`（→ `qt_generate_deploy_script` → windeployqt）本就把自包含的 Qt 运行时部署进 `install/bin/`；缺的是**没有 `run`/`launch` 入口**去启动 GUI，且构建链是 CI/verify 优先（只跑 headless ctest）。对照 HyRemote 有头等部署 + "deploy→run→connect" 产品流。2026-10-29 已补 `build.cmd run`（HuayanBuild.cmake `huayan_stage_run`）：configure→build→install→以真实 Qt 平台（非 offscreen）start 独立窗口，支持 `--app designer|runtime|prototype`，默认取 Scope 首个 GUI 产品。

**How to apply:** 再改 `build.cmd` / `HuayanBuild.cmake` 时，保持 `run` 可用；新增能力应面向"快速构建并体验运行"，而非继续叠加只在无头环境跑的验证门禁。不要再回到"只跑 headless 测试、永远不启动真实窗口"的工作流，那正是用户体感缺失的根源。

**关键坑（2026-10-29 实测，勿再犯）：**
- windeployqt 标准部署的安装树**平台插件只含 qwindows(+qdirect2d)，不含 qoffscreen/qminimal**。对安装树 exe 请求 `QT_QPA_PLATFORM=offscreen` 必然 qFatal（"no Qt platform plugin could be initialized"），debug 构建下还会弹 CRT Debug Error 对话框阻塞——用户看到的"频繁出现"对话框即此。`run` 已改为**无条件强制真实平台**（windows/xcb/cocoa），勿再改回"尊重已有环境变量"。
- 验证 GUI 启动**必须用 `MainWindowTitle`（如 'Huayan Designer'）判断**，不能用"进程存活"——被 fatal 对话框阻塞的进程也"活着"，会造成假阳性（我曾因此误报验证通过）。
- offscreen 门禁脚本（HuayanValidateDesignerAutomation）必须显式设 `QT_QPA_PLATFORM_PLUGIN_PATH` 指向 Kit 的 `plugins/platforms`：其候选 exe 第二顺位是安装树 exe，exe 旁的 Qt6Cored.dll 会先于 PATH 被加载，kit 插件路径需显式指明。
- Designer 启动日志在 `%TEMP%/huayan-designer-startup.log`，含 QML 警告与 lastWindowClosed/aboutToQuit 生命周期标记，排障先看它。验证 `run` 时若本机无显示器，用 `QT_QPA_PLATFORM=offscreen` 启动探测进程存活即可，不影响命令机制。
