# 华颜 V1 场景样例目录

当前目录包含 V1.0.0.0 的工业场景参考工程：

1. `conveyor-line-monitoring.huayan.json`：输送线/转载/破碎联动监控
2. `pump-station-monitoring.huayan.json`：泵站压力流量监控
3. `silo-storage-monitoring.huayan.json`：料仓储存与出料监控
4. `video-joint-monitoring.huayan.json`：视频联合监控与告警核验
5. `power-environment-monitoring.huayan.json`：配电与环境状态监控

约束：

- 本目录仅放 V1 正式场景样例，不放 experimental 内容。
- 所有样例需包含 `tags/items/bindingModels/actionModels`。
- 运行验证统一通过 `tools/validation/regression/Invoke-V1SampleProjects.ps1` 执行。
