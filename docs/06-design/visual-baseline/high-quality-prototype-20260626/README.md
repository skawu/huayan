# Huayan / 华颜高质量原型图归档（2026-06-26）

本目录用于归档当前确认效果较好的 Huayan / 华颜 Designer（设计器）与 Huayan 运行界面高质量原型图。

> 说明：当前 ChatGPT GitHub 写入工具只能创建/更新 UTF-8 文本文件，不能直接上传 PNG/ZIP 二进制文件。因此本次先在仓库中建立正式归档目录、页面清单和保存规则；高清图片 ZIP 已在本轮对话中生成供下载保存，后续可由人工或具备二进制上传能力的工具补充到本目录。

## 命名与文案硬规则

1. 产品英文名统一使用 `Huayan`。
2. 产品中文名统一使用 `华颜`。
3. 设计端可以写作 `Designer`、`设计器`、`Huayan Designer` 或 `华颜设计器`。
4. 运行端界面品牌区、页面标题、导航栏、系统名称统一只体现 `Huayan` 或 `华颜`。
5. 运行端不再写作 `Runtime`、`运行时`、`运行端`，这些词仅可在内部技术说明、代码命名或架构说明中使用，不进入最终界面文案。
6. 原型图、设计文档、页面标题、导航栏、品牌区均不得出现 `SCADA` 字样。
7. 若 AI 生成图片中出现 `SCADA`、`Runtime`、`运行时`、`运行端` 等不符合界面命名规则的字样，该图片只能作为临时视觉草稿，不得作为正式归档版本或开发基线。

## 页面清单

1. `01-designer-workbench-longwall-overview.png`  
   Designer / 设计器工程设计界面：工程资源、组件库、画布、页面缩略图、属性面板。

2. `02-designer-dataflow-eventflow-workbench.png`  
   Designer / 设计器数据流与事件流工作台：DataFlow、EventFlow、TagService、AlarmService、TrendService、映射属性与校验结果。

3. `03-designer-commissioning-deployment.png`  
   Designer / 设计器在线调试与部署配置：运行拓扑、服务状态、部署配置、发布日志。

4. `04-runtime-longwall-overview.png`  
   Huayan / 华颜综采工作面总览：主监控画面、关键指标、实时报警、视频监控、设备状态与快捷操作。

5. `05-runtime-alarm-center.png`  
   Huayan / 华颜报警中心：报警总览、报警列表、报警详情、处理流程、报警事件链。

6. `06-runtime-trend-analysis.png`  
   Huayan / 华颜趋势分析：多变量趋势曲线、延迟回放、事件列表、操作备注、报告导出。

7. `07-runtime-equipment-diagnosis.png`  
   Huayan / 华颜设备诊断：主供液泵设备详情、实时指标、联锁状态、操作控制、维保记录、故障树。

8. `08-runtime-video-linkage-status.png`  
   Huayan / 华颜视频联动与系统状态：视频墙、摄像机分组、系统状态、资源性能、关键告警与存储状态。

## 建议仓库存放结构

```text
docs/06-design/visual-baseline/high-quality-prototype-20260626/
├── README.md
├── manifest.json
├── 01-designer-workbench-longwall-overview.png
├── 02-designer-dataflow-eventflow-workbench.png
├── 03-designer-commissioning-deployment.png
├── 04-runtime-longwall-overview.png
├── 05-runtime-alarm-center.png
├── 06-runtime-trend-analysis.png
├── 07-runtime-equipment-diagnosis.png
└── 08-runtime-video-linkage-status.png
```

## 设计定位

这组图片作为 Huayan / 华颜后续视觉设计和产品原型的阶段性基线，覆盖：

- Designer / 设计器：工程设计、数据流/事件流建模、在线调试与部署。
- Huayan / 华颜运行界面：综采工作面总览、报警中心、趋势分析、设备诊断、视频联动与系统状态。

## 后续拆解方向

Designer / 设计器组件：

- `HyDesignerShell`
- `HyProjectTree`
- `HyComponentPalette`
- `HyPageCanvas`
- `HyPropertyInspector`
- `HyDataFlowWorkbench`
- `HyEventFlowWorkbench`
- `HyCommissioningPanel`
- `HyDeploymentPanel`

Huayan 运行界面组件：

- `HyRuntimeShell`
- `HyLongwallOverview`
- `HyAlarmCenter`
- `HyTrendAnalysis`
- `HyEquipmentDiagnosis`
- `HyVideoWall`
- `HySystemHealthPanel`
- `HyActionConfirmPanel`

> 注：组件代码层可以继续使用 `Runtime` 作为技术域名，例如 `HyRuntimeShell`；但最终界面文案不显示 `Runtime`。

## 使用规则

1. 本目录图片用于产品原型与视觉基线参考，不直接作为最终 UI 代码。
2. 后续开发应将图片拆解为 QML 组件、SVG 工业资产、主题令牌和页面布局规格。
3. 若后续生成新版本，应新建日期目录，不覆盖本目录。
4. 正式原型图必须满足命名与文案硬规则，尤其不得出现 `SCADA`、`Runtime`、`运行时`、`运行端` 等不符合最终界面命名的字样。
