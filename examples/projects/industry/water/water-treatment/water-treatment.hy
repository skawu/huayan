{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "scenario-wt-01",
    "name": "水处理监控",
    "entryPageId": "page-treatment-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "theme": { "designerTarget": "SCADARuntime", "designerThemeIndex": 0 },
    "tags": [
      { "name": "raw_water_flow", "dataType": "double", "value": 3500.0 },
      { "name": "raw_water_turbidity", "dataType": "double", "value": 25.8 },
      { "name": "coagulant_dosage", "dataType": "double", "value": 15.2 },
      { "name": "sedimentation_effluent_turbidity", "dataType": "double", "value": 3.5 },
      { "name": "filter_inlet_pressure", "dataType": "double", "value": 0.35 },
      { "name": "filter_outlet_pressure", "dataType": "double", "value": 0.28 },
      { "name": "ph_raw", "dataType": "double", "value": 7.35 },
      { "name": "ph_treated", "dataType": "double", "value": 7.12 },
      { "name": "chlorine_residual", "dataType": "double", "value": 0.85 },
      { "name": "clear_well_level", "dataType": "double", "value": 4.2 },
      { "name": "treated_water_flow", "dataType": "double", "value": 3350.0 },
      { "name": "pump_1_status", "dataType": "string", "value": "运行" },
      { "name": "pump_2_status", "dataType": "string", "value": "备用" },
      { "name": "treatment_alarm_rows", "dataType": "array", "value": [] },
      { "name": "treatment_summary_items", "dataType": "array", "value": [] }
    ],
    "pages": [
      {
        "id": "page-treatment-overview",
        "title": "水处理总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0a1a2e" },
        "items": [
          {
            "id": "item-header-section",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "WT-01 水处理监控系统",
              "subtitle": "取水 → 混凝 → 沉淀 → 过滤 → 消毒 → 清水池",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-header-status", "sourceType": "tag", "sourceRef": "pump_1_status", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-raw-flow-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "原水进水流量",
              "unit": "m³/h",
              "thresholdHigh": 4000.0,
              "thresholdLow": 500.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-raw-flow", "sourceType": "tag", "sourceRef": "raw_water_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-raw-turbidity-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "原水浊度",
              "unit": "NTU",
              "thresholdHigh": 50.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-raw-turbidity", "sourceType": "tag", "sourceRef": "raw_water_turbidity", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-coagulant-card",
            "type": "IndustrialMetricCard",
            "x": 500, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "混凝剂投加量",
              "unit": "mg/L",
              "thresholdHigh": 30.0,
              "thresholdLow": 2.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-coagulant", "sourceType": "tag", "sourceRef": "coagulant_dosage", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-turbidity-sed-card",
            "type": "IndustrialMetricCard",
            "x": 740, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "沉淀出水浊度",
              "unit": "NTU",
              "thresholdHigh": 10.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-turbidity-sed", "sourceType": "tag", "sourceRef": "sedimentation_effluent_turbidity", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-ph-raw-card",
            "type": "IndustrialMetricCard",
            "x": 980, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "原水 pH",
              "unit": "",
              "thresholdHigh": 8.5,
              "thresholdLow": 6.5,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-ph-raw", "sourceType": "tag", "sourceRef": "ph_raw", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "7.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-ph-treated-card",
            "type": "IndustrialMetricCard",
            "x": 1220, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "出水 pH",
              "unit": "",
              "thresholdHigh": 8.0,
              "thresholdLow": 6.5,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-ph-treated", "sourceType": "tag", "sourceRef": "ph_treated", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "7.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-chlorine-card",
            "type": "IndustrialMetricCard",
            "x": 1460, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "余氯",
              "unit": "mg/L",
              "thresholdHigh": 1.5,
              "thresholdLow": 0.3,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-chlorine", "sourceType": "tag", "sourceRef": "chlorine_residual", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-treated-flow-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 260, "width": 220, "height": 140,
            "properties": {
              "label": "出水流量",
              "unit": "m³/h",
              "thresholdHigh": 3800.0,
              "thresholdLow": 500.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-treated-flow", "sourceType": "tag", "sourceRef": "treated_water_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-clear-well-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 260, "width": 220, "height": 140,
            "properties": {
              "label": "清水池液位",
              "unit": "m",
              "thresholdHigh": 6.0,
              "thresholdLow": 2.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-clear-well", "sourceType": "tag", "sourceRef": "clear_well_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-filter-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 500, "y": 260, "width": 220, "height": 140,
            "properties": {
              "label": "过滤压差",
              "unit": "MPa",
              "thresholdHigh": 0.15,
              "thresholdLow": 0.0,
              "decimalPlaces": 3
            },
            "bindingModels": [
              { "id": "bind-filter-dp", "sourceType": "tag", "sourceRef": "filter_inlet_pressure", "sourcePath": "value", "targetProperty": "value", "enabled": false, "options": { "fallback": "0.000", "valueType": "double" } }
            ]
          },
          {
            "id": "item-pump-1-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 420, "width": 280, "height": 100,
            "properties": {
              "label": "取水泵 P-01",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-pump-1", "sourceType": "tag", "sourceRef": "pump_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-pump-2-status",
            "type": "IndustrialStatusCard",
            "x": 320, "y": 420, "width": 280, "height": 100,
            "properties": {
              "label": "取水泵 P-02",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-pump-2", "sourceType": "tag", "sourceRef": "pump_2_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 540, "width": 880, "height": 300,
            "properties": {
              "title": "水处理报警列表",
              "maxRows": 10,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-alarm-rows", "sourceType": "tag", "sourceRef": "treatment_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 920, "y": 540, "width": 980, "height": 300,
            "properties": {
              "title": "运行摘要"
            },
            "bindingModels": [
              { "id": "bind-summary", "sourceType": "tag", "sourceRef": "treatment_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          }
        ]
      },
      {
        "id": "page-quality-detail",
        "title": "水质详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0a1a2e" },
        "items": [
          {
            "id": "item-quality-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "水质详情 · 工艺指标监控",
              "subtitle": "原水 → 沉淀 → 过滤 → 消毒各环节水质参数",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-quality-header", "sourceType": "tag", "sourceRef": "ph_treated", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "", "valueType": "string" } }
            ]
          },
          {
            "id": "item-quality-raw-ph",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "原水 pH",
              "unit": "",
              "thresholdHigh": 8.5,
              "thresholdLow": 6.5,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-quality-ph-raw", "sourceType": "tag", "sourceRef": "ph_raw", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-treated-ph",
            "type": "IndustrialMetricCard",
            "x": 320, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "出水 pH",
              "unit": "",
              "thresholdHigh": 8.0,
              "thresholdLow": 6.5,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-quality-ph-treated", "sourceType": "tag", "sourceRef": "ph_treated", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-raw-turb",
            "type": "IndustrialMetricCard",
            "x": 620, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "原水浊度",
              "unit": "NTU",
              "thresholdHigh": 50.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-turb", "sourceType": "tag", "sourceRef": "raw_water_turbidity", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-sed-turb",
            "type": "IndustrialMetricCard",
            "x": 920, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "沉淀出水浊度",
              "unit": "NTU",
              "thresholdHigh": 10.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-sed-turb", "sourceType": "tag", "sourceRef": "sedimentation_effluent_turbidity", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-chlorine",
            "type": "IndustrialMetricCard",
            "x": 1220, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "余氯",
              "unit": "mg/L",
              "thresholdHigh": 1.5,
              "thresholdLow": 0.3,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-quality-chlorine", "sourceType": "tag", "sourceRef": "chlorine_residual", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-clear-well",
            "type": "IndustrialMetricCard",
            "x": 1520, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "清水池液位",
              "unit": "m",
              "thresholdHigh": 6.0,
              "thresholdLow": 2.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-well", "sourceType": "tag", "sourceRef": "clear_well_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-alarm",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 280, "width": 900, "height": 400,
            "properties": {
              "title": "水质报警",
              "maxRows": 15,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-quality-alarm", "sourceType": "tag", "sourceRef": "treatment_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-quality-summary",
            "type": "IndustrialSummaryStrip",
            "x": 940, "y": 280, "width": 960, "height": 400,
            "properties": {
              "title": "水质参数综合评价"
            },
            "bindingModels": [
              { "id": "bind-quality-summary", "sourceType": "tag", "sourceRef": "treatment_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-quality-dosage-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 700, "width": 280, "height": 130,
            "properties": {
              "label": "混凝剂投加量",
              "unit": "mg/L",
              "thresholdHigh": 30.0,
              "thresholdLow": 2.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-quality-dosage", "sourceType": "tag", "sourceRef": "coagulant_dosage", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-quality-filter-dp",
            "type": "IndustrialLabeledValue",
            "x": 320, "y": 700, "width": 400, "height": 60,
            "properties": {
              "label": "滤池进出口压差",
              "unit": "MPa",
              "decimalPlaces": 3
            },
            "bindingModels": [
              { "id": "bind-quality-filter-dp", "sourceType": "tag", "sourceRef": "filter_inlet_pressure", "sourcePath": "value", "targetProperty": "value", "enabled": false, "options": { "fallback": "0.000", "valueType": "double" } }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {
    "industry": "water",
    "scenario": "water-treatment",
    "description": "WT-01 水处理工艺全流程监控，涵盖取水、混凝、沉淀、过滤、消毒各环节水质与设备状态",
    "author": "Huayan AI Generator",
    "createdAt": "2026-05-30T12:00:00Z"
  }
}
