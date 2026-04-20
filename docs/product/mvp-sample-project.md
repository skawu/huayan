# MVP 样例工程说明

## 样例路径

- `examples/projects/mvp-configuration-loop.huayan.json`

## 这个样例验证了什么

- 一个状态类组件实例可以被 Runtime 真实加载
- 结构化 `bindingModels` 可以驱动文本、数值和可见性类字段
- 结构化 `actionModels` 可以驱动 `setProperty` 类最小动作执行
- Designer / ProjectDocument / Runtime 闭环可以围绕同一个工程文件工作

## Designer 如何使用它

- 作为最小组态闭环回归样例使用
- 用于验证 Inspector 中最小可见的 binding/action 配置链
- 用于验证保存后工程文件中的 `bindingModels / actionModels` 是否一致
- 推荐配合 `tools/validation/Invoke-MvpRegression.ps1` 做统一回归

## Runtime 如何加载它

- 优先从 install/deploy 后目录运行 `SCADARuntime.exe`
- 使用 `--project examples/projects/mvp-configuration-loop.huayan.json` 加载
- 通过运行时日志和实例结果验证 binding/action 是否生效

## 它在后续回归中的作用

- 作为组态 MVP 的正式回归样例
- 作为 install 后 Runtime 验证的标准工程
- 作为后续 binding/action 执行链扩深时的稳定基线
