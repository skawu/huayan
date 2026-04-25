# 华颜 V1 样例工程说明

## 1. 主样例
- 路径：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- 作用：作为 V1 主样例，覆盖三张核心 P0 页面。
- 关注点：
- 页面角色划分（总览 / 视频联合监控 / 详情处置）。
- `tags / bindingModels / actionModels` 的最小闭环。
- RuntimeDataBridge 驱动的基础数据展示链。

## 2. 场景样例（5 个）
1. `examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json`
2. `examples/projects/v1/scenarios/pump-station-monitoring.huayan.json`
3. `examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json`
4. `examples/projects/v1/scenarios/video-joint-monitoring.huayan.json`
5. `examples/projects/v1/scenarios/power-environment-monitoring.huayan.json`

每个场景样例至少包含：
- 项目名与页面角色。
- `tags`、`items`、`bindingModels`、`actionModels`。
- 至少 5 个组件实例、3 条绑定、1 条动作。

## 3. 用 Designer 打开并编辑
1. 启动 Designer。
2. 打开任一 `.huayan.json` 样例工程。
3. 选中组件，在 Inspector 编辑基础属性。
4. 保存为新工程文件。

## 4. 用 Runtime 加载
1. 启动 Runtime。
2. 使用 `--project <工程路径>` 加载样例或保存后的新工程。
3. 验证页面可见、字段可更新、动作可触发。

## 5. 场景编辑闭环验证
- 脚本：`tools/validation/regression/Invoke-V1ScenarioEditLoop.ps1`
- 用途：执行“打开场景 -> 编辑/保存 -> Runtime 加载”的闭环验证。

## 6. 样例关系说明
1. 主样例用于整体流程与页面角色验证。
2. 场景样例用于组件组合方式与数据绑定方式验证。
3. 回归脚本会批量检查主样例与 5 个场景样例加载能力。
