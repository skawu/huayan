{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "coal-mining-ventilation-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "ventilation-monitoring",
    "description": "煤矿通风监控 - FBCDZ 防爆对旋主通风机运行监测，覆盖风量、风压、风机转速、振动与轴承温度，支持风电瓦斯闭锁（AQ 1029）与风门控制",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "coal-mining-ventilation-monitoring",
    "name": "煤矿通风监控系统",
    "entryPageId": "page-ventilation-overview",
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
        "name": "main_fan_speed",
        "dataType": "double",
        "value": 1480.0
      },
      {
        "name": "main_fan_vibration",
        "dataType": "double",
        "value": 3.2
      },
      {
        "name": "main_fan_bearing_temp",
        "dataType": "double",
        "value": 68.5
      },
      {
        "name": "air_flow",
        "dataType": "double",
        "value": 4500.0
      },
      {
        "name": "return_gas_conc",
        "dataType": "double",
        "value": 0.28
      },
      {
        "name": "wind_pressure",
        "dataType": "double",
        "value": 3200.0
      },
      {
        "name": "local_fan_status",
        "dataType": "string",
        "value": "运行"
      },
      {
        "name": "air_door_position",
        "dataType": "string",
        "value": "全开"
      },
      {
        "name": "fan_bearing_temp_high_alarm",
        "dataType": "string",
        "value": "正常"
      },
      {
        "name": "air_flow_low_alarm",
        "dataType": "string",
        "value": "正常"
      },
      {
        "name": "wind_pressure_drop_alarm",
        "dataType": "string",
        "value": "正常"
      }
    ],
    "pages": [
      {
        "id": "page-ventilation-overview",
        "title": "P0-01 通风监控总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0a1a2a"
        },
        "items": [
          {
            "id": "vent-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "煤矿通风监控系统",
              "subtitle": "FBCDZ 防爆对旋主通风机 · 局扇 · 风门 · 风电瓦斯闭锁",
              "sectionTag": "通风监控"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "vent-fan-speed-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "主通风机转速",
              "value": "1480",
              "unit": "RPM",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-fan-speed",
                "sourceType": "tag",
                "sourceRef": "main_fan_speed",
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
            "id": "vent-fan-vibration-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "主通风机振动",
              "value": "3.2",
              "unit": "mm/s",
              "status": "normal",
              "threshold": 7.0
            },
            "bindingModels": [
              {
                "id": "bind-fan-vibration",
                "sourceType": "tag",
                "sourceRef": "main_fan_vibration",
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
            "id": "vent-fan-temp-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "主通风机轴承温度",
              "value": "68.5",
              "unit": "°C",
              "status": "normal",
              "threshold": 85.0
            },
            "bindingModels": [
              {
                "id": "bind-fan-temp",
                "sourceType": "tag",
                "sourceRef": "main_fan_bearing_temp",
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
            "x": 1090,
            "y": 130,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "巷道风量",
              "value": "4500",
              "unit": "m³/min",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-airflow",
                "sourceType": "tag",
                "sourceRef": "air_flow",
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
            "id": "vent-fan-status-card",
            "type": "IndustrialStatusCard",
            "x": 1440,
            "y": 130,
            "width": 420,
            "height": 180,
            "properties": {
              "title": "主通风机状态",
              "value": "运行",
              "statusText": "FBCDZ №1 工频运行",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-local-fan",
                "sourceType": "tag",
                "sourceRef": "local_fan_status",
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
            "id": "vent-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 350,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "风压",
              "value": "3200",
              "unit": "Pa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pressure",
                "sourceType": "tag",
                "sourceRef": "wind_pressure",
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
            "id": "vent-return-gas-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 350,
            "width": 320,
            "height": 180,
            "properties": {
              "title": "回风巷 CH₄ 浓度",
              "value": "0.28",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-return-gas",
                "sourceType": "tag",
                "sourceRef": "return_gas_conc",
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
            "id": "vent-air-door-card",
            "type": "IndustrialStatusCard",
            "x": 740,
            "y": 350,
            "width": 420,
            "height": 180,
            "properties": {
              "title": "风门位置",
              "value": "全开",
              "statusText": "风门开度 100%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-air-door",
                "sourceType": "tag",
                "sourceRef": "air_door_position",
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
            "id": "vent-interlock-card",
            "type": "IndustrialStatusCard",
            "x": 1190,
            "y": 350,
            "width": 670,
            "height": 180,
            "properties": {
              "title": "风电瓦斯闭锁状态 (AQ 1029)",
              "value": "正常",
              "statusText": "闭锁链路就绪 · 断电器正常",
              "status": "normal"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "vent-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 570,
            "width": 1100,
            "height": 380,
            "properties": {
              "title": "通风报警记录"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "vent-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 970,
            "width": 1820,
            "height": 80,
            "properties": {
              "title": "通风系统摘要",
              "value": "主通风机运行 · 风量 4500 m³/min · 风压 3200 Pa",
              "statusText": "系统正常"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-fan-detail",
        "title": "P0-02 风机详细监控",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0a1a2a"
        },
        "items": [
          {
            "id": "fan-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "主通风机详细监控",
              "subtitle": "FBCDZ 防爆对旋式 · 轴承温度 · 振动 · 电流 · 运行参数",
              "sectionTag": "风机详情"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "fan-speed-detail-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "风机转速",
              "value": "1480",
              "unit": "RPM",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-detail-fan-speed",
                "sourceType": "tag",
                "sourceRef": "main_fan_speed",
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
            "id": "fan-temp-detail-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "轴承温度",
              "value": "68.5",
              "unit": "°C",
              "status": "normal",
              "threshold": 85.0
            },
            "bindingModels": [
              {
                "id": "bind-detail-fan-temp",
                "sourceType": "tag",
                "sourceRef": "main_fan_bearing_temp",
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
            "id": "fan-vibration-detail-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "风机振动",
              "value": "3.2",
              "unit": "mm/s",
              "status": "normal",
              "threshold": 7.0
            },
            "bindingModels": [
              {
                "id": "bind-detail-fan-vibration",
                "sourceType": "tag",
                "sourceRef": "main_fan_vibration",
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
            "id": "fan-airflow-detail-card",
            "type": "IndustrialMetricCard",
            "x": 1090,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "风量",
              "value": "4500",
              "unit": "m³/min",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-detail-airflow",
                "sourceType": "tag",
                "sourceRef": "air_flow",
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
            "id": "fan-pressure-detail-card",
            "type": "IndustrialMetricCard",
            "x": 1440,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "风压",
              "value": "3200",
              "unit": "Pa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-detail-pressure",
                "sourceType": "tag",
                "sourceRef": "wind_pressure",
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
            "id": "fan-trend-1",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 370,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "轴承温度趋势 (24h)",
              "unit": "°C"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "fan-trend-2",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 370,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "风机振动趋势 (24h)",
              "unit": "mm/s"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "fan-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 830,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "风机运行状态",
              "value": "FBCDZ 主通风机工频运行 · 参数正常",
              "statusText": "运行中"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
