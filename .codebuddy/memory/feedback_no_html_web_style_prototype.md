---
name: Designer 必须采用桌面 IDE 视觉语言，禁止 Web 后台感
description: Human 已否决 HTML/Web 风格；Designer 的布局、控件、密度和交互必须按桌面工程 IDE，而不是 Web dashboard
type: feedback
---

Huayan Designer 必须按桌面工程 IDE 的视觉和交互语言设计，禁止 Web 后台 / dashboard 风格。

**Why:** Human 2026-12-01 明确否决“先做 HTML 高保真原型”的提议，理由是会把整个软件做成 web 风格；随后又指出当前 Designer“怎么看都像大数据 web 风格”，而它应是桌面客户端。此前多轮 UI 返工的根因之一，是我只在局部修控件，没有把“桌面 IDE”作为整套产品的视觉语言基准，导致大卡片、大留白、右上按钮组、状态胶囊、弱层级侧栏等 Web dashboard 模式持续进入 Designer。

**How to apply:** 任何 Designer 改动必须先判断它属于桌面 IDE 的哪个单元：标题/菜单栏、全局工具栏、活动栏、上下文 Dock、编辑器页签、主工作区、检查器 Dock、问题/输出 Dock、状态栏。主工作区必须是编辑器/表格/树表/画布/表单，不得用 Web dashboard 大卡片填充；工具栏必须分组、带图标/tooltip/快捷键语义；左侧必须是可展开、筛选、右键、选中同步的资源树；右侧必须是分组表单式属性检查器；底部必须是可定位的问题/输出 Dock。审查时必须专门回答“这像不像桌面工程软件”，不能用构建测试通过或 token 化替代该判断。
