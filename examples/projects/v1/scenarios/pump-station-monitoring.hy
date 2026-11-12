{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "pump-station-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "water-pump-station",
    "description": "泵站压力、流量与告警联动监控场景",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-pump-station-monitoring",
    "name": "泵站监控",
    "entryPageId": "page-pump",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "tags": [
      {
        "name": "pump_header_payload",
        "dataType": "object",
        "value": {
          "title": "泵站运行监控",
          "subtitle": "压力 / 流量 / 设备状态"
        }
      },
      { "name": "pump_flow_rate", "dataType": "double", "value": 428.5 },
      { "name": "pump_pressure", "dataType": "double", "value": 1.62 },
      { "name": "pump_efficiency", "dataType": "double", "value": 94.1 },
      { "name": "pump_state", "dataType": "string", "value": "主泵运行" },
      { "name": "pump_state_subtitle", "dataType": "string", "value": "备用泵待命" },
      { "name": "pump_state_severity", "dataType": "string", "value": "normal" },
      { "name": "pump_command_state", "dataType": "string", "value": "待确认" },
      { "name": "pump_ack", "dataType": "string", "value": "待确认" },
      { "name": "pump_alarm_rows", "dataType": "array", "value": [
        { "time": "10:22", "tag": "P-01", "message": "出口压力波动偏高", "state": "alarm" },
        { "time": "10:25", "tag": "P-02", "message": "备用泵待命中", "state": "normal" }
      ] },
      { "name": "pump_summary_items", "dataType": "array", "value": [
        { "title": "流量", "description": "当前 428.5 m3/h", "tone": "#4eb2ff" },
        { "title": "压力", "description": "出口 1.62 MPa", "tone": "#20c997" },
        { "title": "效率", "description": "当前 94.1%", "tone": "#ffb347" }
      ] }
    ],
    "pages": [
      {
        "id": "page-pump",
        "title": "泵站监控页",
        "role": "pump-station-monitoring",
        "templateType": "overview",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#08111b" },
        "items": [
          {
            "id": "pump-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48,
            "y": 36,
            "width": 1824,
            "height": 96,
            "properties": {
              "title": "泵站运行监控",
              "subtitle": "压力 / 流量 / 设备状态",
              "sectionTag": "SCENARIO-02"
            },
            "bindingModels": [
              {
                "id": "bind-pump-header-title",
                "sourceType": "tag",
                "sourceRef": "pump_header_payload",
                "sourcePath": "value.title",
                "targetProperty": "title",
                "enabled": true,
                "options": { "fallback": "泵站运行监控", "valueType": "string" }
              },
              {
                "id": "bind-pump-header-subtitle",
                "sourceType": "tag",
                "sourceRef": "pump_header_payload",
                "sourcePath": "value.subtitle",
                "targetProperty": "subtitle",
                "enabled": true,
                "options": { "fallback": "压力 / 流量 / 设备状态", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-flow-card",
            "type": "IndustrialMetricCard",
            "x": 72,
            "y": 176,
            "width": 300,
            "height": 148,
            "properties": {
              "title": "瞬时流量",
              "value": "428.5",
              "unit": "m3/h",
              "status": "normal",
              "trend": "平稳",
              "emphasis": true
            },
            "bindingModels": [
              {
                "id": "bind-pump-flow",
                "sourceType": "tag",
                "sourceRef": "pump_flow_rate",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 428.5, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 396,
            "y": 176,
            "width": 300,
            "height": 148,
            "properties": {
              "title": "出口压力",
              "value": "1.62",
              "unit": "MPa",
              "status": "warning",
              "trend": "轻微波动",
              "emphasis": false
            },
            "bindingModels": [
              {
                "id": "bind-pump-pressure",
                "sourceType": "tag",
                "sourceRef": "pump_pressure",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 1.62, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-state-card",
            "type": "IndustrialStatusCard",
            "x": 720,
            "y": 176,
            "width": 300,
            "height": 148,
            "properties": {
              "title": "泵组状态",
              "status": "主泵运行",
              "subtitle": "备用泵待命",
              "severity": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pump-status",
                "sourceType": "tag",
                "sourceRef": "pump_state",
                "sourcePath": "value",
                "targetProperty": "status",
                "enabled": true,
                "options": { "fallback": "主泵运行", "valueType": "string" }
              },
              {
                "id": "bind-pump-status-subtitle",
                "sourceType": "tag",
                "sourceRef": "pump_state_subtitle",
                "sourcePath": "value",
                "targetProperty": "subtitle",
                "enabled": true,
                "options": { "fallback": "备用泵待命", "valueType": "string" }
              },
              {
                "id": "bind-pump-status-severity",
                "sourceType": "tag",
                "sourceRef": "pump_state_severity",
                "sourcePath": "value",
                "targetProperty": "severity",
                "enabled": true,
                "options": { "fallback": "normal", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-pressure-labeled",
            "type": "IndustrialLabeledValue",
            "x": 1044,
            "y": 206,
            "width": 300,
            "height": 66,
            "properties": {
              "label": "压力快照",
              "value": "--",
              "unit": "MPa",
              "status": "normal",
              "emphasis": true
            },
            "bindingModels": [
              {
                "id": "bind-pump-pressure-labeled",
                "sourceType": "tag",
                "sourceRef": "pump_pressure",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 1.62, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-action-entry",
            "type": "IndustrialActionEntry",
            "x": 1044,
            "y": 280,
            "width": 300,
            "height": 104,
            "properties": {
              "label": "确认泵站告警",
              "hint": "写入确认标签",
              "statusText": "待确认",
              "actionId": "pump-ack-action",
              "actionName": "pump_ack",
              "disabled": false
            },
            "bindingModels": [
              {
                "id": "bind-pump-command-state",
                "sourceType": "tag",
                "sourceRef": "pump_command_state",
                "sourcePath": "value",
                "targetProperty": "statusText",
                "enabled": true,
                "options": { "fallback": "待确认", "valueType": "string" }
              }
            ],
            "actionModels": [
              {
                "id": "action-pump-entry-ack",
                "type": "writeTag",
                "title": "确认泵站告警",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "pump_ack", "value": "已确认" }
              },
              {
                "id": "action-pump-entry-state",
                "type": "writeTag",
                "title": "更新动作状态",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "pump_command_state", "value": "已确认" }
              }
            ]
          },
          {
            "id": "pump-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72,
            "y": 356,
            "width": 920,
            "height": 270,
            "properties": { "title": "泵站告警" },
            "bindingModels": [
              {
                "id": "bind-pump-alarms",
                "sourceType": "tag",
                "sourceRef": "pump_alarm_rows",
                "sourcePath": "value",
                "targetProperty": "rows",
                "enabled": true,
                "options": { "fallback": [], "valueType": "array" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72,
            "y": 664,
            "width": 1260,
            "height": 180,
            "properties": { "items": [] },
            "bindingModels": [
              {
                "id": "bind-pump-summary",
                "sourceType": "tag",
                "sourceRef": "pump_summary_items",
                "sourcePath": "value",
                "targetProperty": "items",
                "enabled": true,
                "options": { "fallback": [], "valueType": "array" }
              }
            ],
            "actionModels": [
              {
                "id": "action-pump-open-overview",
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
