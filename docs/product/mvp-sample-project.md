# MVP 样例工程说明

## 样例路径
- `examples/projects/mvp-configuration-loop.huayan.json`

## 样例目标
- 提供可回归、可加载、可验证的最小组态闭环样例。
- 覆盖结构化 `bindingModels` 与 `actionModels` 的基础链路。
- 作为 Designer/Runtime 联调和回归基线。

## 样例内容
- 至少包含一个状态类组件实例。
- 包含一组结构化 `bindingModels`（示例：文本和数值字段）。
- 包含一组结构化 `actionModels`（示例：`setProperty`）。

## 验证方式
1. 在 Designer 中打开样例工程。
2. 修改至少一项可见字段并保存。
3. 在 Runtime 中加载同一工程，确认 binding 与 action 生效。
4. 通过 `tools/validation/Invoke-MvpRegression.ps1` 完成自动回归。
