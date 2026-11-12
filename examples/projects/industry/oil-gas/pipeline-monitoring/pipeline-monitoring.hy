{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "scenario-og-01",
    "name": "油气管道监控",
    "entryPageId": "page-pipeline-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "theme": { "designerTarget": "SCADARuntime", "designerThemeIndex": 0 },
    "tags": [
      { "name": "pipeline_pressure_inlet", "dataType": "double", "value": 4.8 },
      { "name": "pipeline_pressure_outlet", "dataType": "double", "value": 3.2 },
      { "name": "pipeline_flow_rate", "dataType": "double", "value": 1250.0 },
      { "name": "temperature_inlet", "dataType": "double", "value": 45.5 },
      { "name": "temp_outlet", "dataType": "double", "value": 38.2 },
      { "name": "pump_station_1_status", "dataType": "string", "value": "运行" },
      { "name": "pump_1_speed", "dataType": "double", "value": 2950.0 },
      { "name": "pump_1_vibration", "dataType": "double", "value": 2.8 },
      { "name": "block_valve_1_position", "dataType": "string", "value": "全开" },
      { "name": "block_valve_2_position", "dataType": "string", "value": "全开" },
      { "name": "cumulative_volume", "dataType": "double", "value": 185500.0 },
      { "name": "pressure_hpp", "dataType": "double", "value": 5.2 },
      { "name": "leak_detection_status", "dataType": "string", "value": "正常" },
      { "name": "scraper_position", "dataType": "string", "value": "48.5" },
      { "name": "pipeline_alarm_rows", "dataType": "array", "value": [] },
      { "name": "pipeline_summary_items", "dataType": "array", "value": [] }
    ],
    "pages": [
      {
        "id": "page-pipeline-overview",
        "title": "管道总览",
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
              "title": "OG-01 油气管道监控系统",
              "subtitle": "DN500 · 120km · 首站→末站",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-header-status", "sourceType": "tag", "sourceRef": "pump_station_1_status", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pressure-inlet-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "入口压力",
              "unit": "MPa",
              "thresholdHigh": 6.0,
              "thresholdLow": 1.0,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-p-inlet", "sourceType": "tag", "sourceRef": "pipeline_pressure_inlet", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pressure-outlet-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "出口压力",
              "unit": "MPa",
              "thresholdHigh": 5.0,
              "thresholdLow": 0.5,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-p-outlet", "sourceType": "tag", "sourceRef": "pipeline_pressure_outlet", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-flow-card",
            "type": "IndustrialMetricCard",
            "x": 500, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "管道流量",
              "unit": "m³/h",
              "thresholdHigh": 2000.0,
              "thresholdLow": 200.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-flow", "sourceType": "tag", "sourceRef": "pipeline_flow_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-temp-inlet-card",
            "type": "IndustrialMetricCard",
            "x": 740, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "入口温度",
              "unit": "℃",
              "thresholdHigh": 60.0,
              "thresholdLow": 10.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-t-inlet", "sourceType": "tag", "sourceRef": "temperature_inlet", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-temp-outlet-card",
            "type": "IndustrialMetricCard",
            "x": 980, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "出口温度",
              "unit": "℃",
              "thresholdHigh": 55.0,
              "thresholdLow": 5.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-t-outlet", "sourceType": "tag", "sourceRef": "temp_outlet", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-cumulative-card",
            "type": "IndustrialMetricCard",
            "x": 1220, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "累计输量",
              "unit": "m³",
              "thresholdHigh": 500000,
              "thresholdLow": 0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-cumulative", "sourceType": "tag", "sourceRef": "cumulative_volume", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-hpp-card",
            "type": "IndustrialMetricCard",
            "x": 1460, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "出站压力 HPP",
              "unit": "MPa",
              "thresholdHigh": 6.0,
              "thresholdLow": 1.0,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-hpp", "sourceType": "tag", "sourceRef": "pressure_hpp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 260, "width": 280, "height": 100,
            "properties": {
              "label": "泵站 P-01",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-pump-status", "sourceType": "tag", "sourceRef": "pump_station_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-valve-1-status",
            "type": "IndustrialStatusCard",
            "x": 320, "y": 260, "width": 280, "height": 100,
            "properties": {
              "label": "截断阀 BV-01",
              "statusNormal": "全开",
              "statusAbnormal": "非全开"
            },
            "bindingModels": [
              { "id": "bind-valve-1", "sourceType": "tag", "sourceRef": "block_valve_1_position", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-valve-2-status",
            "type": "IndustrialStatusCard",
            "x": 620, "y": 260, "width": 280, "height": 100,
            "properties": {
              "label": "截断阀 BV-02",
              "statusNormal": "全开",
              "statusAbnormal": "非全开"
            },
            "bindingModels": [
              { "id": "bind-valve-2", "sourceType": "tag", "sourceRef": "block_valve_2_position", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-leak-status",
            "type": "IndustrialStatusCard",
            "x": 920, "y": 260, "width": 280, "height": 100,
            "properties": {
              "label": "泄漏检测系统",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-leak", "sourceType": "tag", "sourceRef": "leak_detection_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-speed-label",
            "type": "IndustrialLabeledValue",
            "x": 20, "y": 380, "width": 200, "height": 60,
            "properties": {
              "label": "泵 P-01 转速",
              "unit": "rpm",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-pump-speed", "sourceType": "tag", "sourceRef": "pump_1_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-vib-label",
            "type": "IndustrialLabeledValue",
            "x": 240, "y": 380, "width": 200, "height": 60,
            "properties": {
              "label": "泵 P-01 振动",
              "unit": "mm/s",
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-pump-vib", "sourceType": "tag", "sourceRef": "pump_1_vibration", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-scraper-label",
            "type": "IndustrialLabeledValue",
            "x": 460, "y": 380, "width": 200, "height": 60,
            "properties": {
              "label": "清管器位置",
              "unit": "km",
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-scraper", "sourceType": "tag", "sourceRef": "scraper_position", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "string" } }
            ]
          },
          {
            "id": "item-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 460, "width": 920, "height": 320,
            "properties": {
              "title": "管道报警列表",
              "maxRows": 12,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-pipe-alarm", "sourceType": "tag", "sourceRef": "pipeline_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 960, "y": 460, "width": 940, "height": 320,
            "properties": {
              "title": "管道运行摘要"
            },
            "bindingModels": [
              { "id": "bind-pipe-summary", "sourceType": "tag", "sourceRef": "pipeline_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-trend-pressure",
            "type": "HyIndustrialTrendPanel",
            "x": 20, "y": 800, "width": 580, "height": 250,
            "properties": {
              "title": "入口压力趋势",
              "yAxisLabel": "MPa",
              "timeRange": 3600,
              "lineColor": "#4a9eff"
            },
            "bindingModels": [
              { "id": "bind-trend-p", "sourceType": "tag", "sourceRef": "pipeline_pressure_inlet", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-trend-flow",
            "type": "HyIndustrialTrendPanel",
            "x": 620, "y": 800, "width": 580, "height": 250,
            "properties": {
              "title": "流量趋势",
              "yAxisLabel": "m³/h",
              "timeRange": 3600,
              "lineColor": "#ff6b4a"
            },
            "bindingModels": [
              { "id": "bind-trend-flow", "sourceType": "tag", "sourceRef": "pipeline_flow_rate", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-trend-vibration",
            "type": "HyIndustrialTrendPanel",
            "x": 1220, "y": 800, "width": 580, "height": 250,
            "properties": {
              "title": "泵振动趋势",
              "yAxisLabel": "mm/s",
              "timeRange": 3600,
              "lineColor": "#ffb34a"
            },
            "bindingModels": [
              { "id": "bind-trend-vib", "sourceType": "tag", "sourceRef": "pump_1_vibration", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          }
        ]
      },
      {
        "id": "page-pump-station-detail",
        "title": "泵站详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1a2e" },
        "items": [
          {
            "id": "item-pump-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "泵站详情 · P-01 首站",
              "subtitle": "主泵运行状态 · 振动 · 温度 · 压差监测",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-pump-hdr", "sourceType": "tag", "sourceRef": "pump_station_1_status", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-detail-speed-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "泵 P-01 转速",
              "unit": "rpm",
              "thresholdHigh": 3200.0,
              "thresholdLow": 500.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-pd-speed", "sourceType": "tag", "sourceRef": "pump_1_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-detail-vib-card",
            "type": "IndustrialMetricCard",
            "x": 320, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "泵 P-01 振动",
              "unit": "mm/s",
              "thresholdHigh": 5.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-pd-vib", "sourceType": "tag", "sourceRef": "pump_1_vibration", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-detail-flow-card",
            "type": "IndustrialMetricCard",
            "x": 620, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "管道流量",
              "unit": "m³/h",
              "thresholdHigh": 2000.0,
              "thresholdLow": 200.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-pd-flow", "sourceType": "tag", "sourceRef": "pipeline_flow_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-detail-hpp-card",
            "type": "IndustrialMetricCard",
            "x": 920, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "出站压力 HPP",
              "unit": "MPa",
              "thresholdHigh": 6.0,
              "thresholdLow": 1.0,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-pd-hpp", "sourceType": "tag", "sourceRef": "pressure_hpp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-detail-leak-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "泄漏检测",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-pd-leak", "sourceType": "tag", "sourceRef": "leak_detection_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-detail-valve-1",
            "type": "IndustrialStatusCard",
            "x": 320, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "截断阀 BV-01",
              "statusNormal": "全开",
              "statusAbnormal": "非全开"
            },
            "bindingModels": [
              { "id": "bind-pd-valve-1", "sourceType": "tag", "sourceRef": "block_valve_1_position", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-detail-valve-2",
            "type": "IndustrialStatusCard",
            "x": 620, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "截断阀 BV-02",
              "statusNormal": "全开",
              "statusAbnormal": "非全开"
            },
            "bindingModels": [
              { "id": "bind-pd-valve-2", "sourceType": "tag", "sourceRef": "block_valve_2_position", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-detail-pump-status",
            "type": "IndustrialStatusCard",
            "x": 920, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "泵站 P-01",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-pd-pump", "sourceType": "tag", "sourceRef": "pump_station_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-detail-alarm",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 400, "width": 920, "height": 380,
            "properties": {
              "title": "泵站报警记录",
              "maxRows": 15,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-pd-alarm", "sourceType": "tag", "sourceRef": "pipeline_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-pump-detail-summary",
            "type": "IndustrialSummaryStrip",
            "x": 960, "y": 400, "width": 940, "height": 380,
            "properties": {
              "title": "泵站运行摘要"
            },
            "bindingModels": [
              { "id": "bind-pd-summary", "sourceType": "tag", "sourceRef": "pipeline_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-pump-detail-scraper",
            "type": "IndustrialLabeledValue",
            "x": 20, "y": 810, "width": 300, "height": 60,
            "properties": {
              "label": "清管器位置",
              "unit": "km",
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-pd-scraper", "sourceType": "tag", "sourceRef": "scraper_position", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-detail-cumulative",
            "type": "IndustrialLabeledValue",
            "x": 340, "y": 810, "width": 300, "height": 60,
            "properties": {
              "label": "累计输量",
              "unit": "m³",
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-pd-cumul", "sourceType": "tag", "sourceRef": "cumulative_volume", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {
    "industry": "oil-gas",
    "scenario": "pipeline-monitoring",
    "description": "OG-01 油气管道实时监控，DN500/120km 管线含泵站、截断阀、泄漏检测、清管器追踪，遵循 SY/T、GB 50251 标准",
    "author": "Huayan AI Generator",
    "createdAt": "2026-05-30T12:00:00Z"
  }
}
