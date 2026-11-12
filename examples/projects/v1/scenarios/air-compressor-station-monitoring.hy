{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "air-compressor-station-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "air-compressor-station",
    "description": "压缩机组状态、压力、温度、能耗与告警监控场景",
    "productVersion": "V1.1.0.0"
  },
  "project": {
    "projectId": "scenario-air-compressor-station-monitoring",
    "name": "空压站监控",
    "entryPageId": "page-compressor",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "tags": [
      {
        "name": "compressor_header_payload",
        "dataType": "object",
        "value": {
          "title": "空压站运行监控",
          "subtitle": "压力 / 温度 / 能耗 / 设备状态"
        }
      },
      { "name": "main_pressure_bar", "dataType": "double", "value": 7.2 },
      { "name": "outlet_temperature_c", "dataType": "double", "value": 68.5 },
      { "name": "tank_pressure_bar", "dataType": "double", "value": 6.8 },
      { "name": "compressor_status", "dataType": "string", "value": "1号机运行" },
      { "name": "compressor_status_subtitle", "dataType": "string", "value": "2号机待命" },
      { "name": "compressor_status_severity", "dataType": "string", "value": "normal" },
      { "name": "dryer_status", "dataType": "string", "value": "运行正常" },
      { "name": "compressor_runtime_hours", "dataType": "double", "value": 12480 },
      { "name": "compressor_energy_kwh", "dataType": "double", "value": 326.4 },
      { "name": "compressor_command_state", "dataType": "string", "value": "待确认" },
      { "name": "compressor_ack", "dataType": "string", "value": "待确认" },
      { "name": "compressor_alarm_rows", "dataType": "array", "value": [
        { "time": "09:15", "tag": "C-01", "message": "出口温度偏高", "state": "alarm" },
        { "time": "09:22", "tag": "C-01", "message": "油过滤器压差大", "state": "warning" },
        { "time": "09:30", "tag": "DRY-01", "message": "干燥机露点偏高", "state": "warning" }
      ] },
      { "name": "compressor_summary_items", "dataType": "array", "value": [
        { "title": "主管压力", "description": "当前 7.2 bar", "tone": "#20c997" },
        { "title": "出口温度", "description": "当前 68.5C", "tone": "#ffb347" },
        { "title": "日能耗", "description": "今日 326.4 kWh", "tone": "#4eb2ff" }
      ] }
    ],
    "pages": [
      {
        "id": "page-compressor",
        "title": "空压站监控页",
        "role": "air-compressor-station-monitoring",
        "templateType": "overview",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0a1219" },
        "items": [
          {
            "id": "compressor-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48,
            "y": 36,
            "width": 1824,
            "height": 96,
            "properties": {
              "title": "空压站运行监控",
              "subtitle": "压力 / 温度 / 能耗 / 设备状态",
              "sectionTag": "SCENARIO-06"
            },
            "bindingModels": [
              {
                "id": "bind-compressor-header-title",
                "sourceType": "tag",
                "sourceRef": "compressor_header_payload",
                "sourcePath": "value.title",
                "targetProperty": "title",
                "enabled": true,
                "options": { "fallback": "空压站运行监控", "valueType": "string" }
              },
              {
                "id": "bind-compressor-header-subtitle",
                "sourceType": "tag",
                "sourceRef": "compressor_header_payload",
                "sourcePath": "value.subtitle",
                "targetProperty": "subtitle",
                "enabled": true,
                "options": { "fallback": "压力 / 温度 / 能耗 / 设备状态", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 72,
            "y": 176,
            "width": 280,
            "height": 148,
            "properties": {
              "title": "主管压力",
              "value": "7.2",
              "unit": "bar",
              "status": "normal",
              "trend": "稳定",
              "emphasis": true
            },
            "bindingModels": [
              {
                "id": "bind-compressor-pressure",
                "sourceType": "tag",
                "sourceRef": "main_pressure_bar",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 7.2, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-temp-card",
            "type": "IndustrialMetricCard",
            "x": 376,
            "y": 176,
            "width": 280,
            "height": 148,
            "properties": {
              "title": "出口温度",
              "value": "68.5",
              "unit": "°C",
              "status": "warning",
              "trend": "缓慢上升",
              "emphasis": false
            },
            "bindingModels": [
              {
                "id": "bind-compressor-temp",
                "sourceType": "tag",
                "sourceRef": "outlet_temperature_c",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 68.5, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-tank-card",
            "type": "IndustrialMetricCard",
            "x": 680,
            "y": 176,
            "width": 280,
            "height": 148,
            "properties": {
              "title": "储气罐压力",
              "value": "6.8",
              "unit": "bar",
              "status": "normal",
              "trend": "稳定",
              "emphasis": false
            },
            "bindingModels": [
              {
                "id": "bind-compressor-tank",
                "sourceType": "tag",
                "sourceRef": "tank_pressure_bar",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 6.8, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-energy-card",
            "type": "IndustrialMetricCard",
            "x": 984,
            "y": 176,
            "width": 280,
            "height": 148,
            "properties": {
              "title": "今日能耗",
              "value": "326.4",
              "unit": "kWh",
              "status": "normal",
              "trend": "较昨日 -2.1%",
              "emphasis": false
            },
            "bindingModels": [
              {
                "id": "bind-compressor-energy",
                "sourceType": "tag",
                "sourceRef": "compressor_energy_kwh",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 326.4, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-status-card",
            "type": "IndustrialStatusCard",
            "x": 72,
            "y": 356,
            "width": 280,
            "height": 148,
            "properties": {
              "title": "压缩机状态",
              "status": "1号机运行",
              "subtitle": "2号机待命",
              "severity": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-compressor-status",
                "sourceType": "tag",
                "sourceRef": "compressor_status",
                "sourcePath": "value",
                "targetProperty": "status",
                "enabled": true,
                "options": { "fallback": "1号机运行", "valueType": "string" }
              },
              {
                "id": "bind-compressor-status-subtitle",
                "sourceType": "tag",
                "sourceRef": "compressor_status_subtitle",
                "sourcePath": "value",
                "targetProperty": "subtitle",
                "enabled": true,
                "options": { "fallback": "2号机待命", "valueType": "string" }
              },
              {
                "id": "bind-compressor-status-severity",
                "sourceType": "tag",
                "sourceRef": "compressor_status_severity",
                "sourcePath": "value",
                "targetProperty": "severity",
                "enabled": true,
                "options": { "fallback": "normal", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-runtime-labeled",
            "type": "IndustrialLabeledValue",
            "x": 376,
            "y": 356,
            "width": 280,
            "height": 66,
            "properties": {
              "label": "累计运行",
              "value": "12480",
              "unit": "h",
              "status": "normal",
              "emphasis": true
            },
            "bindingModels": [
              {
                "id": "bind-compressor-runtime",
                "sourceType": "tag",
                "sourceRef": "compressor_runtime_hours",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": 12480, "valueType": "number" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-dryer-labeled",
            "type": "IndustrialLabeledValue",
            "x": 376,
            "y": 438,
            "width": 280,
            "height": 66,
            "properties": {
              "label": "干燥机",
              "value": "运行正常",
              "unit": "",
              "status": "normal",
              "emphasis": false
            },
            "bindingModels": [
              {
                "id": "bind-compressor-dryer",
                "sourceType": "tag",
                "sourceRef": "dryer_status",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": { "fallback": "运行正常", "valueType": "string" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-action-entry",
            "type": "IndustrialActionEntry",
            "x": 680,
            "y": 356,
            "width": 280,
            "height": 148,
            "properties": {
              "label": "空压站控制",
              "hint": "启停 / 复位 / 切换备用机",
              "statusText": "待确认",
              "actionId": "compressor-control-action",
              "actionName": "compressor_ack",
              "disabled": false
            },
            "bindingModels": [
              {
                "id": "bind-compressor-command-state",
                "sourceType": "tag",
                "sourceRef": "compressor_command_state",
                "sourcePath": "value",
                "targetProperty": "statusText",
                "enabled": true,
                "options": { "fallback": "待确认", "valueType": "string" }
              }
            ],
            "actionModels": [
              {
                "id": "action-compressor-ack",
                "type": "writeTag",
                "title": "确认空压站操作",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "compressor_ack", "value": "已确认" }
              },
              {
                "id": "action-compressor-state-update",
                "type": "writeTag",
                "title": "更新控制状态",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "compressor_command_state", "value": "已确认" }
              },
              {
                "id": "action-compressor-toggle-standby",
                "type": "writeTag",
                "title": "切换备用机",
                "trigger": "actionTriggered",
                "enabled": true,
                "parameters": { "tag": "compressor_status", "value": "2号机运行" }
              }
            ]
          },
          {
            "id": "compressor-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72,
            "y": 540,
            "width": 888,
            "height": 270,
            "properties": { "title": "空压站告警" },
            "bindingModels": [
              {
                "id": "bind-compressor-alarms",
                "sourceType": "tag",
                "sourceRef": "compressor_alarm_rows",
                "sourcePath": "value",
                "targetProperty": "rows",
                "enabled": true,
                "options": { "fallback": [], "valueType": "array" }
              }
            ],
            "actionModels": []
          },
          {
            "id": "compressor-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72,
            "y": 840,
            "width": 1260,
            "height": 160,
            "properties": { "items": [] },
            "bindingModels": [
              {
                "id": "bind-compressor-summary",
                "sourceType": "tag",
                "sourceRef": "compressor_summary_items",
                "sourcePath": "value",
                "targetProperty": "items",
                "enabled": true,
                "options": { "fallback": [], "valueType": "array" }
              }
            ],
            "actionModels": [
              {
                "id": "action-compressor-open-overview",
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
