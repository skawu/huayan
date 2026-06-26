# Huayan 视觉基准图

本目录保存 Huayan / 华颜产品的视觉基准图，用于 Designer（设计器）与 Huayan 运行界面的人工对照审核。

## 目录治理规则

1. 本目录只允许维护已评审通过的固定模块目录。
2. 不允许通过日期目录、版本目录、临时目录区分原型版本。
3. 版本、批次、日期应体现在图片文件名、manifest、commit 记录或设计说明中。
4. 额外新增一级或二级目录必须先评审。
5. `runtime/` 是仓库目录与技术域名，最终界面文案只体现 `Huayan` 或 `华颜`，不出现 `Runtime`、`运行时`、`运行端`、`SCADA`。

## 目录结构

```text
visual-baseline/
├── README.md
├── designer/
│   ├── README.md
│   ├── overview/
│   ├── page-editor/
│   ├── binding-action/
│   ├── device-model/
│   ├── point-import/
│   ├── dataflow-eventflow/
│   ├── publish-deploy/
│   ├── project-tree/
│   ├── property-inspector/
│   ├── device-library/
│   ├── template-market/
│   ├── validation-diagnostics/
│   ├── version-compare/
│   ├── permission-role/
│   └── ai-assistant/
└── runtime/
    ├── README.md
    ├── overview/
    ├── alarm-center/
    ├── device-detail/
    ├── trend-analysis/
    ├── video-linkage/
    ├── operation-log/
    ├── system-health/
    ├── event-timeline/
    ├── report-export/
    ├── multi-screen/
    ├── maintenance/
    ├── mobile-view/
    └── emergency-command/
```

## Designer 原型模块

| 模块 | 优先级 | 界面名称 | 说明 |
|------|--------|----------|------|
| overview | P0 | 华颜设计器 · 工程总览 | 主框架、菜单工具栏、工程树、组件库、画布、属性面板、底部输出区 |
| page-editor | P0 | 华颜设计器 · 页面编辑器 | 页面画布、组件拖拽、图层、对齐、吸附、缩放、页面预览 |
| binding-action | P0 | 华颜设计器 · 绑定与动作编辑器 | 组件与 Tag 绑定、动作配置、权限确认、联锁条件、执行反馈 |
| device-model | P0 | 华颜设计器 · 设备模型编辑器 | 设备对象、属性、状态点、动作、报警、趋势、联锁关系 |
| point-import | P0 | 华颜设计器 · 点表导入与字段映射 | Excel/CSV 点表导入、字段映射、Tag 生成、错误校验 |
| dataflow-eventflow | P1 | 华颜设计器 · 数据流与事件流工作台 | 数据源、服务、Tag、报警、趋势、动作与页面组件之间的关系 |
| publish-deploy | P1 | 华颜设计器 · 发布与部署 | 配置校验、部署 Profile、发布包、目标节点、发布日志 |
| project-tree | P1 | 华颜设计器 · 工程资源树 | 工程、页面、设备、Tag、报警、趋势、动作、模板、部署配置组织方式 |
| property-inspector | P1 | 华颜设计器 · 属性检查器 | 组件属性、数据绑定、事件、权限、样式、可见性、状态映射 |
| device-library | P1 | 华颜设计器 · 设备与组件库 | 行业组件、设备模板、符号资产、页面模板、可复用套件 |
| template-market | P2 | 华颜设计器 · 模板库 | 行业模板、页面模板、组件套件管理 |
| validation-diagnostics | P2 | 华颜设计器 · 工程校验与诊断 | 校验错误、依赖缺失、绑定异常、发布阻断 |
| version-compare | P2 | 华颜设计器 · 版本对比 | 工程版本、部署版本、配置差异 |
| permission-role | P2 | 华颜设计器 · 权限与角色配置 | 用户、角色、动作权限、页面权限 |
| ai-assistant | P2 | 华颜设计器 · AI 辅助设计 | AI 生成草稿、绑定建议、报警建议、页面布局建议 |

## Huayan 运行界面原型模块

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

## 使用规则

- 视觉基准图仅用于人工对照审核，不允许作为整页背景贴图。
- 产品界面必须由 QML 组件构建，不得直接贴基准图。
- 每个模块目录下使用图片文件、README 或 manifest 记录原型说明。
- 图片版本通过文件名区分，例如 `huayan-overview-20260626.png`，不得新增日期目录。
- 视觉修复 Issue 和 PR 必须引用对应基准图路径。
