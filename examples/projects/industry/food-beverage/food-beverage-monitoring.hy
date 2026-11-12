{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "food-beverage-production-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "food-beverage-processing",
    "description": "FB-01 食品饮料生产线监控 - 原料乳预处理/杀菌/均质/灌装全流程监控，UHT 杀菌温度 F≤60D 合规，CIP 在线清洗控制，HACCP 关键控制点",
    "productVersion": "V1.0.0.0",
    "standards": ["GB 14881", "HACCP", "ISO 22000", "GB 12693"]
  },
  "project": {
    "projectId": "scenario-fb-01",
    "name": "食品饮料生产线监控系统",
    "entryPageId": "page-production-overview",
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
        "name": "raw_milk_temp",
        "dataType": "double",
        "value": 4.5
      },
      {
        "name": "raw_milk_flow",
        "dataType": "double",
        "value": 25.0
      },
      {
        "name": "pasteurization_temp",
        "dataType": "double",
        "value": 72.5
      },
      {
        "name": "pasteurization_time",
        "dataType": "double",
        "value": 15.0
      },
      {
        "name": "holding_tube_temp",
        "dataType": "double",
        "value": 73.1
      },
      {
        "name": "homogenizer_pressure",
        "dataType": "double",
        "value": 18.5
      },
      {
        "name": "homogenizer_temp",
        "dataType": "double",
        "value": 65.0
      },
      {
        "name": "buffer_tank_level",
        "dataType": "double",
        "value": 68.5
      },
      {
        "name": "filling_line_speed",
        "dataType": "int",
        "value": 180
      },
      {
        "name": "filling_line_status",
        "dataType": "string",
        "value": "运行"
      },
      {
        "name": "cip_temp",
        "dataType": "double",
        "value": 85.0
      },
      {
        "name": "cip_caustic_conc",
        "dataType": "double",
        "value": 1.5
      },
      {
        "name": "cip_phase",
        "dataType": "string",
        "value": "冲洗"
      },
      {
        "name": "product_temp",
        "dataType": "double",
        "value": 6.2
      },
      {
        "name": "ph_raw",
        "dataType": "double",
        "value": 6.75
      },
      {
        "name": "ph_product",
        "dataType": "double",
        "value": 6.52
      },
      {
        "name": "line_alarm_rows",
        "dataType": "array",
        "value": []
      },
      {
        "name": "line_summary_items",
        "dataType": "array",
        "value": []
      }
    ],
    "pages": [
      {
        "id": "page-production-overview",
        "title": "P1-01 生产线工艺总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0d1a2e"
        },
        "items": [
          {
            "id": "fb-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "食品饮料生产线监控系统",
              "subtitle": "原料乳 → 前处理 → UHT 杀菌 → 均质 → 缓冲 → 灌装 → CIP 清洗",
              "sectionTag": "生产总览"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "fb-raw-temp-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "原料乳温度",
              "value": "4.5",
              "unit": "℃",
              "status": "normal",
              "threshold": 7.0
            },
            "bindingModels": [
              {
                "id": "bind-raw-temp",
                "sourceType": "tag",
                "sourceRef": "raw_milk_temp",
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
            "id": "fb-raw-flow-card",
            "type": "IndustrialMetricCard",
            "x": 350,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "原料进料流量",
              "value": "25",
              "unit": "m³/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-raw-flow",
                "sourceType": "tag",
                "sourceRef": "raw_milk_flow",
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
            "id": "fb-pasteurization-temp-card",
            "type": "IndustrialMetricCard",
            "x": 660,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "UHT 杀菌温度",
              "value": "72.5",
              "unit": "℃",
              "status": "normal",
              "threshold": 71.0
            },
            "bindingModels": [
              {
                "id": "bind-pasteurization-temp",
                "sourceType": "tag",
                "sourceRef": "pasteurization_temp",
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
            "id": "fb-holding-tube-temp-card",
            "type": "IndustrialMetricCard",
            "x": 970,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "保温管温度",
              "value": "73.1",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-holding-tube-temp",
                "sourceType": "tag",
                "sourceRef": "holding_tube_temp",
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
            "id": "fb-pasteurization-time-card",
            "type": "IndustrialMetricCard",
            "x": 1280,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "杀菌保持时间",
              "value": "15",
              "unit": "s",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pasteurization-time",
                "sourceType": "tag",
                "sourceRef": "pasteurization_time",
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
            "id": "fb-homogenizer-card",
            "type": "IndustrialMetricCard",
            "x": 1590,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "均质机压力",
              "value": "18.5",
              "unit": "MPa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-homogenizer-pressure",
                "sourceType": "tag",
                "sourceRef": "homogenizer_pressure",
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
            "id": "fb-buffer-level-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 340,
            "width": 320,
            "height": 170,
            "properties": {
              "title": "缓冲罐液位",
              "value": "68.5",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-buffer-level",
                "sourceType": "tag",
                "sourceRef": "buffer_tank_level",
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
            "id": "fb-filling-speed-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 340,
            "width": 320,
            "height": 170,
            "properties": {
              "title": "灌装线速度",
              "value": "180",
              "unit": "瓶/min",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-filling-speed",
                "sourceType": "tag",
                "sourceRef": "filling_line_speed",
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
            "id": "fb-filling-status-card",
            "type": "IndustrialStatusCard",
            "x": 740,
            "y": 340,
            "width": 460,
            "height": 170,
            "properties": {
              "title": "灌装线状态",
              "value": "运行",
              "statusText": "无菌灌装 · 正压室 · 液位伺服控制 · 扭矩在线监控",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-filling-status",
                "sourceType": "tag",
                "sourceRef": "filling_line_status",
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
            "id": "fb-cip-status-card",
            "type": "IndustrialStatusCard",
            "x": 1230,
            "y": 340,
            "width": 640,
            "height": 170,
            "properties": {
              "title": "CIP 清洗系统",
              "value": "85",
              "statusText": "CIP 程序: 冲洗阶段 · 碱液温度 85℃ · 浓度 1.5% · 电导率在线监控",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cip-temp",
                "sourceType": "tag",
                "sourceRef": "cip_temp",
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
            "id": "fb-product-temp-card",
            "type": "IndustrialLabeledValue",
            "x": 40,
            "y": 550,
            "width": 280,
            "height": 120,
            "properties": {
              "title": "成品温度",
              "value": "6.2",
              "unit": "℃"
            },
            "bindingModels": [
              {
                "id": "bind-product-temp",
                "sourceType": "tag",
                "sourceRef": "product_temp",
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
            "id": "fb-ph-raw-card",
            "type": "IndustrialLabeledValue",
            "x": 350,
            "y": 550,
            "width": 280,
            "height": 120,
            "properties": {
              "title": "原料 pH",
              "value": "6.75",
              "unit": "pH"
            },
            "bindingModels": [
              {
                "id": "bind-ph-raw",
                "sourceType": "tag",
                "sourceRef": "ph_raw",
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
            "id": "fb-ph-product-card",
            "type": "IndustrialLabeledValue",
            "x": 660,
            "y": 550,
            "width": 280,
            "height": 120,
            "properties": {
              "title": "成品 pH",
              "value": "6.52",
              "unit": "pH"
            },
            "bindingModels": [
              {
                "id": "bind-ph-product",
                "sourceType": "tag",
                "sourceRef": "ph_product",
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
            "id": "fb-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 710,
            "width": 1100,
            "height": 240,
            "properties": {
              "title": "HACCP 关键控制点报警"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "fb-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 1170,
            "y": 720,
            "width": 710,
            "height": 80,
            "properties": {
              "title": "生产运行摘要",
              "value": "杀菌 72.5℃ · 均质 18.5 MPa · 灌装 180 瓶/min · CIP 冲洗中",
              "statusText": "HACCP 控制点全部正常 · F≤60D 合规"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-quality-detail",
        "title": "P1-02 品质与 CIP 详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0d1a2e"
        },
        "items": [
          {
            "id": "quality-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "品质与 CIP 清洗详情",
              "subtitle": "HACCP CCP 监控 · CIP 程序执行 · 品质追溯 · 在线检测数据",
              "sectionTag": "品质详情"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "quality-pasteurization-detail",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "杀菌温度",
              "value": "72.5",
              "unit": "℃",
              "status": "normal",
              "threshold": 71.0
            },
            "bindingModels": [
              {
                "id": "bind-quality-pasteurization",
                "sourceType": "tag",
                "sourceRef": "pasteurization_temp",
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
            "id": "quality-holding-tube-detail",
            "type": "IndustrialMetricCard",
            "x": 420,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "保温管出口温度",
              "value": "73.1",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-quality-holding-tube",
                "sourceType": "tag",
                "sourceRef": "holding_tube_temp",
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
            "id": "quality-homogenizer-detail",
            "type": "IndustrialMetricCard",
            "x": 800,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "均质机温度 / 压力",
              "value": "65",
              "unit": "℃ / 18.5 MPa",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-quality-homogenizer",
                "sourceType": "tag",
                "sourceRef": "homogenizer_temp",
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
            "id": "quality-cip-temp-card",
            "type": "IndustrialMetricCard",
            "x": 1180,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "CIP 清洗温度",
              "value": "85",
              "unit": "℃",
              "status": "normal",
              "threshold": 75.0
            },
            "bindingModels": [
              {
                "id": "bind-quality-cip-temp",
                "sourceType": "tag",
                "sourceRef": "cip_temp",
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
            "id": "quality-cip-phase-card",
            "type": "IndustrialStatusCard",
            "x": 1560,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "CIP 当前阶段",
              "value": "冲洗",
              "statusText": "碱液浓度 1.5% · 电导率在线验证中",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-quality-cip-phase",
                "sourceType": "tag",
                "sourceRef": "cip_phase",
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
            "id": "quality-ph-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 370,
            "width": 350,
            "height": 170,
            "properties": {
              "title": "pH 监控 (原料/成品)",
              "value": "6.75",
              "unit": "pH / 6.52",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-quality-ph-raw",
                "sourceType": "tag",
                "sourceRef": "ph_raw",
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
            "id": "quality-cip-caustic-card",
            "type": "IndustrialLabeledValue",
            "x": 420,
            "y": 370,
            "width": 300,
            "height": 120,
            "properties": {
              "title": "CIP 碱液浓度",
              "value": "1.5",
              "unit": "%"
            },
            "bindingModels": [
              {
                "id": "bind-quality-cip-caustic",
                "sourceType": "tag",
                "sourceRef": "cip_caustic_conc",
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
            "id": "quality-product-temp-label",
            "type": "IndustrialLabeledValue",
            "x": 750,
            "y": 370,
            "width": 300,
            "height": 120,
            "properties": {
              "title": "冷链成品温度",
              "value": "6.2",
              "unit": "℃"
            },
            "bindingModels": [
              {
                "id": "bind-quality-product-temp",
                "sourceType": "tag",
                "sourceRef": "product_temp",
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
            "id": "quality-trend-temp",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 580,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "UHT 杀菌温度趋势 (24h)",
              "unit": "℃"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "quality-trend-cip",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 580,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "CIP 温度与电导率趋势",
              "unit": "℃ / μS/cm"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "quality-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 970,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "品质检测摘要",
              "value": "杀菌 72.5℃/15s · 均质 18.5 MPa · 成品 pH 6.52 · 冷链 6.2℃ · CIP 冲洗中",
              "statusText": "HACCP 合规 · ISO 22000 追溯链完整"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
