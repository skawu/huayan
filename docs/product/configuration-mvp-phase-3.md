# 组态 MVP Phase 3

## 1. Designer 可见编辑链推进
- Inspector 在已有字段展示基础上，补充了更稳定的 binding/action 可见入口。
- 编辑结果能够回写工程模型，并在保存后进入项目文件。
- 保持旧逻辑兼容，未接入字段继续走原有路径。

## 2. 回归验证链收口
- 继续使用 `tools/validation/Invoke-MvpRegression.ps1` 做样例闭环回归。
- install 后分别执行 Designer 与 Runtime 短时验证。
- 使用同一工程样例检查保存、加载、运行一致性。

## 3. 样例工程收口
- 样例工程字段命名统一并保持语义清晰。
- 示例中保留结构化 `bindingModels` 与 `actionModels`。
- Runtime 可直接加载并完成最小闭环验证。

## 4. 后续方向
1. 扩大可见编辑字段覆盖范围。
2. 增强 Inspector 分组与交互一致性。
3. 继续提升 install/deploy/package 回归稳定性。
