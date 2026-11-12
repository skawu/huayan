{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "coal-mining-drainage-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "drainage-monitoring",
    "description": "煤矿排水监控 - MD 型多级离心泵排水系统监控，覆盖水仓水位、泵组流量压力电流、振动与轴承温度，支持自动启停与轮值调度",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "coal-mining-drainage-monitoring",
    "name": "煤矿排水监控系统",
    "entryPageId": "page-drainage-overview",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "theme": {
      "designerTarget": "SCADARuntime",
      "designerThemeIndex": 0
    },
    "tags": [
      {
        "name": "sump_water_level",
        "dataType": "double",
        "value": 5.2
      },
      {
        "name": "pump1_flow",
        "dataType": "double",
        "value": 280.0
      },
      {
        "name": "pump1_pressure",
        "dataType": "double",
        "value": 4.8
      },
      {
        "name": "pump1_current",
        "dataType": "double",
        "value": 185.0
      },
      {
        "name": "pump1_status",
        "dataType": "string",
        "value": "运行"
      },
      {
        "name": "pump2_status",
        "dataType": "string",
        "value": "备用"
      },
      {
        "name": "pump1_vibration",
        "dataType": "double",
        "value": 2.5
      },
      {
        "name": "cumulative_discharge",
        "dataType": "double",
        "value": 12500.0
      },
      {
        "name": "pump_efficiency",
        "dataType": "double",
        "value": 82.3
      }
    ],
    "pages": [
      {
        "id": "page-drainage-overview",
        "title": "P0-01 排水监控总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0f1a2a"
        },
        "items": [
          {
            "id": "drain-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "煤矿排水监控系统",
              "subtitle": "MD 型多级离心泵 · 水仓 · 沉淀池 · 管路阀门",
              "sectionTag": "排水监控"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "drain-level-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "水仓水位",
              "value": "5.2",
              "unit": "m",
              "status": "normal",
              "threshold": 9.0
            },
            "bindingModels": [
              {
                "id": "bind-level",
                "sourceType": "tag",
                "sourceRef": "sump_water_level",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-pump1-flow-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "1号泵流量",
              "value": "280",
              "unit": "m³/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pump1-flow",
                "sourceType": "tag",
                "sourceRef": "pump1_flow",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-pump1-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "1号泵出水压力",
              "value": "4.8",
              "unit": "MPa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pump1-pressure",
                "sourceType": "tag",
                "sourceRef": "pump1_pressure",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-pump1-current-card",
            "type": "IndustrialMetricCard",
            "x": 1090,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "1号泵电机电流",
              "value": "185",
              "unit": "A",
              "status": "normal",
              "threshold": 250.0
            },
            "bindingModels": [
              {
                "id": "bind-pump1-current",
                "sourceType": "tag",
                "sourceRef": "pump1_current",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-pump1-status-card",
            "type": "IndustrialStatusCard",
            "x": 1440,
            "y": 130,
            "width": 420,
            "height": 180,
            "properties": {
              "title": "1号排水泵",
              "value": "运行",
              "statusText": "MD 型多级离心泵 · 工频运行",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pump1-status",
                "sourceType": "tag",
                "sourceRef": "pump1_status",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-pump2-status-card",
            "type": "IndustrialStatusCard",
            "x": 40,
            "y": 350,
            "width": 420,
            "height": 180,
            "properties": {
              "title": "2号排水泵",
              "value": "备用",
              "statusText": "MD 型多级离心泵 · 热备待投",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pump2-status",
                "sourceType": "tag",
                "sourceRef": "pump2_status",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-pump1-vibration-card",
            "type": "IndustrialMetricCard",
            "x": 490,
            "y": 350,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "1号泵振动",
              "value": "2.5",
              "unit": "mm/s",
              "status": "normal",
              "threshold": 7.0
            },
            "bindingModels": [
              {
                "id": "bind-pump1-vibration",
                "sourceType": "tag",
                "sourceRef": "pump1_vibration",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-efficiency-card",
            "type": "IndustrialMetricCard",
            "x": 840,
            "y": 350,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "泵组运行效率",
              "value": "82.3",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-efficiency",
                "sourceType": "tag",
                "sourceRef": "pump_efficiency",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-cumulative-card",
            "type": "IndustrialLabeledValue",
            "x": 1190,
            "y": 350,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "累计排水量 (本班次)",
              "value": "12500",
              "unit": "m³"
            },
            "bindingModels": [
              {
                "id": "bind-cumulative",
                "sourceType": "tag",
                "sourceRef": "cumulative_discharge",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "drain-action-start",
            "type": "IndustrialActionEntry",
            "x": 1560,
            "y": 360,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "启动2号泵",
              "actionId": "start-pump2",
              "actionName": "启动"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-start-pump2",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "pump2_status",
                "value": "运行"
              }
            ]
          },
          {
            "id": "drain-action-stop",
            "type": "IndustrialActionEntry",
            "x": 1560,
            "y": 450,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "停止1号泵",
              "actionId": "stop-pump1",
              "actionName": "停止"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-stop-pump1",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "pump1_status",
                "value": "停止"
              }
            ]
          },
          {
            "id": "drain-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 570,
            "width": 1100,
            "height": 380,
            "properties": {
              "title": "排水报警记录"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-pump-detail",
        "title": "P0-02 1号泵详细监控",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0f1a2a"
        },
        "items": [
          {
            "id": "pump-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "1号排水泵详细监控",
              "subtitle": "MD 型多级离心泵 · 运行参数 · 振动 · 效率 · 趋势",
              "sectionTag": "泵详情"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "pump-detail-flow-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "流量",
              "value": "280",
              "unit": "m³/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-detail-flow",
                "sourceType": "tag",
                "sourceRef": "pump1_flow",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-detail-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "出水压力",
              "value": "4.8",
              "unit": "MPa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-detail-pressure",
                "sourceType": "tag",
                "sourceRef": "pump1_pressure",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-detail-current-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "电机电流",
              "value": "185",
              "unit": "A",
              "status": "normal",
              "threshold": 250.0
            },
            "bindingModels": [
              {
                "id": "bind-detail-current",
                "sourceType": "tag",
                "sourceRef": "pump1_current",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-detail-vibration-card",
            "type": "IndustrialMetricCard",
            "x": 1090,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "泵体振动",
              "value": "2.5",
              "unit": "mm/s",
              "status": "normal",
              "threshold": 7.0
            },
            "bindingModels": [
              {
                "id": "bind-detail-vibration",
                "sourceType": "tag",
                "sourceRef": "pump1_vibration",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-detail-efficiency-card",
            "type": "IndustrialMetricCard",
            "x": 1440,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "运行效率",
              "value": "82.3",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-detail-efficiency",
                "sourceType": "tag",
                "sourceRef": "pump_efficiency",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "double"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "pump-detail-trend-1",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 370,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "流量与压力趋势 (24h)",
              "unit": "m³/h / MPa"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "pump-detail-trend-2",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 370,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "电流与振动趋势 (24h)",
              "unit": "A / mm/s"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "pump-detail-summary",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 830,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "1号泵运行摘要",
              "value": "流量 280 m³/h · 压力 4.8 MPa · 电流 185 A · 效率 82.3%",
              "statusText": "运行正常"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
