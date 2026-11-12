{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "rolling-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "steel-rolling-line",
    "description": "轧线纵向剖面一屏监控场景，覆盖加热炉→粗轧→精轧→层流冷却→卷曲全流程",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-steel-rolling-monitoring",
    "name": "轧线监控",
    "entryPageId": "page-rolling-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "tags": [
      {
        "name": "header_payload",
        "dataType": "object",
        "value": { "title": "SM-01 轧线监控", "subtitle": "加热炉→粗轧R1/R2→精轧F1-F7→层冷→卷曲" }
      },
      { "name": "line_status", "dataType": "string", "value": "运行中" },
      { "name": "rolling_force_F1", "dataType": "double", "value": 28500 },
      { "name": "rolling_force_F3", "dataType": "double", "value": 36800 },
      { "name": "rolling_force_F5", "dataType": "double", "value": 44500 },
      { "name": "rolling_force_F7", "dataType": "double", "value": 39800 },
      { "name": "temp_reheat", "dataType": "double", "value": 1180 },
      { "name": "temp_F1_entry", "dataType": "double", "value": 1050 },
      { "name": "temp_F7_exit", "dataType": "double", "value": 880 },
      { "name": "strip_thickness", "dataType": "double", "value": 3.2 },
      { "name": "strip_width", "dataType": "double", "value": 1520 },
      { "name": "roll_speed", "dataType": "double", "value": 12.5 },
      { "name": "tension_F1_F2", "dataType": "double", "value": 28 },
      { "name": "current_F1", "dataType": "double", "value": 1850 },
      { "name": "current_F3", "dataType": "double", "value": 2010 },
      { "name": "current_F5", "dataType": "double", "value": 2150 },
      { "name": "current_F7", "dataType": "double", "value": 2200 },
      { "name": "roll_vibration", "dataType": "double", "value": 4.2 },
      { "name": "roll_bearing_temp", "dataType": "double", "value": 72.5 },
      { "name": "cooling_flow", "dataType": "double", "value": 3800 },
      { "name": "finished_length", "dataType": "double", "value": 520 },
      { "name": "finished_weight", "dataType": "double", "value": 12.8 },
      { "name": "yield_rate", "dataType": "double", "value": 98.2 },
      { "name": "ack_status", "dataType": "string", "value": "待确认" },
      {
        "name": "line_alarm_rows",
        "dataType": "array",
        "value": [
          { "time": "14:32", "tag": "F7-FORCE", "message": "F7轧制力 39800kN 接近90%阈值", "state": "warning" },
          { "time": "14:28", "tag": "F3-TEMP", "message": "F3入口温度偏差 +26°C 超限", "state": "alarm" },
          { "time": "14:25", "tag": "THICKNESS", "message": "成品厚度偏差 -0.08mm 接近告警", "state": "warning" },
          { "time": "14:20", "tag": "COOLING", "message": "层冷流量 3800m³/h 正常", "state": "normal" },
          { "time": "14:15", "tag": "VIBRATION", "message": "轧辊振动 4.2mm/s 正常", "state": "normal" }
        ]
      },
      {
        "name": "line_summary_items",
        "dataType": "array",
        "value": [
          { "title": "轧制力", "description": "F7 39800 kN / 最大70000 kN", "tone": "#4eb2ff" },
          { "title": "终轧温度", "description": "F7出口 880 °C", "tone": "#ff6b6b" },
          { "title": "成品厚度", "description": "3.2 mm ±0.05", "tone": "#20c997" },
          { "title": "成材率", "description": "98.2%", "tone": "#ffd43b" }
        ]
      }
    ],
    "pages": [
      {
        "id": "page-rolling-overview",
        "title": "P1-01 轧线总览",
        "role": "rolling-line-overview",
        "templateType": "process",
        "width": 1920, "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "rolling-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "SM-01 轧线监控", "subtitle": "加热炉→粗轧R1/R2→精轧F1-F7→层冷→卷曲", "sectionTag": "STEEL-ROLLING-01" },
            "bindingModels": [
              { "id": "bind-header-title", "sourceType": "tag", "sourceRef": "header_payload", "sourcePath": "value.title", "targetProperty": "title", "enabled": true, "options": { "fallback": "SM-01 轧线监控", "valueType": "string" } },
              { "id": "bind-header-subtitle", "sourceType": "tag", "sourceRef": "header_payload", "sourcePath": "value.subtitle", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "加热炉→粗轧→精轧→层冷→卷曲", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-force-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 280, "height": 148,
            "properties": { "title": "F7 轧制力", "value": "39800", "unit": "kN", "status": "normal", "trend": "稳定", "emphasis": true },
            "bindingModels": [
              { "id": "bind-force-f7", "sourceType": "tag", "sourceRef": "rolling_force_F7", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 39800, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-temp-card",
            "type": "IndustrialMetricCard",
            "x": 380, "y": 176, "width": 280, "height": 148,
            "properties": { "title": "F7 出口温度", "value": "880", "unit": "°C", "status": "normal", "trend": "下降", "emphasis": true },
            "bindingModels": [
              { "id": "bind-temp-f7", "sourceType": "tag", "sourceRef": "temp_F7_exit", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 880, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-thickness-card",
            "type": "IndustrialMetricCard",
            "x": 688, "y": 176, "width": 280, "height": 148,
            "properties": { "title": "成品厚度", "value": "3.2", "unit": "mm", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-thickness", "sourceType": "tag", "sourceRef": "strip_thickness", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 3.2, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-speed-card",
            "type": "IndustrialMetricCard",
            "x": 996, "y": 176, "width": 280, "height": 148,
            "properties": { "title": "轧制速度", "value": "12.5", "unit": "m/s", "status": "normal", "trend": "上升", "emphasis": false },
            "bindingModels": [
              { "id": "bind-speed", "sourceType": "tag", "sourceRef": "roll_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 12.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-yield-card",
            "type": "IndustrialMetricCard",
            "x": 1304, "y": 176, "width": 280, "height": 148,
            "properties": { "title": "成材率", "value": "98.2", "unit": "%", "status": "normal", "trend": "上升", "emphasis": false },
            "bindingModels": [
              { "id": "bind-yield", "sourceType": "tag", "sourceRef": "yield_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 98.2, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-line-status",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 368, "width": 260, "height": 148,
            "properties": { "title": "轧线状态", "status": "运行中", "subtitle": "精轧连轧模式 12.5m/s", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-line-status", "sourceType": "tag", "sourceRef": "line_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行中", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-cooling-status",
            "type": "IndustrialStatusCard",
            "x": 360, "y": 368, "width": 260, "height": 148,
            "properties": { "title": "层流冷却", "status": "运行", "subtitle": "流量 3800m³/h 42组集管", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-cooling", "sourceType": "tag", "sourceRef": "cooling_flow", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "流量 3800m³/h", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-bearing-status",
            "type": "IndustrialStatusCard",
            "x": 648, "y": 368, "width": 260, "height": 148,
            "properties": { "title": "轧辊轴承", "status": "正常", "subtitle": "温度 72.5°C 振动 4.2mm/s", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-bearing-temp", "sourceType": "tag", "sourceRef": "roll_bearing_temp", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "温度 72.5°C", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-finished-label",
            "type": "IndustrialLabeledValue",
            "x": 936, "y": 398, "width": 240, "height": 66,
            "properties": { "label": "成品长度", "value": "520", "unit": "m", "status": "normal", "emphasis": false },
            "bindingModels": [
              { "id": "bind-finished-length", "sourceType": "tag", "sourceRef": "finished_length", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 520, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-finished-weight",
            "type": "IndustrialLabeledValue",
            "x": 1204, "y": 398, "width": 240, "height": 66,
            "properties": { "label": "成品重量", "value": "12.8", "unit": "t", "status": "normal", "emphasis": false },
            "bindingModels": [
              { "id": "bind-finished-weight", "sourceType": "tag", "sourceRef": "finished_weight", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 12.8, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 560, "width": 1200, "height": 240,
            "properties": { "title": "轧线告警" },
            "bindingModels": [
              { "id": "bind-alarms", "sourceType": "tag", "sourceRef": "line_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "rolling-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 840, "width": 1300, "height": 186,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-summary", "sourceType": "tag", "sourceRef": "line_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-open-quality", "type": "switchPage", "title": "质量详情", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-quality-detail" } }
            ]
          }
        ]
      },
      {
        "id": "page-quality-detail",
        "title": "P1-02 质量详情",
        "role": "rolling-quality-detail",
        "templateType": "detail",
        "width": 1920, "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "qa-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "SM-01 质量详情", "subtitle": "厚度 / 温度 / 宽度 / 板形 质量参数监控", "sectionTag": "STEEL-ROLLING-QA" },
            "bindingModels": [], "actionModels": []
          },
          {
            "id": "qa-thickness-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "成品厚度", "value": "3.20", "unit": "mm", "status": "normal", "trend": "稳定", "emphasis": true },
            "bindingModels": [
              { "id": "bind-qa-thickness", "sourceType": "tag", "sourceRef": "strip_thickness", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 3.2, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-width-card",
            "type": "IndustrialMetricCard",
            "x": 440, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "成品宽度", "value": "1520", "unit": "mm", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-qa-width", "sourceType": "tag", "sourceRef": "strip_width", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1520, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-temp-card",
            "type": "IndustrialMetricCard",
            "x": 808, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "加热炉温度", "value": "1180", "unit": "°C", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-qa-temp-reheat", "sourceType": "tag", "sourceRef": "temp_reheat", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1180, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-tension-card",
            "type": "IndustrialMetricCard",
            "x": 1176, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "F1-F2 张力", "value": "28", "unit": "kN", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-qa-tension", "sourceType": "tag", "sourceRef": "tension_F1_F2", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 28, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-temp-f1-card",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 376, "width": 280, "height": 148,
            "properties": { "title": "F1 入口温度", "status": "正常", "subtitle": "1050°C / 目标1055°C", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-qa-temp-f1", "sourceType": "tag", "sourceRef": "temp_F1_entry", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "1050°C", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-temp-f7-card",
            "type": "IndustrialStatusCard",
            "x": 380, "y": 376, "width": 280, "height": 148,
            "properties": { "title": "F7 出口温度", "status": "正常", "subtitle": "880°C / 目标875°C", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-qa-temp-f7", "sourceType": "tag", "sourceRef": "temp_F7_exit", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "880°C", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 568, "width": 1200, "height": 240,
            "properties": { "title": "质量相关告警" },
            "bindingModels": [
              { "id": "bind-qa-alarms", "sourceType": "tag", "sourceRef": "line_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 848, "width": 1300, "height": 186,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-qa-summary", "sourceType": "tag", "sourceRef": "line_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-qa-open-overview", "type": "switchPage", "title": "返回总览", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-rolling-overview" } }
            ]
          }
        ]
      }
    ]
  }
}
