{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "coal-mining-gas-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "gas-monitoring",
    "description": "煤矿瓦斯安全监控 - 基于 GJC4 低浓度甲烷传感器，覆盖采掘工作面、回风巷和采空区瓦斯浓度实时监测，支持阈值报警与风电瓦斯闭锁联动",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "coal-mining-gas-monitoring",
    "name": "煤矿瓦斯安全监控系统",
    "entryPageId": "page-gas-monitor",
    "schemaVersion": "1.0.0",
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
        "name": "gas_alert_active",
        "dataType": "string",
        "value": "正常"
      },
      {
        "name": "mine_status",
        "dataType": "string",
        "value": "正常生产"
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
              "subtitle": "GJC4 低浓度甲烷传感器 · 采掘工作面 · 回风巷 · 采空区",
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
              "title": "1号传感器 · 采煤工作面",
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
              "title": "2号传感器 · 掘进工作面",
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
              "title": "3号传感器 · 回风巷",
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
              "title": "4号传感器 · 采空区",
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
            "id": "gas-threshold-alarm-card",
            "type": "IndustrialStatusCard",
            "x": 40,
            "y": 340,
            "width": 520,
            "height": 160,
            "properties": {
              "title": "报警阈值 (AQ 1029-2019)",
              "value": "0.75% CH₄",
              "statusText": "≥0.75% 自动断电闭锁",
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
            "id": "gas-threshold-warning-card",
            "type": "IndustrialStatusCard",
            "x": 590,
            "y": 340,
            "width": 520,
            "height": 160,
            "properties": {
              "title": "警告阈值 (AQ 1029-2019)",
              "value": "0.50% CH₄",
              "statusText": "≥0.5% 声光预警",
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
            "id": "gas-mine-status-card",
            "type": "IndustrialStatusCard",
            "x": 1140,
            "y": 340,
            "width": 520,
            "height": 160,
            "properties": {
              "title": "矿井运行状态",
              "value": "正常生产",
              "statusText": "安全监控运行中",
              "status": "normal"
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
          },
          {
            "id": "gas-action-reset",
            "type": "IndustrialActionEntry",
            "x": 1140,
            "y": 540,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "解除报警",
              "actionId": "reset-alert",
              "actionName": "复位"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-reset",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "gas_alert_active",
                "value": "正常"
              }
            ]
          }
        ]
      },
      {
        "id": "page-equipment",
        "title": "P0-02 设备与通风闭锁",
        "templateType": "process",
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
              "title": "设备与通风闭锁监控",
              "subtitle": "风电瓦斯闭锁链路 · 断电器状态 · 传感器布点",
              "sectionTag": "设备状态"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "equip-card-sensor1",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "采煤工作面 CH₄",
              "value": "0.35",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-equip-gas1",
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
            "id": "equip-card-sensor3",
            "type": "IndustrialMetricCard",
            "x": 490,
            "y": 130,
            "width": 420,
            "height": 200,
            "properties": {
              "title": "回风巷 CH₄",
              "value": "0.52",
              "unit": "%CH₄",
              "status": "warning"
            },
            "bindingModels": [
              {
                "id": "bind-equip-gas3",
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
            "id": "equip-threshold-card",
            "type": "IndustrialStatusCard",
            "x": 940,
            "y": 130,
            "width": 520,
            "height": 200,
            "properties": {
              "title": "断电闭锁状态",
              "value": "正常",
              "statusText": "风电瓦斯闭锁链路就绪",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-equip-threshold",
                "sourceType": "tag",
                "sourceRef": "gas_alert_active",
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
            "id": "equip-action-test",
            "type": "IndustrialActionEntry",
            "x": 1500,
            "y": 150,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "闭锁测试",
              "actionId": "lock-test",
              "actionName": "测试断电"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-lock-test",
                "type": "writeTag",
                "trigger": "onClick",
                "tag": "gas_alert_active",
                "value": "闭锁测试中"
              }
            ]
          },
          {
            "id": "equip-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 370,
            "width": 1660,
            "height": 400,
            "properties": {
              "title": "设备报警与闭锁记录"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "equip-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 800,
            "width": 1660,
            "height": 80,
            "properties": {
              "title": "系统状态摘要",
              "value": "正常生产 · 瓦斯监控运行中",
              "statusText": "系统正常"
            },
            "bindingModels": [
              {
                "id": "bind-equip-summary",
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
              "subtitle": "CH₄ 浓度历史曲线 · 24 小时趋势 · 超限标记",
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
              "title": "1-2号传感器 CH₄ 浓度趋势",
              "unit": "%CH₄"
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
              "title": "3-4号传感器 CH₄ 浓度趋势",
              "unit": "%CH₄"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "trend-threshold-card",
            "type": "IndustrialLabeledValue",
            "x": 40,
            "y": 670,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "报警阈值参考",
              "value": "0.75",
              "unit": "%CH₄"
            },
            "bindingModels": [
              {
                "id": "bind-trend-threshold",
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
            "id": "trend-warning-card",
            "type": "IndustrialLabeledValue",
            "x": 410,
            "y": 670,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "警告阈值参考",
              "value": "0.50",
              "unit": "%CH₄"
            },
            "bindingModels": [
              {
                "id": "bind-trend-warning",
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
            "id": "trend-action-ack",
            "type": "IndustrialActionEntry",
            "x": 780,
            "y": 670,
            "width": 200,
            "height": 64,
            "properties": {
              "title": "确认报警",
              "actionId": "ack-alert",
              "actionName": "确认"
            },
            "bindingModels": [],
            "actionModels": [
              {
                "id": "action-trend-ack",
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
  }
}
