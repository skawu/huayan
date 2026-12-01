---
name: Designer 真机 GUI 验证使用后台窗口捕获
description: Huayan Designer 真机 GUI 验证不得抢前台；使用 PrintWindow/窗口捕获，结合 UIA 操作，旧“无隔离即 NOT VERIFIED”已废止
type: feedback
---

SUPERSEDED: 旧规则中“不得启动 Qt Designer GUI”与“无隔离会话则可见 GUI 一律 NOT VERIFIED”已被后续事实取代。当前项目已确认 Windows console session 可用、install/bin 已部署 Qt、Designer 可真实启动。新规则见 `feedback_background_window_capture.md` 与 `project_gui_env_real_desktop.md`。

Huayan Designer 的真机 GUI 验证应当：

- 使用真实运行中的 Designer 窗口；
- 不强制前台、不抢占 Human 桌面；
- 用 `PrintWindow` / 后台窗口捕获获取截图；
- 用 UIA 或等价可观察输入执行动作；
- 区分入口态、工程态、画布态、校验/预览态；
- 把截图与动作结果作为 UX 证据，不用构建/CTest 替代。

**Why:** Human 曾纠正“技术上可以运行，但不一定非得强制前台”。此前强制前台导致抓错窗口、干扰 Human 桌面，并产生错误证据。

**How to apply:** 任何 Designer UX 走查、状态对照、布局审查，都按真机窗口 + 后台捕获 + UIA 操作执行；无法取得窗口时标 NOT VERIFIED，但不得因为“无隔离会话”这一旧理由预先放弃。
