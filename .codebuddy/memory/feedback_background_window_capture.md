---
name: 本地测试直接抓取运行窗口，不强制前台
description: Huayan 本地桌面测试应直接获取运行中软件界面，不要强制抢前台或用全屏截图代替
type: feedback
---

本地测试 Huayan 时应直接获取运行中软件的窗口界面（后台窗口捕获、窗口级截图或应用内渲染接口），不要把"强制 Designer 窗口到前台 + CopyFromScreen 全屏截图"作为默认手段。

**Why:** 用户 2026-11-30 明确纠正："技术上是可以做到的，Huayan 运行起来，但是不一定非得强制前台你才能操作"。此前多轮用 SetForegroundWindow + 全屏抓图，导致被 Edge/WPS 等窗口抢焦点时反复空转、截图抓错窗口、遮蔽 Human 桌面。

**How to apply:** 优先尝试 Windows PrintWindow(PW_RENDERFULLCONTENT)、窗口 DC 捕获或 Qt grabWindow/offscreen 渲染等窗口级取证；先用小脚本实测对 Qt Quick 窗口是否可用，可用则固化为 tmp/ 下脚本复用。UIA InvokePattern 本身可后台触发按钮，继续沿用，不要因"窗口不在前台"而认为无法操作或反复 BringWindowToTop。若某一捕获方式对 Qt Quick 无效，说明原因并换方案，不以"做不到"作为停止理由。
