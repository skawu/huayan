{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "cement-production-kiln-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "cement-production",
    "description": "BM-01 水泥生产线监控 - 新型干法回转窑 NSP 全流程监控，预热器/分解炉/回转窑/篦冷机/水泥磨，高温热工多变量控制，环保在线监测",
    "productVersion": "V1.0.0.0",
    "standards": ["JC/T", "GB 4915", "GB 16780", "GB 175"]
  },
  "project": {
    "projectId": "scenario-bm-01",
    "name": "水泥生产线监控系统",
    "entryPageId": "page-kiln-line",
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
        "name": "crusher_current",
        "dataType": "double",
        "value": 185.0
      },
      {
        "name": "raw_mill_power",
        "dataType": "double",
        "value": 3200.0
      },
      {
        "name": "preheater_outlet_temp",
        "dataType": "double",
        "value": 880.0
      },
      {
        "name": "kiln_temp_burning_zone",
        "dataType": "double",
        "value": 1450.0
      },
      {
        "name": "kiln_motor_current",
        "dataType": "double",
        "value": 425.0
      },
      {
        "name": "kiln_speed",
        "dataType": "double",
        "value": 3.8
      },
      {
        "name": "cooler_grate_speed",
        "dataType": "double",
        "value": 12.5
      },
      {
        "name": "clinker_temp",
        "dataType": "double",
        "value": 135.0
      },
      {
        "name": "cement_mill_power",
        "dataType": "double",
        "value": 2800.0
      },
      {
        "name": "cement_fineness",
        "dataType": "int",
        "value": 3800
      },
      {
        "name": "baghouse_pressure_drop",
        "dataType": "double",
        "value": 850.0
      },
      {
        "name": "nox_conc",
        "dataType": "double",
        "value": 380.0
      },
      {
        "name": "production_rate",
        "dataType": "double",
        "value": 185.0
      },
      {
        "name": "shift_production",
        "dataType": "int",
        "value": 1480
      },
      {
        "name": "kiln_status",
        "dataType": "string",
        "value": "运行"
      },
      {
        "name": "alarm_rows",
        "dataType": "array",
        "value": []
      },
      {
        "name": "summary_items",
        "dataType": "array",
        "value": []
      }
    ],
    "pages": [
      {
        "id": "page-kiln-line",
        "title": "P1-01 回转窑工艺总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#2a1a0a"
        },
        "items": [
          {
            "id": "cement-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "水泥生产线监控系统",
              "subtitle": "新型干法 NSP · 预热器 C1-C5 · 分解炉 · 回转窑 φ4.8×72m · 篦冷机 · 水泥磨",
              "sectionTag": "窑线工艺"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "cement-crusher-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "破碎机电流",
              "value": "185",
              "unit": "A",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-crusher-current",
                "sourceType": "tag",
                "sourceRef": "crusher_current",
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
            "id": "cement-raw-mill-card",
            "type": "IndustrialMetricCard",
            "x": 350,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "原料磨功率",
              "value": "3200",
              "unit": "kW",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-raw-mill-power",
                "sourceType": "tag",
                "sourceRef": "raw_mill_power",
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
            "id": "cement-preheater-temp-card",
            "type": "IndustrialMetricCard",
            "x": 660,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "预热器出口温度",
              "value": "880",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-preheater-temp",
                "sourceType": "tag",
                "sourceRef": "preheater_outlet_temp",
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
            "id": "cement-kiln-temp-card",
            "type": "IndustrialMetricCard",
            "x": 970,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "烧成带温度",
              "value": "1450",
              "unit": "℃",
              "status": "normal",
              "threshold": 1500.0
            },
            "bindingModels": [
              {
                "id": "bind-kiln-temp-burning-zone",
                "sourceType": "tag",
                "sourceRef": "kiln_temp_burning_zone",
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
            "id": "cement-kiln-current-card",
            "type": "IndustrialMetricCard",
            "x": 1280,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "窑主电机电流",
              "value": "425",
              "unit": "A",
              "status": "normal",
              "threshold": 470.0
            },
            "bindingModels": [
              {
                "id": "bind-kiln-motor-current",
                "sourceType": "tag",
                "sourceRef": "kiln_motor_current",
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
            "id": "cement-kiln-speed-card",
            "type": "IndustrialMetricCard",
            "x": 1590,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "回转窑转速",
              "value": "3.8",
              "unit": "r/min",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-kiln-speed",
                "sourceType": "tag",
                "sourceRef": "kiln_speed",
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
            "id": "cement-cooler-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 340,
            "width": 320,
            "height": 170,
            "properties": {
              "title": "篦冷机篦速",
              "value": "12.5",
              "unit": "str/min",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cooler-speed",
                "sourceType": "tag",
                "sourceRef": "cooler_grate_speed",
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
            "id": "cement-clinker-temp-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 340,
            "width": 320,
            "height": 170,
            "properties": {
              "title": "熟料出料温度",
              "value": "135",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-clinker-temp",
                "sourceType": "tag",
                "sourceRef": "clinker_temp",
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
            "id": "cement-mill-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 340,
            "width": 320,
            "height": 170,
            "properties": {
              "title": "水泥磨功率",
              "value": "2800",
              "unit": "kW",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cement-mill-power",
                "sourceType": "tag",
                "sourceRef": "cement_mill_power",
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
            "id": "cement-fineness-card",
            "type": "IndustrialMetricCard",
            "x": 1090,
            "y": 340,
            "width": 320,
            "height": 170,
            "properties": {
              "title": "水泥比表面积",
              "value": "3800",
              "unit": "cm²/g",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cement-fineness",
                "sourceType": "tag",
                "sourceRef": "cement_fineness",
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
            "id": "cement-kiln-status-card",
            "type": "IndustrialStatusCard",
            "x": 1440,
            "y": 340,
            "width": 440,
            "height": 170,
            "properties": {
              "title": "回转窑运行状态",
              "value": "运行",
              "statusText": "窑速 3.8 r/min · 喂煤量 12.5 t/h · 窑尾温度 1050℃ · 电流 425 A",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-kiln-status",
                "sourceType": "tag",
                "sourceRef": "kiln_status",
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
            "id": "cement-production-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 550,
            "width": 320,
            "height": 160,
            "properties": {
              "title": "台时产量",
              "value": "185",
              "unit": "t/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-production-rate",
                "sourceType": "tag",
                "sourceRef": "production_rate",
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
            "id": "cement-shift-card",
            "type": "IndustrialLabeledValue",
            "x": 390,
            "y": 550,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "本班产量累计",
              "value": "1480",
              "unit": "t"
            },
            "bindingModels": [
              {
                "id": "bind-shift-production",
                "sourceType": "tag",
                "sourceRef": "shift_production",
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
            "id": "cement-baghouse-card",
            "type": "IndustrialLabeledValue",
            "x": 720,
            "y": 550,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "袋收尘器压差",
              "value": "850",
              "unit": "Pa"
            },
            "bindingModels": [
              {
                "id": "bind-baghouse-pressure",
                "sourceType": "tag",
                "sourceRef": "baghouse_pressure_drop",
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
            "id": "cement-nox-card",
            "type": "IndustrialLabeledValue",
            "x": 1050,
            "y": 550,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "NOx 排放浓度",
              "value": "380",
              "unit": "mg/Nm³"
            },
            "bindingModels": [
              {
                "id": "bind-nox",
                "sourceType": "tag",
                "sourceRef": "nox_conc",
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
            "id": "cement-trend",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 740,
            "width": 860,
            "height": 260,
            "properties": {
              "title": "窑温度与电流趋势 (4h)",
              "unit": "℃ / A"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "cement-trend-emission",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 740,
            "width": 860,
            "height": 260,
            "properties": {
              "title": "NOx 与粉尘排放趋势 (4h)",
              "unit": "mg/Nm³"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "cement-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 870,
            "width": 1100,
            "height": 180,
            "properties": {
              "title": "工艺与环保报警"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "cement-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 1170,
            "y": 880,
            "width": 710,
            "height": 80,
            "properties": {
              "title": "运行摘要",
              "value": "窑温 1450℃ · 产量 185 t/h · 本班 1480 t · NOx 380 mg/Nm³ · 袋收尘 ΔP 850 Pa",
              "statusText": "烧成正常 · 排放符合 GB 4915 标准"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-environmental-detail",
        "title": "P1-02 环保排放详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#2a1a0a"
        },
        "items": [
          {
            "id": "env-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "环保排放详情",
              "subtitle": "GB 4915 排放标准 · CEMS 烟气连续监测 · NOx/SO₂/粉尘 · 脱硝系统",
              "sectionTag": "环保详情"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "env-nox-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "NOx 浓度",
              "value": "380",
              "unit": "mg/Nm³",
              "status": "normal",
              "threshold": 400.0
            },
            "bindingModels": [
              {
                "id": "bind-env-nox",
                "sourceType": "tag",
                "sourceRef": "nox_conc",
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
            "id": "env-baghouse-card",
            "type": "IndustrialMetricCard",
            "x": 420,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "袋收尘器压差",
              "value": "850",
              "unit": "Pa",
              "status": "normal",
              "threshold": 1500.0
            },
            "bindingModels": [
              {
                "id": "bind-env-baghouse",
                "sourceType": "tag",
                "sourceRef": "baghouse_pressure_drop",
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
            "id": "env-kiln-temp-card",
            "type": "IndustrialMetricCard",
            "x": 800,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "烧成带温度",
              "value": "1450",
              "unit": "℃",
              "status": "normal",
              "threshold": 1500.0
            },
            "bindingModels": [
              {
                "id": "bind-env-kiln-temp",
                "sourceType": "tag",
                "sourceRef": "kiln_temp_burning_zone",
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
            "id": "env-motor-current-card",
            "type": "IndustrialMetricCard",
            "x": 1180,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "窑主电机电流",
              "value": "425",
              "unit": "A",
              "status": "normal",
              "threshold": 470.0
            },
            "bindingModels": [
              {
                "id": "bind-env-motor-current",
                "sourceType": "tag",
                "sourceRef": "kiln_motor_current",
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
            "id": "env-clinker-temp-detail",
            "type": "IndustrialMetricCard",
            "x": 1560,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "熟料出料温度",
              "value": "135",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-env-clinker-temp",
                "sourceType": "tag",
                "sourceRef": "clinker_temp",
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
            "id": "env-production-rate-card",
            "type": "IndustrialLabeledValue",
            "x": 40,
            "y": 370,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "台时产量",
              "value": "185",
              "unit": "t/h"
            },
            "bindingModels": [
              {
                "id": "bind-env-production",
                "sourceType": "tag",
                "sourceRef": "production_rate",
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
            "id": "env-shift-label",
            "type": "IndustrialLabeledValue",
            "x": 370,
            "y": 370,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "本班产量",
              "value": "1480",
              "unit": "t"
            },
            "bindingModels": [
              {
                "id": "bind-env-shift",
                "sourceType": "tag",
                "sourceRef": "shift_production",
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
            "id": "env-trend-nox",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 550,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "NOx 与 SO₂ 排放趋势 (24h)",
              "unit": "mg/Nm³"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "env-trend-kiln",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 550,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "窑温度与电流趋势 (24h)",
              "unit": "℃ / A"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "env-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 940,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "环保运行摘要",
              "value": "NOx 380 mg/Nm³ · 袋收尘 ΔP 850 Pa · 窑温 1450℃ · 产量 185 t/h · 本班 1480 t",
              "statusText": "排放达标 GB 4915 · 能耗符合 GB 16780"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
