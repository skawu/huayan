# MVP 样例工程说明

## 路径
- `examples/projects/regression/mvp-configuration-loop.huayan.json`

## 作用
- 作为华颜 V1 当前正式回归样例。
- 验证 Designer → ProjectDocument → Runtime 的最小闭环。
- 覆盖结构化 `bindingModels` 与 `actionModels` 的样例链路。

## 样例内容
- 1 个状态类组件实例。
- 1 组结构化 `bindingModels`。
- 1 组结构化 `actionModels`。
- 1 条可被 Runtime 直接消费的工程实例路径。

## 使用方式
1. 用 Designer 打开或生成该样例工程。
2. 修改至少一个属性、binding 或 action。
3. 保存后确认工程文件变化。
4. 用 Runtime 从 install 后目录加载同一工程并验证执行链。

## 回归入口
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\validation\Invoke-MvpRegression.ps1 -InstallRoot build/local-dev/install -ProjectPath examples/projects/regression/mvp-configuration-loop.huayan.json
```
