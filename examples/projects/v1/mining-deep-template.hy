{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "mining-deep-template",
    "name": "煤矿安全监控系统",
    "schemaVersion": "1.0.0",
    "entryPageId": "page-gas-monitor",
    "designResolution": {
      "width": 2200,
      "height": 1080
    },
    "theme": {
      "designerTarget": "SCADARuntime",
      "designerThemeIndex": 0
    },
    "tags": [
      {
        "name": "gas_concentration_1",
        "dataType": "double",
        "value": 0.35
      },
      {
        "name": "gas_concentration_2",
        "dataType": "double",
        "value": 0.28
      },
      {
        "name": "gas_concentration_3",
        "dataType": "double",
        "value": 0.52
      },
      {
        "name": "gas_concentration_4",
        "dataType": "double",
        "value": 0.18
      },
      {
        "name": "gas_threshold_alarm",
        "dataType": "double",
        "value": 0.75
      },
      {
        "name": "gas_threshold_warning",
        "dataType": "double",
        "value": 0.5
      },
      {
        "name": "ventilation_fan_speed",
        "dataType": "double",
        "value": 1480.0
      },
      {
        "name": "ventilation_airflow",
        "dataType": "double",
        "value": 3250.0
      },
      {
        "name": "drainage_pump_pressure",
        "dataType": "double",
        "value": 0.62
      },
      {
        "name": "drainage_water_level",
        "dataType": "double",
        "value": 3.8
      },
      {
        "name": "personnel_underground",
        "dataType": "int",
        "value": 42
      },
      {
        "name": "equipment_health_score",
        "dataType": "double",
        "value": 87.5
      },
      {
        "name": "main_conveyor_speed",
        "dataType": "double",
        "value": 2.5
      },
      {
        "name": "main_conveyor_load",
        "dataType": "double",
        "value": 72.0
      },
      {
        "name": "mine_status",
        "dataType": "string",
        "value": "正常生产"
      },
      {
        "name": "gas_alert_active",
        "dataType": "string",
        "value": "正常"
      }
    ],
    "pages": [
      {
        "id": "page-gas-monitor",
        "title": "P0-01 瓦斯监控总览",
        "templateType": "overview",
        "width": 2200,
        "height": 1080,
        "background": {
          "color": "#08111a"
        },
        "items": [
          {
            "id": "gas-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 2200,
            "height": 90,
            "properties": {
              "title": "煤矿瓦斯安全监控系统",
              "subtitle": "华颜 V1 煤矿行业深度模板",
              "sectionTag": "实时监控"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "gas-card-sensor1",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 120,
            "width": 340,
            "height": 180,
            "properties": {
              "title": "1号传感器",
              "value": "0.35",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gas1",
                "sourceType": "tag",
                "sourceRef": "gas_concentration_1",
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
            "id": "gas-card-sensor2",
            "type": "IndustrialMetricCard",
            "x": 410,
            "y": 120,
            "width": 340,
            "height": 180,
            "properties": {
              "title": "2号传感器",
              "value": "0.28",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gas2",
                "sourceType": "tag",
                "sourceRef": "gas_concentration_2",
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
            "id": "gas-card-sensor3",
            "type": "IndustrialMetricCard",
            "x": 780,
            "y": 120,
            "width": 340,
            "height": 180,
            "properties": {
              "title": "3号传感器",
              "value": "0.52",
              "unit": "%CH₄",
              "status": "warning"
            },
            "bindingModels": [
              {
                "id": "bind-gas3",
                "sourceType": "tag",
                "sourceRef": "gas_concentration_3",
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
            "id": "gas-card-sensor4",
            "type": "IndustrialMetricCard",
            "x": 1150,
            "y": 120,
            "width": 340,
            "height": 180,
            "properties": {
              "title": "4号传感器",
              "value": "0.18",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gas4",
                "sourceType": "tag",
                "sourceRef": "gas_concentration_4",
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
            "id": "gas-alert-entry",
            "type": "IndustrialActionEntry",
            "x": 1560,
            "y": 140,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "瓦斯预警",
              "actionId": "gas-alert",
              "actionName": "触发报警"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-gasalert",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "gas_alert_active",
                "value": "预警中"
              }
            ]
          },
          {
            "id": "gas-threshold-card",
            "type": "IndustrialStatusCard",
            "x": 40,
            "y": 340,
            "width": 520,
            "height": 160,
            "properties": {
              "title": "报警阈值",
              "value": "0.75% CH₄",
              "statusText": "阈值状态",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gas-threshold",
                "sourceType": "tag",
                "sourceRef": "gas_threshold_alarm",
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
            "id": "gas-warning-card",
            "type": "IndustrialStatusCard",
            "x": 590,
            "y": 340,
            "width": 520,
            "height": 160,
            "properties": {
              "title": "警告阈值",
              "value": "0.50% CH₄",
              "statusText": "阈值状态",
              "status": "warning"
            },
            "bindingModels": [
              {
                "id": "bind-gas-warning",
                "sourceType": "tag",
                "sourceRef": "gas_threshold_warning",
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
            "id": "gas-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 540,
            "width": 1070,
            "height": 400,
            "properties": {
              "title": "瓦斯报警记录"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-equipment",
        "title": "P0-02 设备与通风监控",
        "templateType": "process-p0",
        "width": 2200,
        "height": 1080,
        "background": {
          "color": "#08111a"
        },
        "items": [
          {
            "id": "equip-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 2200,
            "height": 90,
            "properties": {
              "title": "设备与通风监控",
              "subtitle": "主要设备运行参数",
              "sectionTag": "设备状态"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "vent-fan-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "主通风机转速",
              "value": "1480",
              "unit": "RPM",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-vent-fan",
                "sourceType": "tag",
                "sourceRef": "ventilation_fan_speed",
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
            "id": "vent-airflow-card",
            "type": "IndustrialMetricCard",
            "x": 490,
            "y": 130,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "巷道风量",
              "value": "3250",
              "unit": "m³/min",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-vent-airflow",
                "sourceType": "tag",
                "sourceRef": "ventilation_airflow",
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
            "id": "drain-pump-card",
            "type": "IndustrialMetricCard",
            "x": 940,
            "y": 130,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "排水泵压力",
              "value": "0.62",
              "unit": "MPa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-drain-pump",
                "sourceType": "tag",
                "sourceRef": "drainage_pump_pressure",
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
            "id": "drain-level-card",
            "type": "IndustrialLabeledValue",
            "x": 1390,
            "y": 130,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "水仓水位",
              "value": "3.8",
              "unit": "m"
            },
            "bindingModels": [
              {
                "id": "bind-drain-level",
                "sourceType": "tag",
                "sourceRef": "drainage_water_level",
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
            "id": "personnel-card",
            "type": "IndustrialLabeledValue",
            "x": 40,
            "y": 370,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "井下人员",
              "value": "42",
              "unit": "人"
            },
            "bindingModels": [
              {
                "id": "bind-personnel",
                "sourceType": "tag",
                "sourceRef": "personnel_underground",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "int"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "health-card",
            "type": "IndustrialMetricCard",
            "x": 410,
            "y": 370,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "设备健康评分",
              "value": "87.5",
              "unit": "分",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-health",
                "sourceType": "tag",
                "sourceRef": "equipment_health_score",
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
            "id": "conveyor-card",
            "type": "IndustrialMetricCard",
            "x": 860,
            "y": 370,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "主运输带速",
              "value": "2.5",
              "unit": "m/s",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-conveyor-speed",
                "sourceType": "tag",
                "sourceRef": "main_conveyor_speed",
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
            "id": "conveyor-load-card",
            "type": "IndustrialMetricCard",
            "x": 1310,
            "y": 370,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "主运输负载",
              "value": "72.0",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-conveyor-load",
                "sourceType": "tag",
                "sourceRef": "main_conveyor_load",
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
            "id": "gas-alert-entry-2",
            "type": "IndustrialActionEntry",
            "x": 1740,
            "y": 370,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "紧急报警",
              "actionId": "emergency-alert",
              "actionName": "触发紧急报警"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-emergency",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "gas_alert_active",
                "value": "紧急"
              }
            ]
          },
          {
            "id": "mine-status-summary",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 620,
            "width": 1200,
            "height": 80,
            "properties": {
              "title": "矿井状态",
              "value": "正常生产",
              "statusText": "运行中"
            },
            "bindingModels": [
              {
                "id": "bind-mine-status",
                "sourceType": "tag",
                "sourceRef": "mine_status",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-gas-trend",
        "title": "P0-03 瓦斯趋势分析",
        "templateType": "detail",
        "width": 2200,
        "height": 1080,
        "background": {
          "color": "#08111a"
        },
        "items": [
          {
            "id": "trend-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 2200,
            "height": 90,
            "properties": {
              "title": "瓦斯浓度趋势分析",
              "subtitle": "各传感器历史曲线",
              "sectionTag": "趋势分析"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "trend-panel-1",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 130,
            "width": 1000,
            "height": 500,
            "properties": {
              "title": "1-2号传感器浓度趋势"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "trend-panel-2",
            "type": "HyIndustrialTrendPanel",
            "x": 1080,
            "y": 130,
            "width": 1000,
            "height": 500,
            "properties": {
              "title": "3-4号传感器浓度趋势"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "trend-action",
            "type": "IndustrialActionEntry",
            "x": 40,
            "y": 670,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "确认报警",
              "actionId": "ack-alert",
              "actionName": "确认报警"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-ack",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "gas_alert_active",
                "value": "正常"
              }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {}
}