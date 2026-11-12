{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "scenario-dm-01",
    "name": "离散制造产线监控",
    "entryPageId": "page-production-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "theme": { "designerTarget": "SCADARuntime", "designerThemeIndex": 0 },
    "tags": [
      { "name": "line_1_status", "dataType": "string", "value": "运行" },
      { "name": "line_2_status", "dataType": "string", "value": "运行" },
      { "name": "cnc_1_status", "dataType": "string", "value": "加工中" },
      { "name": "cnc_1_spindle_load", "dataType": "double", "value": 72.0 },
      { "name": "cnc_2_status", "dataType": "string", "value": "待机" },
      { "name": "cnc_3_status", "dataType": "string", "value": "加工中" },
      { "name": "assembly_1_cycle_time", "dataType": "double", "value": 45.0 },
      { "name": "throughput_rate", "dataType": "double", "value": 28.5 },
      { "name": "shift_output", "dataType": "int", "value": 320 },
      { "name": "defect_rate", "dataType": "double", "value": 1.2 },
      { "name": "oee", "dataType": "double", "value": 78.5 },
      { "name": "planned_orders", "dataType": "int", "value": 5 },
      { "name": "completed_orders", "dataType": "int", "value": 3 },
      { "name": "remaining_orders", "dataType": "int", "value": 2 },
      { "name": "mfg_alarm_rows", "dataType": "array", "value": [] },
      { "name": "mfg_summary_items", "dataType": "array", "value": [] }
    ],
    "pages": [
      {
        "id": "page-production-overview",
        "title": "产线总览",
        "templateType": "overview",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1520" },
        "items": [
          {
            "id": "item-header-section",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "DM-01 离散制造产线监控系统",
              "subtitle": "CNC 加工 · 装配 · 检测 · 物流",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-header-line1", "sourceType": "tag", "sourceRef": "line_1_status", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-oee-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "OEE 综合效率",
              "unit": "%",
              "thresholdHigh": 100.0,
              "thresholdLow": 60.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-oee", "sourceType": "tag", "sourceRef": "oee", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-throughput-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "产出率",
              "unit": "件/h",
              "thresholdHigh": 50.0,
              "thresholdLow": 10.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-throughput", "sourceType": "tag", "sourceRef": "throughput_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-defect-card",
            "type": "IndustrialMetricCard",
            "x": 500, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "缺陷率",
              "unit": "%",
              "thresholdHigh": 3.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-defect", "sourceType": "tag", "sourceRef": "defect_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-cycle-card",
            "type": "IndustrialMetricCard",
            "x": 740, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "装配节拍",
              "unit": "s",
              "thresholdHigh": 54.0,
              "thresholdLow": 20.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-cycle", "sourceType": "tag", "sourceRef": "assembly_1_cycle_time", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-shift-output-card",
            "type": "IndustrialMetricCard",
            "x": 980, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "本班产量",
              "unit": "件",
              "thresholdHigh": 500,
              "thresholdLow": 50,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-shift-output", "sourceType": "tag", "sourceRef": "shift_output", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "int" } }
            ]
          },
          {
            "id": "item-orders-planned-card",
            "type": "IndustrialMetricCard",
            "x": 1220, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "计划工单",
              "unit": "",
              "thresholdHigh": 10,
              "thresholdLow": 0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-orders-planned", "sourceType": "tag", "sourceRef": "planned_orders", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "int" } }
            ]
          },
          {
            "id": "item-orders-completed-card",
            "type": "IndustrialMetricCard",
            "x": 1460, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "已完成工单",
              "unit": "",
              "thresholdHigh": 10,
              "thresholdLow": 0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-orders-completed", "sourceType": "tag", "sourceRef": "completed_orders", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "int" } }
            ]
          },
          {
            "id": "item-spindle-load-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 260, "width": 220, "height": 140,
            "properties": {
              "label": "CNC-01 主轴负载",
              "unit": "%",
              "thresholdHigh": 100.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-spindle", "sourceType": "tag", "sourceRef": "cnc_1_spindle_load", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-line-1-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 420, "width": 250, "height": 100,
            "properties": {
              "label": "产线 L-01",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-line-1", "sourceType": "tag", "sourceRef": "line_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-line-2-status",
            "type": "IndustrialStatusCard",
            "x": 290, "y": 420, "width": 250, "height": 100,
            "properties": {
              "label": "产线 L-02",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-line-2", "sourceType": "tag", "sourceRef": "line_2_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-cnc-1-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 540, "width": 250, "height": 100,
            "properties": {
              "label": "CNC-01 加工中心",
              "statusNormal": "加工中",
              "statusAbnormal": "待机"
            },
            "bindingModels": [
              { "id": "bind-cnc-1", "sourceType": "tag", "sourceRef": "cnc_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-cnc-2-status",
            "type": "IndustrialStatusCard",
            "x": 290, "y": 540, "width": 250, "height": 100,
            "properties": {
              "label": "CNC-02 加工中心",
              "statusNormal": "加工中",
              "statusAbnormal": "待机"
            },
            "bindingModels": [
              { "id": "bind-cnc-2", "sourceType": "tag", "sourceRef": "cnc_2_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-cnc-3-status",
            "type": "IndustrialStatusCard",
            "x": 560, "y": 540, "width": 250, "height": 100,
            "properties": {
              "label": "CNC-03 加工中心",
              "statusNormal": "加工中",
              "statusAbnormal": "待机"
            },
            "bindingModels": [
              { "id": "bind-cnc-3", "sourceType": "tag", "sourceRef": "cnc_3_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 850, "y": 420, "width": 1050, "height": 320,
            "properties": {
              "title": "产线报警列表",
              "maxRows": 12,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-mfg-alarm", "sourceType": "tag", "sourceRef": "mfg_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 20, "y": 660, "width": 800, "height": 200,
            "properties": {
              "title": "产线运行摘要"
            },
            "bindingModels": [
              { "id": "bind-mfg-summary", "sourceType": "tag", "sourceRef": "mfg_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-oee-trend",
            "type": "HyIndustrialTrendPanel",
            "x": 850, "y": 760, "width": 500, "height": 280,
            "properties": {
              "title": "OEE 趋势",
              "yAxisLabel": "%",
              "timeRange": 28800,
              "lineColor": "#4a9eff"
            },
            "bindingModels": [
              { "id": "bind-oee-trend", "sourceType": "tag", "sourceRef": "oee", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-defect-trend",
            "type": "HyIndustrialTrendPanel",
            "x": 1380, "y": 760, "width": 500, "height": 280,
            "properties": {
              "title": "缺陷率趋势",
              "yAxisLabel": "%",
              "timeRange": 28800,
              "lineColor": "#ff6b4a"
            },
            "bindingModels": [
              { "id": "bind-defect-trend", "sourceType": "tag", "sourceRef": "defect_rate", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          }
        ]
      },
      {
        "id": "page-quality-detail",
        "title": "质量详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1520" },
        "items": [
          {
            "id": "item-quality-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "质量详情 · 缺陷率与过程能力监控",
              "subtitle": "各工位缺陷统计 · 过程能力分析",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-quality-header", "sourceType": "tag", "sourceRef": "defect_rate", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-oee",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "OEE 综合效率",
              "unit": "%",
              "thresholdHigh": 100.0,
              "thresholdLow": 60.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-oee", "sourceType": "tag", "sourceRef": "oee", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-defect",
            "type": "IndustrialMetricCard",
            "x": 320, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "缺陷率",
              "unit": "%",
              "thresholdHigh": 3.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-quality-defect", "sourceType": "tag", "sourceRef": "defect_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-throughput",
            "type": "IndustrialMetricCard",
            "x": 620, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "产出率",
              "unit": "件/h",
              "thresholdHigh": 50.0,
              "thresholdLow": 10.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-throughput", "sourceType": "tag", "sourceRef": "throughput_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-cycle",
            "type": "IndustrialMetricCard",
            "x": 920, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "装配节拍",
              "unit": "s",
              "thresholdHigh": 54.0,
              "thresholdLow": 20.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-cycle", "sourceType": "tag", "sourceRef": "assembly_1_cycle_time", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-alarm",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 280, "width": 900, "height": 400,
            "properties": {
              "title": "质量报警记录",
              "maxRows": 15,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-quality-alarm", "sourceType": "tag", "sourceRef": "mfg_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-quality-summary",
            "type": "IndustrialSummaryStrip",
            "x": 940, "y": 280, "width": 960, "height": 400,
            "properties": {
              "title": "质量参数综合摘要"
            },
            "bindingModels": [
              { "id": "bind-quality-summary", "sourceType": "tag", "sourceRef": "mfg_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-quality-spindle",
            "type": "IndustrialLabeledValue",
            "x": 20, "y": 700, "width": 250, "height": 60,
            "properties": {
              "label": "CNC-01 主轴负载",
              "unit": "%",
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-spindle", "sourceType": "tag", "sourceRef": "cnc_1_spindle_load", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-orders",
            "type": "IndustrialLabeledValue",
            "x": 290, "y": 700, "width": 250, "height": 60,
            "properties": {
              "label": "剩余工单",
              "unit": "",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-quality-remaining", "sourceType": "tag", "sourceRef": "remaining_orders", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "int" } }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {
    "industry": "discrete-manufacturing",
    "scenario": "production-line",
    "description": "DM-01 离散制造产线实时监控，含 CNC 加工状态、OEE、缺陷率、节拍、工单进度等关键指标",
    "author": "Huayan AI Generator",
    "createdAt": "2026-05-30T12:00:00Z"
  }
}
