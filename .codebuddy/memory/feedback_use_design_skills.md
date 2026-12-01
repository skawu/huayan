---
name: UI 实现必须由设计与原型 Skill 加持
description: 用户 2026-11-30 要求：Huayan Designer 交互/界面实现必须调用设计、美观、原型能力 Skill，不能再用粗糙原型直接交付
type: feedback
---

Huayan Designer 的交互和界面实现，必须先由设计、美观、原型能力相关 Skill 加持，再做 QML 实现；禁止只按功能可用性粗糙堆叠按钮、表单和页面。

**Why:** 用户 2026-11-30 明确要求“以设计、美观、原型能力的 Skills 加持进行开发实现，不要再这么糙”。此前多轮交互问题反复返工，根因是跳过设计训练、视觉层级和原型走查，只把功能接上线。

**How to apply:** 任何 Designer UI/UX 改动必须先加载 `ui-ux-pro-max`、`huayan-designer`、`designer-design-system-gate` 与 `designer-ux-audit`，并按需加载 `mvvm`、原型、视觉验证、可访问性 Skill；先形成结构、状态、用户动作链、Shell 单元归属、桌面 IDE 语言和视觉层级，再写 QML。停下前必须有真实 Designer 截图/走查与状态对照，证明用户可理解、可操作、状态清楚；编译和 CTest 只是不回归底线，不是设计验收。
