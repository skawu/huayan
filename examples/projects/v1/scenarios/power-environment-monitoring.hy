{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "power-environment-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "power-environment",
    "description": "配电与环境监控场景，覆盖能耗、温湿度、告警联动",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-power-environment-monitoring",
    "name": "配电与环境监控",
    "entryPageId": "page-power",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "tags": [
      { "name": "power_header_payload", "dataType": "object", "value": { "title": "配电与环境监控", "subtitle": "电压 / 能耗 / 温湿度 / 告警联动" } },
      { "name": "power_voltage_kv", "dataType": "double", "value": 10.5 },
      { "name": "power_load_kw", "dataType": "double", "value": 1462.0 },
      { "name": "power_temperature", "dataType": "double", "value": 26.8 },
      { "name": "power_humidity", "dataType": "double", "value": 57.5 },
      { "name": "power_status", "dataType": "string", "value": "主配电柜运行" },
      { "name": "power_alarm_rows", "dataType": "array", "value": [
        { "time": "14:32", "tag": "PD-01", "message": "母线温升偏高", "state": "warning" },
        { "time": "14:40", "tag": "ENV-03", "message": "风机振动待复核", "state": "alarm" }
      ] },
      { "name": "power_summary_items", "dataType": "array", "value": [
        { "title": "电压", "description": "10.5 kV 稳定", "tone": "#4eb2ff" },
        { "title": "环境", "description": "26.8℃ / 57.5%", "tone": "#20c997" },
        { "title": "告警", "description": "2 条待复核", "tone": "#ffb347" }
      ] },
      { "name": "power_command_state", "dataType": "string", "value": "待确认" },
      { "name": "power_ack", "dataType": "string", "value": "待确认" }
    ],
    "pages": [
      {
        "id": "page-power",
        "title": "配电与环境监控页",
        "role": "power-environment-monitoring",
        "templateType": "overview",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0a1521" },
        "items": [
          {
            "id": "power-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "配电与环境监控", "subtitle": "电压 / 能耗 / 温湿度 / 告警联动", "sectionTag": "SCENARIO-05" },
            "bindingModels": [
              { "id": "bind-power-header-title", "sourceType": "tag", "sourceRef": "power_header_payload", "sourcePath": "value.title", "targetProperty": "title", "enabled": true, "options": { "fallback": "配电与环境监控", "valueType": "string" } },
              { "id": "bind-power-header-subtitle", "sourceType": "tag", "sourceRef": "power_header_payload", "sourcePath": "value.subtitle", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "电压 / 能耗 / 温湿度 / 告警联动", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-voltage-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 300, "height": 148,
            "properties": { "title": "母线电压", "value": "10.5", "unit": "kV" },
            "bindingModels": [
              { "id": "bind-power-voltage", "sourceType": "tag", "sourceRef": "power_voltage_kv", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 10.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-load-card",
            "type": "IndustrialMetricCard",
            "x": 396, "y": 176, "width": 300, "height": 148,
            "properties": { "title": "系统负荷", "value": "1462", "unit": "kW" },
            "bindingModels": [
              { "id": "bind-power-load", "sourceType": "tag", "sourceRef": "power_load_kw", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1462.0, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-temp-labeled",
            "type": "IndustrialLabeledValue",
            "x": 720, "y": 204, "width": 280, "height": 66,
            "properties": { "label": "柜内温度", "value": "--", "unit": "℃", "status": "normal", "emphasis": true },
            "bindingModels": [
              { "id": "bind-power-temp", "sourceType": "tag", "sourceRef": "power_temperature", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 26.8, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-humidity-labeled",
            "type": "IndustrialLabeledValue",
            "x": 720, "y": 286, "width": 280, "height": 66,
            "properties": { "label": "湿度", "value": "--", "unit": "%", "status": "normal", "emphasis": false },
            "bindingModels": [
              { "id": "bind-power-humidity", "sourceType": "tag", "sourceRef": "power_humidity", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 57.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-action-entry",
            "type": "IndustrialActionEntry",
            "x": 1040, "y": 204, "width": 300, "height": 104,
            "properties": {
              "label": "确认环境告警",
              "hint": "写入确认标签",
              "statusText": "待确认",
              "actionId": "power-ack-action",
              "actionName": "power_ack",
              "disabled": false
            },
            "bindingModels": [
              { "id": "bind-power-command-state", "sourceType": "tag", "sourceRef": "power_command_state", "sourcePath": "value", "targetProperty": "statusText", "enabled": true, "options": { "fallback": "待确认", "valueType": "string" } }
            ],
            "actionModels": [
              { "id": "action-power-entry-ack", "type": "writeTag", "title": "确认环境告警", "trigger": "actionTriggered", "enabled": true, "parameters": { "tag": "power_ack", "value": "已确认" } },
              { "id": "action-power-entry-state", "type": "writeTag", "title": "更新动作状态", "trigger": "actionTriggered", "enabled": true, "parameters": { "tag": "power_command_state", "value": "已确认" } }
            ]
          },
          {
            "id": "power-status-card",
            "type": "IndustrialStatusCard",
            "x": 1040, "y": 328, "width": 300, "height": 148,
            "properties": { "title": "配电状态", "value": "主配电柜运行" },
            "bindingModels": [
              { "id": "bind-power-status", "sourceType": "tag", "sourceRef": "power_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "主配电柜运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 392, "width": 920, "height": 254,
            "properties": { "title": "环境告警" },
            "bindingModels": [
              { "id": "bind-power-alarms", "sourceType": "tag", "sourceRef": "power_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "power-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 672, "width": 1260, "height": 172,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-power-summary", "sourceType": "tag", "sourceRef": "power_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-power-open-overview", "type": "switchPage", "title": "返回总览", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-overview" } }
            ]
          }
        ]
      }
    ]
  }
}
