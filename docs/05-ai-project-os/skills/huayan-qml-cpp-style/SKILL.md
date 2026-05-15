# Huayan QML / C++ Style Skill

## Description

Huayan QML / C++ 代码风格与不可漂移规则。deepseek-tui / 本地 AI Worker 在修改 Designer、Runtime、shared、tests 相关文件时必须遵守本 Skill。

## Non-drift Principles

- Qt/QML 主线不可漂移。
- Runtime First 不可漂移。
- 模型驱动不可漂移：DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService。
- 工业可信度不可漂移。
- 煤矿优先不可遗忘。
- 禁止用 Web / Electron / React / Vue 替代 Designer 或 Runtime 主线。

## QML Rules

- QML 类型文件使用 `PascalCase.qml`。
- `id` / `property` / `function` 使用 `lowerCamelCase`。
- 禁止混用 `snake_case` / `kebab-case` 作为 QML 标识符。
- 优先采用 Qt 6 风格。
- 新增组件应考虑 `pragma ComponentBehavior: Bound`。
- 避免把工业 UI 做成普通后台 Dashboard。
- Runtime / Designer 组件应保持工业现场可信度，不做炫技式 UI。

## C++ Rules

- 类名：`PascalCase`。
- 函数、参数、局部变量：`lowerCamelCase`。
- 私有成员：`m_memberName`。
- 常量：`kName`。
- 遵守 CMake 当前 C++ 标准配置。
- 不得为局部问题引入大规模框架重构。

## File Naming

- 文档：`kebab-case.md`。
- SVG 资产：`kebab-case.svg`。
- QML 类型文件：`PascalCase.qml`。
- JSON / Schema：优先 `kebab-case` 或沿用生态既有命名。

## Required Review Before Change

修改前必须判断：

```text
是否影响 Designer：
是否影响 Runtime：
是否影响 shared QML：
是否影响 schema / .hy：
是否影响示例工程：
是否触发 Owner Gate：
```

## Forbidden

- 不得无 Issue 改动核心 UI 体系。
- 不得把 Runtime 价值降级为 Designer 附属。
- 不得引入 Web 技术替代 Qt/QML 主线。
- 不得进行无关大规模格式化。
- 不得混入未声明的 UI 风格重设计。