{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "coal-mining-safety-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "safety-monitoring",
    "description": "煤矿安全综合监控 - 人员定位、粉尘浓度、瓦斯/CO 气体、温湿度、突水监测与冲击地压微震监测，覆盖 AQ 6201-2019 安全监控系统通用技术要求",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "coal-mining-safety-monitoring",
    "name": "煤矿安全综合监控系统",
    "entryPageId": "page-safety-overview",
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
        "name": "personnel_underground",
        "dataType": "int",
        "value": 42
      },
      {
        "name": "dust_conc_entry",
        "dataType": "double",
        "value": 2.8
      },
      {
        "name": "dust_conc_working",
        "dataType": "double",
        "value": 4.2
      },
      {
        "name": "gas_conc_entry",
        "dataType": "double",
        "value": 0.15
      },
      {
        "name": "gas_conc_return",
        "dataType": "double",
        "value": 0.48
      },
      {
        "name": "co_conc_entry",
        "dataType": "double",
        "value": 8.0
      },
      {
        "name": "co_conc_return",
        "dataType": "double",
        "value": 15.0
      },
      {
        "name": "temp_dry",
        "dataType": "double",
        "value": 24.5
      },
      {
        "name": "temp_wet",
        "dataType": "double",
        "value": 22.1
      },
      {
        "name": "water_inrush_rate",
        "dataType": "double",
        "value": 0.5
      },
      {
        "name": "rockburst_events",
        "dataType": "int",
        "value": 12
      },
      {
        "name": "safety_status",
        "dataType": "string",
        "value": "正常"
      }
    ],
    "pages": [
      {
        "id": "page-safety-overview",
        "title": "P0-01 安全综合总览",
        "templateType": "overview",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0a1521"
        },
        "items": [
          {
            "id": "safety-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "煤矿安全综合监控系统",
              "subtitle": "人员定位 · 粉尘 · 气体 · 温湿度 · 突水 · 冲击地压",
              "sectionTag": "安全总览"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "safety-personnel-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "井下人员",
              "value": "42",
              "unit": "人",
              "status": "normal"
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
            "id": "safety-dust-entry-card",
            "type": "IndustrialMetricCard",
            "x": 350,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "粉尘浓度 (进风巷)",
              "value": "2.8",
              "unit": "mg/m³",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-dust-entry",
                "sourceType": "tag",
                "sourceRef": "dust_conc_entry",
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
            "id": "safety-dust-working-card",
            "type": "IndustrialMetricCard",
            "x": 660,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "粉尘浓度 (工作面)",
              "value": "4.2",
              "unit": "mg/m³",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-dust-working",
                "sourceType": "tag",
                "sourceRef": "dust_conc_working",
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
            "id": "safety-gas-entry-card",
            "type": "IndustrialMetricCard",
            "x": 970,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "CH₄ (进风巷)",
              "value": "0.15",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gas-entry",
                "sourceType": "tag",
                "sourceRef": "gas_conc_entry",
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
            "id": "safety-gas-return-card",
            "type": "IndustrialMetricCard",
            "x": 1280,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "CH₄ (回风巷)",
              "value": "0.48",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gas-return",
                "sourceType": "tag",
                "sourceRef": "gas_conc_return",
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
            "id": "safety-co-entry-card",
            "type": "IndustrialMetricCard",
            "x": 1590,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "CO (进风巷)",
              "value": "8",
              "unit": "ppm",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-co-entry",
                "sourceType": "tag",
                "sourceRef": "co_conc_entry",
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
            "id": "safety-temp-dry-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 340,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "干球温度",
              "value": "24.5",
              "unit": "°C",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-temp-dry",
                "sourceType": "tag",
                "sourceRef": "temp_dry",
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
            "id": "safety-temp-wet-card",
            "type": "IndustrialMetricCard",
            "x": 350,
            "y": 340,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "湿球温度",
              "value": "22.1",
              "unit": "°C",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-temp-wet",
                "sourceType": "tag",
                "sourceRef": "temp_wet",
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
            "id": "safety-water-card",
            "type": "IndustrialMetricCard",
            "x": 660,
            "y": 340,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "突水涌出量",
              "value": "0.5",
              "unit": "m³/min",
              "status": "normal",
              "threshold": 1.0
            },
            "bindingModels": [
              {
                "id": "bind-water-inrush",
                "sourceType": "tag",
                "sourceRef": "water_inrush_rate",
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
            "id": "safety-rockburst-card",
            "type": "IndustrialMetricCard",
            "x": 970,
            "y": 340,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "微震事件频次",
              "value": "12",
              "unit": "事件/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-rockburst",
                "sourceType": "tag",
                "sourceRef": "rockburst_events",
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
            "id": "safety-co-return-card",
            "type": "IndustrialMetricCard",
            "x": 1280,
            "y": 340,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "CO (回风巷)",
              "value": "15",
              "unit": "ppm",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-co-return",
                "sourceType": "tag",
                "sourceRef": "co_conc_return",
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
            "id": "safety-status-card",
            "type": "IndustrialStatusCard",
            "x": 1590,
            "y": 340,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "综合安全状态",
              "value": "正常",
              "statusText": "全部子系统运行正常",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-safety-status",
                "sourceType": "tag",
                "sourceRef": "safety_status",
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
            "id": "safety-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 550,
            "width": 1100,
            "height": 400,
            "properties": {
              "title": "安全报警记录"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "safety-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 970,
            "width": 1820,
            "height": 80,
            "properties": {
              "title": "安全系统摘要",
              "value": "井下 42 人 · 粉尘 2.8/4.2 mg/m³ · CH₄ 0.15/0.48% · CO 8/15 ppm · 涌水 0.5 m³/min",
              "statusText": "安全状态正常"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-gas-dust-detail",
        "title": "P0-02 气体与粉尘详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0a1521"
        },
        "items": [
          {
            "id": "gd-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "气体与粉尘监测详情",
              "subtitle": "CH₄ · CO · 粉尘 · 进风巷与回风巷对比",
              "sectionTag": "气体粉尘"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "gd-gas-entry-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "进风巷 CH₄",
              "value": "0.15",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gd-gas-entry",
                "sourceType": "tag",
                "sourceRef": "gas_conc_entry",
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
            "id": "gd-gas-return-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "回风巷 CH₄",
              "value": "0.48",
              "unit": "%CH₄",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gd-gas-return",
                "sourceType": "tag",
                "sourceRef": "gas_conc_return",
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
            "id": "gd-co-entry-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "进风巷 CO",
              "value": "8",
              "unit": "ppm",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gd-co-entry",
                "sourceType": "tag",
                "sourceRef": "co_conc_entry",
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
            "id": "gd-co-return-card",
            "type": "IndustrialMetricCard",
            "x": 1090,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "回风巷 CO",
              "value": "15",
              "unit": "ppm",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gd-co-return",
                "sourceType": "tag",
                "sourceRef": "co_conc_return",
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
            "id": "gd-dust-entry-card",
            "type": "IndustrialMetricCard",
            "x": 1440,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "进风巷粉尘",
              "value": "2.8",
              "unit": "mg/m³",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-gd-dust-entry",
                "sourceType": "tag",
                "sourceRef": "dust_conc_entry",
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
            "id": "gd-trend-gas",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 360,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "CH₄ 浓度趋势对比 (24h)",
              "unit": "%CH₄"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "gd-trend-co-dust",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 360,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "CO 与粉尘浓度趋势 (24h)",
              "unit": "ppm / mg/m³"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "gd-summary",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 820,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "气体与粉尘监测摘要",
              "value": "CH₄ 0.15/0.48% · CO 8/15 ppm · 粉尘 2.8/4.2 mg/m³ · 全部在安全阈值内",
              "statusText": "正常"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-env-detail",
        "title": "P0-03 环境安全详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0a1521"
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
              "title": "环境安全监测详情",
              "subtitle": "温湿度 · 突水 · 冲击地压 · 微震监测",
              "sectionTag": "环境安全"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "env-temp-dry-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "干球温度",
              "value": "24.5",
              "unit": "°C",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-env-temp-dry",
                "sourceType": "tag",
                "sourceRef": "temp_dry",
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
            "id": "env-temp-wet-card",
            "type": "IndustrialMetricCard",
            "x": 390,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "湿球温度",
              "value": "22.1",
              "unit": "°C",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-env-temp-wet",
                "sourceType": "tag",
                "sourceRef": "temp_wet",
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
            "id": "env-water-card",
            "type": "IndustrialMetricCard",
            "x": 740,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "突水涌出量",
              "value": "0.5",
              "unit": "m³/min",
              "status": "normal",
              "threshold": 1.0
            },
            "bindingModels": [
              {
                "id": "bind-env-water",
                "sourceType": "tag",
                "sourceRef": "water_inrush_rate",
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
            "id": "env-rockburst-card",
            "type": "IndustrialMetricCard",
            "x": 1090,
            "y": 130,
            "width": 320,
            "height": 190,
            "properties": {
              "title": "微震事件频次",
              "value": "12",
              "unit": "事件/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-env-rockburst",
                "sourceType": "tag",
                "sourceRef": "rockburst_events",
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
            "id": "env-trend-temp",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 360,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "温湿度趋势 (24h)",
              "unit": "°C"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "env-trend-water-rock",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 360,
            "width": 860,
            "height": 420,
            "properties": {
              "title": "突水涌出量与微震趋势 (24h)",
              "unit": "m³/min / 事件/h"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "env-summary",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 820,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "环境安全监测摘要",
              "value": "温度 24.5/22.1°C · 涌水 0.5 m³/min · 微震 12 事件/h · 全部正常",
              "statusText": "环境安全正常"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
