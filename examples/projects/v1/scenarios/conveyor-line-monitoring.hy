{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "conveyor-line-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "conveyor-mainline",
    "description": "输送线主链路、破碎入口与告警联动监控场景",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-conveyor-line-monitoring",
    "name": "输送线监控",
    "entryPageId": "page-conveyor",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "tags": [
      {
        "name": "line_header_payload",
        "dataType": "object",
        "value": {
          "title": "输送线主链路监控",
          "subtitle": "主线速率 / 电机负荷 / 告警复核"
        }
      },
      { "name": "line_status", "dataType": "string", "value": "在线稳定" },
      { "name": "line_rate_tph", "dataType": "double", "value": 860.4 },
      { "name": "line_speed_ms", "dataType": "double", "value": 4.8 },
      { "name": "line_motor_load", "dataType": "double", "value": 71.2 },
      { "name": "line_mode", "dataType": "string", "value": "主线批量运行" },
      { "name": "line_command_state", "dataType": "string", "value": "待确认" },
      { "name": "line_ack", "dataType": "string", "value": "待确认" },
      { "name": "line_alarm_rows", "dataType": "array", "value": [
        { "time": "10:03", "tag": "CV-01", "message": "主线张力波动偏高", "state": "warning" },
        { "time": "10:05", "tag": "CR-01", "message": "破碎入口负荷超阈值", "state": "alarm" }
      ] },
      { "name": "line_summary_items", "dataType": "array", "value": [
        { "title": "主线", "description": "速度 4.8 m/s", "tone": "#4eb2ff" },
        { "title": "负荷", "description": "电机负荷 71.2%", "tone": "#ffb347" },
        { "title": "调度", "description": "Route A 优先", "tone": "#20c997" }
      ] }
    ],
    "pages": [
      {
        "id": "page-conveyor",
        "title": "输送线监控页",
        "role": "conveyor-line-monitoring",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#08131f" },
        "items": [
          {
            "id": "line-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48,
            "y": 36,
            "width": 1824,
            "height": 96,
            "properties": {
              "title": "输送线主链路监控",
              "subtitle": "主线速率 / 电机负荷 / 告警复核",
              "sectionTag": "SCENARIO-01"
            },
            "bindingModels": [
              {
                "id": "bind-line-header-title",
                "sourceType": "tag",
                "sourceRef": "line_header_payload",
                "sourcePath": "value.title",
                "targetProperty": "title",
                "enabled": true,
                "options": { "fallback": "输送线主链路监控", "valueType": "string" }
              },
              {
                "id": "bind-line-header-subtitle",
                "sourceType": "tag",
                "sourceRef": "line_header_payload",
                "sourcePath": "value.subtitle",
                "targetProperty": "subtitle",
                "enabled": true,
                "options": { "fallback": "主线速率 / 电机负荷 / 告警复核", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "line-rate-card",
            "type": "IndustrialMetricCard",
            "x": 72,
            "y": 176,
            "width": 300,
            "height": 148,
            "properties": {
              "title": "瞬时产量",
              "value": "860.4",
              "unit": "t/h",
              "status": "normal",
              "trend": "上升",
              "emphasis": true
            },
            "bindingModels": [
              {
                "id": "bind-line-rate",
                "sourceType": "tag",
                "sourceRef": "line_rate_tph",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 860.4, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "line-speed-card",
            "type": "IndustrialMetricCard",
            "x": 396,
            "y": 176,
            "width": 300,
            "height": 148,
            "properties": {
              "title": "输送速度",
              "value": "4.8",
              "unit": "m/s",
              "status": "normal",
              "trend": "稳定",
              "emphasis": false
            },
            "bindingModels": [
              {
                "id": "bind-line-speed",
                "sourceType": "tag",
                "sourceRef": "line_speed_ms",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 4.8, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "line-status-card",
            "type": "IndustrialStatusCard",
            "x": 720,
            "y": 176,
            "width": 300,
            "height": 148,
            "properties": {
              "title": "主线状态",
              "status": "在线稳定",
              "subtitle": "电机负荷 71.2%",
              "severity": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-line-status",
                "sourceType": "tag",
                "sourceRef": "line_status",
                "sourcePath": "value",
                "targetProperty": "status",
                "enabled": true,
                "options": { "fallback": "在线稳定", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "line-labeled-load",
            "type": "IndustrialLabeledValue",
            "x": 1044,
            "y": 206,
            "width": 300,
            "height": 66,
            "properties": {
              "label": "电机负荷",
              "value": "--",
              "unit": "%",
              "status": "normal",
              "emphasis": true
            },
            "bindingModels": [
              {
                "id": "bind-line-load",
                "sourceType": "tag",
                "sourceRef": "line_motor_load",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 71.2, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "line-action-entry",
            "type": "IndustrialActionEntry",
            "x": 1044,
            "y": 280,
            "width": 300,
            "height": 104,
            "properties": {
              "label": "确认主线告警",
              "hint": "写入确认标签",
              "statusText": "待确认",
              "actionId": "line-ack-action",
              "actionName": "line_ack",
              "disabled": false
            },
            "bindingModels": [
              {
                "id": "bind-line-command-state",
                "sourceType": "tag",
                "sourceRef": "line_command_state",
                "sourcePath": "value",
                "targetProperty": "statusText",
                "enabled": true,
                "options": { "fallback": "待确认", "valueType": "string" }
              }
            ],
            "actionModels": [
              {
                "id": "action-line-entry-ack",
                "type": "writeTag",
                "title": "确认主线告警",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "line_ack", "value": "已确认" }
              },
              {
                "id": "action-line-entry-state",
                "type": "writeTag",
                "title": "更新动作状态",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "line_command_state", "value": "已确认" }
              }
            ]
          },
          {
            "id": "line-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72,
            "y": 356,
            "width": 920,
            "height": 260,
            "properties": { "title": "主线告警" },
            "bindingModels": [
              {
                "id": "bind-line-alarms",
                "sourceType": "tag",
                "sourceRef": "line_alarm_rows",
                "sourcePath": "value",
                "targetProperty": "rows",
                "enabled": true,
                "options": { "fallback": [], "valueType": "array" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "line-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72,
            "y": 652,
            "width": 1260,
            "height": 186,
            "properties": { "items": [] },
            "bindingModels": [
              {
                "id": "bind-line-summary",
                "sourceType": "tag",
                "sourceRef": "line_summary_items",
                "sourcePath": "value",
                "targetProperty": "items",
                "enabled": true,
                "options": { "fallback": [], "valueType": "array" }
              }
            ],
            "actionModels": [
              {
                "id": "action-line-open-overview",
                "type": "switchPage",
                "title": "返回总览",
                "trigger": "openSummary",
                "enabled": true,
                "parameters": { "pageId": "page-overview" }
              }
            ]
          }
        ]
      }
    ]
  }
}
