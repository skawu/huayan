{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "silo-storage-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "storage-monitoring",
    "description": "料仓储存与出料状态监控场景",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-silo-storage-monitoring",
    "name": "料仓储存监控",
    "entryPageId": "page-silo",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "tags": [
      { "name": "silo_header_payload", "dataType": "object", "value": { "title": "料仓储存与出料", "subtitle": "料位 / 温度 / 出料告警" } },
      { "name": "silo_level", "dataType": "double", "value": 72.8 },
      { "name": "silo_temp", "dataType": "double", "value": 41.3 },
      { "name": "silo_state", "dataType": "string", "value": "A 仓均衡给料" },
      { "name": "silo_alarm_rows", "dataType": "array", "value": [
        { "time": "11:08", "tag": "SILO-A", "message": "料位高高报警，建议减缓入料", "state": "alarm" },
        { "time": "11:11", "tag": "SILO-B", "message": "温度正常", "state": "normal" }
      ] },
      { "name": "silo_summary_items", "dataType": "array", "value": [
        { "title": "A 仓", "description": "料位 72.8%，温度 41.3°C", "tone": "#4eb2ff" },
        { "title": "B 仓", "description": "料位 68.2%，状态稳定", "tone": "#20c997" },
        { "title": "出料", "description": "给料阀门间歇运行", "tone": "#ffb347" }
      ] },
      { "name": "silo_ack", "dataType": "string", "value": "待确认" }
    ],
    "pages": [
      {
        "id": "page-silo",
        "title": "料仓储存监控页",
        "role": "silo-storage-monitoring",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0a1521" },
        "items": [
          {
            "id": "silo-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "料仓储存与出料", "subtitle": "料位 / 温度 / 出料告警", "sectionTag": "SCENARIO-03" },
            "bindingModels": [
              { "id": "bind-silo-header-title", "sourceType": "tag", "sourceRef": "silo_header_payload", "sourcePath": "value.title", "targetProperty": "title", "enabled": true, "options": { "fallback": "料仓储存与出料", "valueType": "string" } },
              { "id": "bind-silo-header-subtitle", "sourceType": "tag", "sourceRef": "silo_header_payload", "sourcePath": "value.subtitle", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "料位 / 温度 / 出料告警", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "silo-level-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 300, "height": 148,
            "properties": { "title": "A 仓料位", "value": "72.8", "unit": "%" },
            "bindingModels": [
              { "id": "bind-silo-level", "sourceType": "tag", "sourceRef": "silo_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 72.8, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "silo-temp-card",
            "type": "IndustrialMetricCard",
            "x": 396, "y": 176, "width": 300, "height": 148,
            "properties": { "title": "仓温", "value": "41.3", "unit": "°C" },
            "bindingModels": [
              { "id": "bind-silo-temp", "sourceType": "tag", "sourceRef": "silo_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 41.3, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "silo-state-card",
            "type": "IndustrialStatusCard",
            "x": 720, "y": 176, "width": 300, "height": 148,
            "properties": { "title": "给料状态", "value": "A 仓均衡给料" },
            "bindingModels": [
              { "id": "bind-silo-state", "sourceType": "tag", "sourceRef": "silo_state", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "A 仓均衡给料", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "silo-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 356, "width": 920, "height": 270,
            "properties": { "title": "料仓告警" },
            "bindingModels": [
              { "id": "bind-silo-alarms", "sourceType": "tag", "sourceRef": "silo_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "silo-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 664, "width": 1260, "height": 180,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-silo-summary", "sourceType": "tag", "sourceRef": "silo_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-silo-ack", "type": "writeTag", "title": "确认料仓摘要", "trigger": "openSummary", "enabled": true, "parameters": { "tag": "silo_ack", "value": "料仓场景已确认" } }
            ]
          }
        ]
      }
    ]
  }
}
