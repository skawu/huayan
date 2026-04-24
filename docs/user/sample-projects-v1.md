# 华颜 V1 样例工程说明

## 1. 主样例
- 文件：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- 作用：作为 V1.0.0.0 的主入口样例，覆盖三张核心 P0 页面。
- 关注点：
  - 主页面职责划分（总览 / 视频联合监控 / 详情处置）
  - `tags / bindingModels / actionModels` 的最小闭环
  - RuntimeDataBridge 数据驱动显示链路

## 2. 场景样例（5 个）
1. `examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json`
2. `examples/projects/v1/scenarios/pump-station-monitoring.huayan.json`
3. `examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json`
4. `examples/projects/v1/scenarios/video-joint-monitoring.huayan.json`
5. `examples/projects/v1/scenarios/power-environment-monitoring.huayan.json`

每个场景样例都包含：
- 项目名与页面角色
- `tags`
- `items`
- `bindingModels`
- `actionModels`
- 至少 5 个组件实例、至少 3 条绑定、至少 1 条动作

## 3. 如何在 Designer 打开并编辑
1. 启动 Designer。
2. 选择打开工程，指向上述 `.huayan.json` 文件。
3. **编辑基础属性**：
   - 选择组件，在 Inspector 面板中编辑属性
   - 支持编辑 label、value、unit、status 等基础属性
   - 支持编辑 actionName/actionId 等操作属性
4. **保存为新工程**：
   - 选择保存工程，指定新的文件路径
   - 验证保存后的工程结构是否完整

## 4. 如何在 Runtime 加载
1. 启动 Runtime。
2. 使用 `--project <工程路径>` 传入样例文件或保存后的新工程。
3. 验证页面是否可见、字段是否按 `tags` 驱动更新。
4. 验证编辑后的属性能正确显示。

## 5. 场景样例可编辑闭环验证
- 验证脚本：`tools/validation/regression/Invoke-V1ScenarioEditLoop.ps1`
- 该脚本会打开场景样例、编辑属性、保存为新工程、并使用 Runtime 加载验证

## 6. 如何理解 tags / binding / action
- `tags`：运行态点位数据来源。
- `bindingModels`：定义组件字段如何从 `tags` 取值（含 `sourcePath`）。
- `actionModels`：定义页面交互或信号触发时的动作（如 `switchPage`、`writeTag`）。

## 7. 回归入口
- 批量样例验证脚本：`tools/validation/regression/Invoke-V1SampleProjects.ps1`
- 该脚本会遍历主样例与 5 个场景样例并执行 Runtime 加载验证。

## 8. package 内样例路径
1. `README_CN.md`：发布包快速开始入口。
2. `examples/projects/v1/huayan-v1-baseline.huayan.json`：V1 主样例。
3. `examples/projects/v1/scenarios/*.huayan.json`：5 个场景样例。
4. `docs/user/sample-projects-v1.md`：本说明文件。

## 9. 本轮场景增强
1. `conveyor-line-monitoring.huayan.json`：补强主线状态、告警确认动作与摘要联动。
2. `pump-station-monitoring.huayan.json`：补强压力/流量字段绑定与确认写标动作。
3. `power-environment-monitoring.huayan.json`：补强配电环境标签、告警与动作链。
