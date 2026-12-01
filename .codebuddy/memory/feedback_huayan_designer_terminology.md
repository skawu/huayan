---
name: Huayan Designer 术语与产品定位
description: 禁止用旧英文监控缩写描述 Huayan Designer；它是 Huayan 产品的组态设计器，承载产品理念、工程流程、组态语义与 Designer/Runtime 实现
type: feedback
---

Huayan Designer 必须被描述为 **Huayan 产品的组态设计器**。它承载 Huayan 产品理念、工程流程、组件/连接/绑定/套件/模板等组态语义，以及 Designer/Runtime 的 QML/C++ 实现；不得降格为通用监控开发、画图工具、Dashboard 或泛化 HMI 外壳。Skill 名称、描述、正文与自动加载规则中禁止出现旧英文监控缩写词。

**Why:** 用户 2026-11-30 明确纠正：`huayan-designer` 这个 Skill 名称错误，要求严禁出现该字眼；Huayan Designer 是 Huayan 产品的组态设计器，包括各种 Huayan 产品理念和功能的设计。此前 Skill 名称和描述把产品定位窄化成通用监控开发，会误导任务判断和实现方向。

**How to apply:** 涉及 Huayan 产品、Designer、组态能力、工程流程、Designer/Runtime 实现时，默认加载并引用 `huayan-designer` Skill。写文档、Skill、规则、记忆、PR 回执时，使用“Huayan 产品”“Huayan Designer”“组态设计器”“配置语义”“工业应用工程”等词；不得使用旧英文缩写作为产品/工具/Skill 名称或描述。
