{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "scenario-ch-01",
    "name": "反应釜监控",
    "entryPageId": "page-reactor-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "theme": { "designerTarget": "SCADARuntime", "designerThemeIndex": 0 },
    "tags": [
      { "name": "reactor_temp", "dataType": "double", "value": 85.3 },
      { "name": "reactor_pressure", "dataType": "double", "value": 0.45 },
      { "name": "reactor_level", "dataType": "double", "value": 62.5 },
      { "name": "stirrer_speed", "dataType": "double", "value": 180.0 },
      { "name": "stirrer_current", "dataType": "double", "value": 35.2 },
      { "name": "jacket_inlet_temp", "dataType": "double", "value": 210.0 },
      { "name": "jacket_outlet_temp", "dataType": "double", "value": 218.0 },
      { "name": "ph_value", "dataType": "double", "value": 6.82 },
      { "name": "feed_rate_A", "dataType": "double", "value": 3200.0 },
      { "name": "feed_rate_B", "dataType": "double", "value": 1500.0 },
      { "name": "coolant_flow", "dataType": "double", "value": 85.0 },
      { "name": "condenser_temp", "dataType": "double", "value": 75.0 },
      { "name": "batch_name", "dataType": "string", "value": "B2026-0501" },
      { "name": "batch_step", "dataType": "string", "value": "升温" },
      { "name": "batch_progress", "dataType": "double", "value": 60.0 },
      { "name": "batch_status", "dataType": "string", "value": "运行中" },
      { "name": "sif_01_status", "dataType": "string", "value": "正常" },
      { "name": "sif_02_status", "dataType": "string", "value": "正常" },
      { "name": "alarm_rows", "dataType": "array", "value": [] },
      { "name": "summary_items", "dataType": "array", "value": [] }
    ],
    "pages": [
      {
        "id": "page-reactor-overview",
        "title": "反应釜总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1a2e" },
        "items": [
          {
            "id": "item-header-section",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "CH-01 反应釜监控系统",
              "subtitle": "Batch B2026-0501 · 升温阶段 · 进度 60%",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-header-batch", "sourceType": "tag", "sourceRef": "batch_name", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "未启动", "valueType": "string" } },
              { "id": "bind-header-step", "sourceType": "tag", "sourceRef": "batch_step", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "等待中", "valueType": "string" } },
              { "id": "bind-header-progress", "sourceType": "tag", "sourceRef": "batch_progress", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "0", "valueType": "double" } },
              { "id": "bind-header-status", "sourceType": "tag", "sourceRef": "batch_status", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-temp-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 220, "height": 130,
            "properties": {
              "label": "反应温度",
              "unit": "℃",
              "thresholdHigh": 95.0,
              "thresholdLow": 50.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-temp", "sourceType": "tag", "sourceRef": "reactor_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 100, "width": 220, "height": 130,
            "properties": {
              "label": "釜内压力",
              "unit": "MPa",
              "thresholdHigh": 0.8,
              "thresholdLow": 0.05,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-pressure", "sourceType": "tag", "sourceRef": "reactor_pressure", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-level-card",
            "type": "IndustrialMetricCard",
            "x": 500, "y": 100, "width": 220, "height": 130,
            "properties": {
              "label": "液位",
              "unit": "%",
              "thresholdHigh": 90.0,
              "thresholdLow": 20.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-level", "sourceType": "tag", "sourceRef": "reactor_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-ph-card",
            "type": "IndustrialMetricCard",
            "x": 740, "y": 100, "width": 220, "height": 130,
            "properties": {
              "label": "pH 值",
              "unit": "",
              "thresholdHigh": 8.5,
              "thresholdLow": 5.5,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-ph", "sourceType": "tag", "sourceRef": "ph_value", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "7.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-sif-01-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 250, "width": 280, "height": 100,
            "properties": {
              "label": "SIF-01 紧急切断阀",
              "statusNormal": "正常",
              "statusAbnormal": "故障"
            },
            "bindingModels": [
              { "id": "bind-sif01", "sourceType": "tag", "sourceRef": "sif_01_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-sif-02-status",
            "type": "IndustrialStatusCard",
            "x": 320, "y": 250, "width": 280, "height": 100,
            "properties": {
              "label": "SIF-02 安全阀",
              "statusNormal": "正常",
              "statusAbnormal": "故障"
            },
            "bindingModels": [
              { "id": "bind-sif02", "sourceType": "tag", "sourceRef": "sif_02_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-reactor-status",
            "type": "IndustrialStatusCard",
            "x": 620, "y": 250, "width": 280, "height": 100,
            "properties": {
              "label": "反应釜状态",
              "statusNormal": "运行中",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-reactor-status", "sourceType": "tag", "sourceRef": "batch_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-stirrer-label",
            "type": "IndustrialLabeledValue",
            "x": 20, "y": 370, "width": 200, "height": 60,
            "properties": {
              "label": "搅拌转速",
              "unit": "rpm",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-stirrer-speed", "sourceType": "tag", "sourceRef": "stirrer_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-stirrer-current-label",
            "type": "IndustrialLabeledValue",
            "x": 240, "y": 370, "width": 200, "height": 60,
            "properties": {
              "label": "搅拌电机电流",
              "unit": "A",
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-stirrer-current", "sourceType": "tag", "sourceRef": "stirrer_current", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-jacket-inlet-label",
            "type": "IndustrialLabeledValue",
            "x": 460, "y": 370, "width": 200, "height": 60,
            "properties": {
              "label": "夹套进口温度",
              "unit": "℃",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-jacket-inlet", "sourceType": "tag", "sourceRef": "jacket_inlet_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-jacket-outlet-label",
            "type": "IndustrialLabeledValue",
            "x": 680, "y": 370, "width": 200, "height": 60,
            "properties": {
              "label": "夹套出口温度",
              "unit": "℃",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-jacket-outlet", "sourceType": "tag", "sourceRef": "jacket_outlet_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-feed-a-label",
            "type": "IndustrialLabeledValue",
            "x": 20, "y": 450, "width": 200, "height": 60,
            "properties": {
              "label": "进料 A 流量",
              "unit": "L/h",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-feed-a", "sourceType": "tag", "sourceRef": "feed_rate_A", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-feed-b-label",
            "type": "IndustrialLabeledValue",
            "x": 240, "y": 450, "width": 200, "height": 60,
            "properties": {
              "label": "进料 B 流量",
              "unit": "L/h",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-feed-b", "sourceType": "tag", "sourceRef": "feed_rate_B", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-coolant-label",
            "type": "IndustrialLabeledValue",
            "x": 460, "y": 450, "width": 200, "height": 60,
            "properties": {
              "label": "冷却水流量",
              "unit": "m³/h",
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-coolant", "sourceType": "tag", "sourceRef": "coolant_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-condenser-label",
            "type": "IndustrialLabeledValue",
            "x": 680, "y": 450, "width": 200, "height": 60,
            "properties": {
              "label": "冷凝器温度",
              "unit": "℃",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-condenser", "sourceType": "tag", "sourceRef": "condenser_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-trend-temp",
            "type": "HyIndustrialTrendPanel",
            "x": 20, "y": 530, "width": 580, "height": 260,
            "properties": {
              "title": "反应温度趋势",
              "yAxisLabel": "℃",
              "timeRange": 3600,
              "lineColor": "#ff6b4a"
            },
            "bindingModels": [
              { "id": "bind-trend-temp", "sourceType": "tag", "sourceRef": "reactor_temp", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-trend-pressure",
            "type": "HyIndustrialTrendPanel",
            "x": 620, "y": 530, "width": 580, "height": 260,
            "properties": {
              "title": "釜内压力趋势",
              "yAxisLabel": "MPa",
              "timeRange": 3600,
              "lineColor": "#4a9eff"
            },
            "bindingModels": [
              { "id": "bind-trend-pressure", "sourceType": "tag", "sourceRef": "reactor_pressure", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 1220, "y": 100, "width": 680, "height": 380,
            "properties": {
              "title": "报警列表",
              "maxRows": 12,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-alarm-rows", "sourceType": "tag", "sourceRef": "alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 1220, "y": 500, "width": 680, "height": 290,
            "properties": {
              "title": "批次摘要"
            },
            "bindingModels": [
              { "id": "bind-summary-items", "sourceType": "tag", "sourceRef": "summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          }
        ]
      },
      {
        "id": "page-batch-detail",
        "title": "批次详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1a2e" },
        "items": [
          {
            "id": "item-detail-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "批次详情 · B2026-0501",
              "subtitle": "反应釜 CH-01 | 批次进度详情监控",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-detail-header-batch", "sourceType": "tag", "sourceRef": "batch_name", "sourcePath": "value", "targetProperty": "title", "enabled": true, "options": { "fallback": "未知批次", "valueType": "string" } },
              { "id": "bind-detail-header-progress", "sourceType": "tag", "sourceRef": "batch_progress", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-detail-temp-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 280, "height": 160,
            "properties": {
              "label": "反应温度",
              "unit": "℃",
              "thresholdHigh": 95.0,
              "thresholdLow": 50.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-detail-temp", "sourceType": "tag", "sourceRef": "reactor_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-detail-stirrer-label",
            "type": "IndustrialLabeledValue",
            "x": 320, "y": 100, "width": 200, "height": 60,
            "properties": {
              "label": "搅拌转速",
              "unit": "rpm",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-detail-stirrer", "sourceType": "tag", "sourceRef": "stirrer_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-detail-jacket-inlet",
            "type": "IndustrialLabeledValue",
            "x": 320, "y": 170, "width": 200, "height": 60,
            "properties": {
              "label": "夹套进口温度",
              "unit": "℃",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-detail-jkt-inlet", "sourceType": "tag", "sourceRef": "jacket_inlet_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-detail-jacket-outlet",
            "type": "IndustrialLabeledValue",
            "x": 540, "y": 170, "width": 200, "height": 60,
            "properties": {
              "label": "夹套出口温度",
              "unit": "℃",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-detail-jkt-outlet", "sourceType": "tag", "sourceRef": "jacket_outlet_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-detail-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 280, "width": 720, "height": 400,
            "properties": {
              "title": "批次报警记录",
              "maxRows": 15,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-detail-alarm", "sourceType": "tag", "sourceRef": "alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-detail-summary",
            "type": "IndustrialSummaryStrip",
            "x": 760, "y": 280, "width": 1140, "height": 400,
            "properties": {
              "title": "工艺参数汇总"
            },
            "bindingModels": [
              { "id": "bind-detail-summary", "sourceType": "tag", "sourceRef": "summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-detail-feed-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 700, "width": 280, "height": 130,
            "properties": {
              "label": "进料 A 流量",
              "unit": "L/h",
              "thresholdHigh": 4000.0,
              "thresholdLow": 500.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-detail-feed-a", "sourceType": "tag", "sourceRef": "feed_rate_A", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-detail-coolant-card",
            "type": "IndustrialMetricCard",
            "x": 320, "y": 700, "width": 280, "height": 130,
            "properties": {
              "label": "冷却水流量",
              "unit": "m³/h",
              "thresholdHigh": 120.0,
              "thresholdLow": 20.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-detail-coolant", "sourceType": "tag", "sourceRef": "coolant_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {
    "industry": "chemical",
    "scenario": "reactor-monitoring",
    "description": "反应釜 CH-01 批次生产过程实时监控，含温度/压力/液位/pH 等关键参数及安全仪表系统状态",
    "author": "Huayan AI Generator",
    "createdAt": "2026-05-30T12:00:00Z"
  }
}
