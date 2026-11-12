{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "production-line-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "steel-production-line",
    "description": "钢铁生产线热端监控场景，覆盖炼铁→炼钢→精炼→真空→连铸全流程",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-steel-production-line",
    "name": "生产线监控",
    "entryPageId": "page-production-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "tags": [
      {
        "name": "header_payload",
        "dataType": "object",
        "value": { "title": "FM-01 生产线监控", "subtitle": "炼铁→炼钢→精炼→真空→连铸 全流程" }
      },
      { "name": "line_status", "dataType": "string", "value": "运行" },
      { "name": "ccm_status", "dataType": "string", "value": "运行" },
      { "name": "sequence_count", "dataType": "int", "value": 3 },
      { "name": "casting_speed", "dataType": "double", "value": 1.2 },
      { "name": "mold_level", "dataType": "double", "value": 750 },
      { "name": "mold_temp", "dataType": "double", "value": 1100 },
      { "name": "slab_thickness", "dataType": "double", "value": 200 },
      { "name": "slab_width", "dataType": "double", "value": 1600 },
      { "name": "production_rate", "dataType": "double", "value": 1250 },
      { "name": "shift_output", "dataType": "double", "value": 4800 },
      { "name": "cum_output_today", "dataType": "double", "value": 12850 },
      { "name": "oee", "dataType": "double", "value": 86.5 },
      { "name": "scrap_rate", "dataType": "double", "value": 0.8 },
      { "name": "energy_consumption", "dataType": "double", "value": 385 },
      { "name": "bf_iron_temp", "dataType": "double", "value": 1500 },
      { "name": "bof_tapping_temp", "dataType": "double", "value": 1650 },
      { "name": "lf_steel_temp", "dataType": "double", "value": 1580 },
      { "name": "rh_vacuum", "dataType": "double", "value": 0.8 },
      {
        "name": "line_alarm_rows",
        "dataType": "array",
        "value": [
          { "time": "15:42", "tag": "BF-TEMP", "message": "高炉铁水温度 1500°C 正常", "state": "normal" },
          { "time": "15:38", "tag": "LF-TEMP", "message": "LF钢水温度 1580°C 偏离目标 +8°C", "state": "warning" },
          { "time": "15:30", "tag": "CCM-SPEED", "message": "连铸拉速 1.2m/min 偏差 +0.25m/min", "state": "warning" },
          { "time": "15:20", "tag": "CCM-MOLD", "message": "结晶器液位 750mm 稳定", "state": "normal" }
        ]
      },
      {
        "name": "line_summary_items",
        "dataType": "array",
        "value": [
          { "title": "产量", "description": "本班 4800t / 日累 12850t", "tone": "#4eb2ff" },
          { "title": "OEE", "description": "86.5%", "tone": "#20c997" },
          { "title": "废品率", "description": "0.8%", "tone": "#ff6b6b" },
          { "title": "能耗", "description": "385 kWh/t", "tone": "#ffd43b" }
        ]
      }
    ],
    "pages": [
      {
        "id": "page-production-overview",
        "title": "P2-01 生产线总览",
        "role": "production-line-overview",
        "templateType": "overview",
        "width": 1920, "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "prod-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "FM-01 生产线监控", "subtitle": "炼铁→炼钢→精炼→真空→连铸 全流程", "sectionTag": "STEEL-PRODUCTION-01" },
            "bindingModels": [
              { "id": "bind-header-title", "sourceType": "tag", "sourceRef": "header_payload", "sourcePath": "value.title", "targetProperty": "title", "enabled": true, "options": { "fallback": "FM-01 生产线监控", "valueType": "string" } },
              { "id": "bind-header-subtitle", "sourceType": "tag", "sourceRef": "header_payload", "sourcePath": "value.subtitle", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "炼铁→炼钢→精炼→真空→连铸", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-rate-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 320, "height": 160,
            "properties": { "title": "生产速率", "value": "1250", "unit": "t/h", "status": "normal", "trend": "上升", "emphasis": true },
            "bindingModels": [
              { "id": "bind-rate", "sourceType": "tag", "sourceRef": "production_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1250, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-oee-card",
            "type": "IndustrialMetricCard",
            "x": 420, "y": 176, "width": 320, "height": 160,
            "properties": { "title": "设备综合效率", "value": "86.5", "unit": "%", "status": "normal", "trend": "上升", "emphasis": true },
            "bindingModels": [
              { "id": "bind-oee", "sourceType": "tag", "sourceRef": "oee", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 86.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-scrap-card",
            "type": "IndustrialMetricCard",
            "x": 768, "y": 176, "width": 320, "height": 160,
            "properties": { "title": "废品率", "value": "0.8", "unit": "%", "status": "warning", "trend": "下降", "emphasis": false },
            "bindingModels": [
              { "id": "bind-scrap", "sourceType": "tag", "sourceRef": "scrap_rate", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 0.8, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-energy-card",
            "type": "IndustrialMetricCard",
            "x": 1116, "y": 176, "width": 320, "height": 160,
            "properties": { "title": "综合能耗", "value": "385", "unit": "kWh/t", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-energy", "sourceType": "tag", "sourceRef": "energy_consumption", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 385, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-line-status",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 380, "width": 260, "height": 148,
            "properties": { "title": "生产线状态", "status": "运行", "subtitle": "连铸 3炉连浇 拉速1.2m/min", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-line-status", "sourceType": "tag", "sourceRef": "line_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-ccm-status",
            "type": "IndustrialStatusCard",
            "x": 360, "y": 380, "width": 260, "height": 148,
            "properties": { "title": "连铸机(CCM)", "status": "运行", "subtitle": "3炉连浇 / 拉速1.2m/min", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-ccm-status", "sourceType": "tag", "sourceRef": "ccm_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-lf-status",
            "type": "IndustrialStatusCard",
            "x": 648, "y": 380, "width": 260, "height": 148,
            "properties": { "title": "LF 精炼", "status": "预警", "subtitle": "钢水温度 1580°C / 偏离+8°C", "severity": "warning" },
            "bindingModels": [
              { "id": "bind-lf-temp", "sourceType": "tag", "sourceRef": "lf_steel_temp", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "钢水温度 1580°C", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-rh-status",
            "type": "IndustrialStatusCard",
            "x": 936, "y": 380, "width": 260, "height": 148,
            "properties": { "title": "RH 真空脱气", "status": "处理中", "subtitle": "真空度 0.8mbar / 循环气150Nm³/h", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-rh-vacuum", "sourceType": "tag", "sourceRef": "rh_vacuum", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "真空度 0.8mbar", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-shift-output",
            "type": "IndustrialLabeledValue",
            "x": 1224, "y": 410, "width": 260, "height": 66,
            "properties": { "label": "本班产量", "value": "4800", "unit": "t", "status": "normal", "emphasis": true },
            "bindingModels": [
              { "id": "bind-shift-output", "sourceType": "tag", "sourceRef": "shift_output", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 4800, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 572, "width": 1200, "height": 240,
            "properties": { "title": "生产线告警" },
            "bindingModels": [
              { "id": "bind-alarms", "sourceType": "tag", "sourceRef": "line_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "prod-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 852, "width": 1300, "height": 186,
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
        "title": "P2-02 质量详情",
        "role": "production-quality-detail",
        "templateType": "detail",
        "width": 1920, "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "qa-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "FM-01 质量详情", "subtitle": "铸坯质量 / 连铸参数 / 精炼成分", "sectionTag": "STEEL-PRODUCTION-QA" },
            "bindingModels": [], "actionModels": []
          },
          {
            "id": "qa-thickness-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "铸坯厚度", "value": "200", "unit": "mm", "status": "normal", "trend": "稳定", "emphasis": true },
            "bindingModels": [
              { "id": "bind-qa-thickness", "sourceType": "tag", "sourceRef": "slab_thickness", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 200, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-width-card",
            "type": "IndustrialMetricCard",
            "x": 440, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "铸坯宽度", "value": "1600", "unit": "mm", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-qa-width", "sourceType": "tag", "sourceRef": "slab_width", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1600, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-mold-temp-card",
            "type": "IndustrialMetricCard",
            "x": 808, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "结晶器温度", "value": "1100", "unit": "°C", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-qa-mold-temp", "sourceType": "tag", "sourceRef": "mold_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1100, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-sequence-card",
            "type": "IndustrialMetricCard",
            "x": 1176, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "连浇炉数", "value": "3", "unit": "炉", "status": "normal", "trend": "上升", "emphasis": false },
            "bindingModels": [
              { "id": "bind-qa-sequence", "sourceType": "tag", "sourceRef": "sequence_count", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 3, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-bf-params",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 380, "width": 340, "height": 148,
            "properties": { "title": "高炉铁水", "status": "正常", "subtitle": "铁水温度 1500°C / [Si] 0.45%", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-qa-bf", "sourceType": "tag", "sourceRef": "bf_iron_temp", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "铁水温度 1500°C", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-bof-params",
            "type": "IndustrialStatusCard",
            "x": 440, "y": 380, "width": 340, "height": 148,
            "properties": { "title": "转炉出钢", "status": "正常", "subtitle": "出钢温度 1650°C / [C] 0.05%", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-qa-bof", "sourceType": "tag", "sourceRef": "bof_tapping_temp", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "出钢温度 1650°C", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 572, "width": 1200, "height": 240,
            "properties": { "title": "质量相关告警" },
            "bindingModels": [
              { "id": "bind-qa-alarms", "sourceType": "tag", "sourceRef": "line_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "qa-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 852, "width": 1300, "height": 186,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-qa-summary", "sourceType": "tag", "sourceRef": "line_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-qa-open-overview", "type": "switchPage", "title": "返回总览", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-production-overview" } }
            ]
          }
        ]
      }
    ]
  }
}
