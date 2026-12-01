---
name: Designer 真机 GUI 可用且必须后台捕获
description: 本机可直接启动 Designer 真实窗口；用 PrintWindow/UIA 取证，不抢前台，不把 offscreen 误当真机
type: project
---

Huayan Designer 在本机可真实启动。旧结论“GUI 验收 BLOCKED / 缺 Qt 运行时”已废止。

稳定事实：

- 使用 `build/win-msvc-debug-designer/install/bin/HuayanDesigner.exe`；它已部署运行所需 Qt DLL。
- 真机窗口用 `QT_QPA_PLATFORM=windows`；offscreen 测试用 `QT_QPA_PLATFORM=offscreen`。
- 平台插件路径指向 `C:\Qt\6.8.3\msvc2022_64\plugins\platforms`。
- GDI `CopyFromScreen` / `BitBlt` 对 Qt/QML RHI 窗口会读到白底；应使用 `PrintWindow(hwnd, hdc, 2)` 后台捕获。
- 不强制前台、不抢 Human 桌面；UIA 可通过稳定 `objectName` 定位入口。
- 真实 UI 证据 = 真机窗口截图 + 用户动作 + 状态对照；构建/CTest 只是回归保护。

**How to apply:** 任何 Designer UX 审查按真机窗口 + PrintWindow + UIA 执行；无法取得窗口时标 `NOT VERIFIED`，但不得因为旧环境误判预先放弃。
