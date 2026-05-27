# 华颜 V1 第一小时体验教程

> Status: archived
> Language: CN
> Archived reason: V1-era user tutorial; superseded by 07-release/ user docs (Issue #612)
> Last updated: 2026-05-27

本教程用于在 1 小时内完成一次最小可用闭环：  
解压发布包 -> 启动 Designer/Runtime -> 打开样例 -> 修改属性 -> 保存工程 -> Runtime 复验。

## 0. 准备
1. 确认已解压发布包（ZIP）。
2. 在发布包根目录确认以下路径存在：
- `bin/SCADADesigner.exe`
- `bin/SCADARuntime.exe`
- `examples/projects/v1/huayan-v1-baseline.hy`
- `examples/projects/v1/scenarios/`

## 1. 启动 Designer
1. 运行 `bin/SCADADesigner.exe`。
2. 打开工程：`examples/projects/v1/huayan-v1-baseline.hy`。
3. 确认左侧 Library 与右侧 Inspector 正常显示。

## 2. 打开场景样例
1. 在 Designer 中打开场景样例（建议先选其一）：
- `examples/projects/v1/scenarios/pump-station-monitoring.hy`
- `examples/projects/v1/scenarios/conveyor-line-monitoring.hy`
2. 观察页面中的 `IndustrialMetricCard`、`IndustrialStatusCard`、`IndustrialActionEntry`、`IndustrialLabeledValue`。

## 3. 选择组件并修改属性
1. 选中一个 `IndustrialMetricCard`。
2. 在 Inspector 中修改以下任一属性：
- `title`
- `value`
- `unit`
- `status`
- `trend`
3. 再选中一个 `IndustrialActionEntry`，修改：
- `label`
- `actionId`
- `actionName`
- `statusText`

## 4. 保存为新工程
1. 使用"另存为"保存到新路径，例如：
- `examples/projects/v1/scenarios/pump-station-monitoring-edited.hy`
2. 确认保存后的工程包含：
- `pages`
- `items`
- `tags`
- `bindingModels`
- `actionModels`

## 5. 启动 Runtime 并加载新工程
1. 运行命令：

```powershell
bin/SCADARuntime.exe --project examples/projects/v1/scenarios/pump-station-monitoring-edited.hy
```

2. 确认 Runtime 界面可见，并验证：
- 页面可正常加载；
- 至少一组绑定字段随 tag 值显示；
- 至少一条动作可触发（如告警确认写入）。

## 6. 理解数据关系（最小认知）
1. `tags`：运行态数据源。
2. `bindingModels`：把 tag 值映射到组件字段。
3. `actionModels`：定义交互触发后的动作（如 `writeTag`、`switchPage`）。

## 7. 常见问题
1. Runtime 无法加载工程：先检查工程路径是否正确。
2. 属性改动未生效：确认是否完成保存并使用保存后的文件加载。
3. 动作未触发：确认 `actionId/actionName` 与样例中的动作定义一致。
