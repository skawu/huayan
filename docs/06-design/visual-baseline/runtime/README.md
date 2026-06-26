# Runtime 视觉基准图

`runtime/` 是仓库目录与技术域名。本目录保存 Huayan / 华颜运行界面的视觉基准图，用于人工对照审核，不得作为整页背景贴图。

> 最终运行界面文案只体现 `Huayan` 或 `华颜`，不出现 `Runtime`、`运行时`、`运行端`、`SCADA`。

## 模块清单

| 模块 | 优先级 | 界面名称 | 说明 |
|------|--------|----------|------|
| overview | P0 | Huayan · 运行总览 | 现场主态势、关键指标、设备状态、实时报警、快捷入口 |
| alarm-center | P0 | Huayan · 报警中心 | 报警列表、报警详情、确认、处置、事件链、责任记录 |
| device-detail | P0 | Huayan · 设备详情 | 设备状态、实时指标、联锁条件、动作入口、诊断记录 |
| trend-analysis | P0 | Huayan · 趋势分析 | 趋势曲线、历史数据、事件标记、时间范围、变量对比 |
| video-linkage | P1 | Huayan · 视频联动 | 视频墙、摄像机状态、报警联动、录像回放、画面切换 |
| operation-log | P1 | Huayan · 操作记录 | 操作人、操作时间、动作内容、确认过程、执行结果 |
| system-health | P1 | Huayan · 系统状态 | 服务状态、数据源连接、网络质量、资源占用、存储状态 |
| event-timeline | P1 | Huayan · 事件时间线 | 报警、操作、趋势、视频、设备状态变化的统一时间轴 |
| report-export | P2 | Huayan · 报表导出 | 报警、趋势、操作、设备记录导出 |
| multi-screen | P2 | Huayan · 多屏展示 | 调度大屏、多终端、多视图同步 |
| maintenance | P2 | Huayan · 点检维保 | 点检任务、维保记录、故障处理 |
| mobile-view | P2 | Huayan · 移动端视图 | 平板、手机端简化界面 |
| emergency-command | P2 | Huayan · 应急联动 | 报警升级、应急广播、联动处置 |

## 命名规则

- 目录名可以继续使用 `runtime` 作为技术域名。
- 运行界面的页面标题、导航栏、品牌区和系统名称只写 `Huayan` 或 `华颜`。
- 不得出现 `SCADA` 字样。
- 图片版本通过文件名、manifest 或 commit 记录体现，不得新增日期目录。

## 使用规则

- 仅用于视觉对照，不贴入产品界面。
- 每个模块目录下可放置基准图片、README、manifest 或审核说明。
- 视觉修复 Issue 和 PR 必须引用对应模块目录路径。
