# 华颜 V1 样例工程说明

> Status: archived
> Language: CN
> Archived reason: V1-era sample project docs; superseded by 07-release/ user docs (Issue #612)
> Last updated: 2026-05-27

## 1. 主样例
- 路径：`examples/projects/v1/huayan-v1-baseline.hy`
- 作用：作为 V1 主样例，覆盖三张核心 P0 页面。
- 关注点：
  - 页面角色划分（总览 / 视频联合监控 / 详情处置）。
  - `tags / bindingModels / actionModels` 的最小闭环。
  - RuntimeDataBridge 驱动的基础数据展示链。

## 2. 场景样例（5 个）

### 2.1 输送线监控
- 路径：`examples/projects/v1/scenarios/conveyor-line-monitoring.hy`
- 使用资源：`dev_conveyor.svg`、`dev_crusher.svg`、`dev_silo.svg`、`ic_alarm.svg`
- 适合观察：输送线主链路设备状态、破碎入口工况、告警联动响应

### 2.2 泵站监控
- 路径：`examples/projects/v1/scenarios/pump-station-monitoring.hy`
- 使用资源：`dev_pump.svg`、`dev_motor.svg`、`dev_valve.svg`、`ic_alarm.svg`
- 适合观察：泵站压力与流量指标、设备运行状态、告警确认流程

### 2.3 料仓储存监控
- 路径：`examples/projects/v1/scenarios/silo-storage-monitoring.hy`
- 使用资源：`dev_silo.svg`、`dev_conveyor.svg`、`ic_status_normal.svg`
- 适合观察：料仓储位状态、温度与料位指标、给料状态展示

### 2.4 视频联合监控
- 路径：`examples/projects/v1/scenarios/video-joint-monitoring.hy`
- 使用资源：`dev_camera.svg`、`ic_alarm.svg`、`ic_status_normal.svg`、`ph_video.svg`
- 适合观察：视频墙布局、视频信号占位、告警核验联动

### 2.5 配电与环境监控
- 路径：`examples/projects/v1/scenarios/power-environment-monitoring.hy`
- 使用资源：`dev_fan.svg`、`dev_gauge.svg`、`dev_sensor.svg`、`ic_alarm.svg`
- 适合观察：配电参数监控、环境温湿度指标、设备告警联动

每个场景样例至少包含：
- 项目名与页面角色。
- `tags`、`items`、`bindingModels`、`actionModels`。
- 至少 5 个组件实例、3 条绑定、1 条动作。
- 所有组件使用 `shared/resources/` 下的正式资源。

## 3. 用 Designer 打开并编辑
1. 启动 Designer。
2. 打开任一 `.hy` 样例工程（旧 `.huayan.json` 格式仍兼容）。
3. 选中组件，在 Inspector 编辑基础属性。
4. 保存为新工程文件。

## 4. 用 Runtime 加载
1. 启动 Runtime。
2. 使用 `--project <工程路径>` 加载样例或保存后的新工程。
3. 验证页面可见、字段可更新、动作可触发。

## 5. 场景编辑闭环验证
- 脚本：`tools/validation/regression/Invoke-V1ScenarioEditLoop.ps1`
- 用途：执行"打开场景 -> 编辑/保存 -> Runtime 加载"的闭环验证。

## 6. 样例批量验证
- 脚本：`tools/validation/regression/Invoke-V1SampleProjects.ps1`
- 用途：批量验证所有样例工程的加载能力。

## 7. 样例关系说明
1. 主样例用于整体流程与页面角色验证。
2. 场景样例用于组件组合方式与数据绑定方式验证。
3. 回归脚本会批量检查主样例与 5 个场景样例加载能力。
