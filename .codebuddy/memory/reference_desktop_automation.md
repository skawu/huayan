---
name: Designer 桌面自动化要点
description: 使用 uia_probe、稳定 objectName 与 PrintWindow 做后台真机验证，不抢前台
type: reference
---

- 使用 `C:\Users\maoxu\.codebuddy\skills\designer-ux-audit\scripts\uia_probe.ps1` 做 UIA 枚举、Invoke、set-edit 与窗口捕获。
- 优先用稳定 `objectName` 定位 QML 入口；没有 UIA name 时，补稳定 objectName 或 CTest 反例，不反复猜坐标。
- 截图用 `PrintWindow(hwnd, hdc, 2)` 后台捕获，不强制前台、不抢 Human 桌面。
- 原生 FileDialog 优先 UIA Invoke/矩形；文件名输入用聚焦 + 完整路径 + 回车。
- 应用层缩放可用 `QT_SCALE_FACTOR`，但它不等于系统 DPI 验收。
