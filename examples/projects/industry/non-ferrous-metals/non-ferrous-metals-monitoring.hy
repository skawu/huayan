{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "non-ferrous-metals-smelting-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "aluminum-electrolysis",
    "description": "NF-01 有色金属冶炼监控 - 预焙阳极电解槽监控（霍尔-埃鲁法），电压/电流/温度/阳极效应/氧化铝浓度/氟化物排放，GB 25465 环保合规",
    "productVersion": "V1.0.0.0",
    "standards": ["YS/T", "GB 25465", "GB 21346"]
  },
  "project": {
    "projectId": "scenario-nf-01",
    "name": "有色金属冶炼监控系统",
    "entryPageId": "page-pot-line",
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
        "name": "cell_voltage",
        "dataType": "double",
        "value": 4.15
      },
      {
        "name": "cell_current",
        "dataType": "double",
        "value": 320.0
      },
      {
        "name": "bath_temp",
        "dataType": "double",
        "value": 960.0
      },
      {
        "name": "alumina_feeder_status",
        "dataType": "string",
        "value": "运行"
      },
      {
        "name": "alumina_feeder_rate",
        "dataType": "double",
        "value": 2.5
      },
      {
        "name": "anode_effect_count",
        "dataType": "int",
        "value": 0
      },
      {
        "name": "fluoride_emission",
        "dataType": "double",
        "value": 0.85
      },
      {
        "name": "cooling_water_temp",
        "dataType": "double",
        "value": 45.0
      },
      {
        "name": "busbar_temp",
        "dataType": "double",
        "value": 85.0
      },
      {
        "name": "pot_status",
        "dataType": "string",
        "value": "正常"
      },
      {
        "name": "cum_production",
        "dataType": "double",
        "value": 1250.0
      },
      {
        "name": "current_efficiency",
        "dataType": "double",
        "value": 93.5
      },
      {
        "name": "specific_energy",
        "dataType": "double",
        "value": 13200.0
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
        "id": "page-pot-line",
        "title": "P1-01 电解槽工艺总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0d1a2e"
        },
        "items": [
          {
            "id": "nf-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "有色金属冶炼监控系统",
              "subtitle": "预焙阳极电解槽 · 400kA 系列 · 霍尔-埃鲁法 · 氧化铝浓相输送 · 烟气净化",
              "sectionTag": "电解总览"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "nf-cell-voltage-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "槽电压",
              "value": "4.15",
              "unit": "V",
              "status": "normal",
              "threshold": 5.0
            },
            "bindingModels": [
              {
                "id": "bind-cell-voltage",
                "sourceType": "tag",
                "sourceRef": "cell_voltage",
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
            "id": "nf-cell-current-card",
            "type": "IndustrialMetricCard",
            "x": 350,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "系列电流",
              "value": "320",
              "unit": "kA",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cell-current",
                "sourceType": "tag",
                "sourceRef": "cell_current",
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
            "id": "nf-bath-temp-card",
            "type": "IndustrialMetricCard",
            "x": 660,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "电解质温度",
              "value": "960",
              "unit": "℃",
              "status": "normal",
              "threshold": 970.0
            },
            "bindingModels": [
              {
                "id": "bind-bath-temp",
                "sourceType": "tag",
                "sourceRef": "bath_temp",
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
            "id": "nf-efficiency-card",
            "type": "IndustrialMetricCard",
            "x": 970,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "电流效率",
              "value": "93.5",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-current-efficiency",
                "sourceType": "tag",
                "sourceRef": "current_efficiency",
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
            "id": "nf-energy-card",
            "type": "IndustrialMetricCard",
            "x": 1280,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "直流电耗",
              "value": "13200",
              "unit": "kWh/t",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-specific-energy",
                "sourceType": "tag",
                "sourceRef": "specific_energy",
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
            "id": "nf-cum-production-card",
            "type": "IndustrialMetricCard",
            "x": 1590,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "累计产量",
              "value": "1250",
              "unit": "t",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cum-production",
                "sourceType": "tag",
                "sourceRef": "cum_production",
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
            "id": "nf-pot-status-card",
            "type": "IndustrialStatusCard",
            "x": 40,
            "y": 340,
            "width": 460,
            "height": 170,
            "properties": {
              "title": "电解槽状态",
              "value": "正常",
              "statusText": "槽电压 4.15 V · 电流 320 kA · 极距 4.5 cm · 分子比 2.5",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-pot-status",
                "sourceType": "tag",
                "sourceRef": "pot_status",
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
            "id": "nf-feeder-status-card",
            "type": "IndustrialStatusCard",
            "x": 530,
            "y": 340,
            "width": 460,
            "height": 170,
            "properties": {
              "title": "氧化铝下料器",
              "value": "运行",
              "statusText": "下料速率 2.5 kg/min · 三段式控制 · 欠/过/正常切换",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-feeder-status",
                "sourceType": "tag",
                "sourceRef": "alumina_feeder_status",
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
            "id": "nf-anode-effect-card",
            "type": "IndustrialStatusCard",
            "x": 1020,
            "y": 340,
            "width": 460,
            "height": 170,
            "properties": {
              "title": "阳极效应监控",
              "value": "0",
              "statusText": "效应次数 0 · 效应电压 35 V · 上次效应持续时间 0 s · 效应报警阈值 >10 s",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-anode-effect",
                "sourceType": "tag",
                "sourceRef": "anode_effect_count",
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
            "id": "nf-busbar-temp-card",
            "type": "IndustrialMetricCard",
            "x": 1510,
            "y": 340,
            "width": 370,
            "height": 170,
            "properties": {
              "title": "阳极母线温度",
              "value": "85",
              "unit": "℃",
              "status": "normal",
              "threshold": 100.0
            },
            "bindingModels": [
              {
                "id": "bind-busbar-temp",
                "sourceType": "tag",
                "sourceRef": "busbar_temp",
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
            "id": "nf-cooling-water-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 550,
            "width": 320,
            "height": 160,
            "properties": {
              "title": "冷却水温",
              "value": "45",
              "unit": "℃",
              "status": "normal",
              "threshold": 55.0
            },
            "bindingModels": [
              {
                "id": "bind-cooling-water",
                "sourceType": "tag",
                "sourceRef": "cooling_water_temp",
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
            "id": "nf-fluoride-card",
            "type": "IndustrialLabeledValue",
            "x": 390,
            "y": 550,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "氟化物排放",
              "value": "0.85",
              "unit": "mg/Nm³"
            },
            "bindingModels": [
              {
                "id": "bind-fluoride-emission",
                "sourceType": "tag",
                "sourceRef": "fluoride_emission",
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
            "id": "nf-feeder-rate-card",
            "type": "IndustrialLabeledValue",
            "x": 720,
            "y": 550,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "下料速率",
              "value": "2.5",
              "unit": "kg/min"
            },
            "bindingModels": [
              {
                "id": "bind-feeder-rate",
                "sourceType": "tag",
                "sourceRef": "alumina_feeder_rate",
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
            "id": "nf-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 750,
            "width": 1100,
            "height": 200,
            "properties": {
              "title": "工艺与安全报警"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "nf-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 1170,
            "y": 760,
            "width": 710,
            "height": 80,
            "properties": {
              "title": "电解运行摘要",
              "value": "槽电压 4.15 V · 系列电流 320 kA · 温度 960℃ · 效率 93.5% · 累计产量 1250 t",
              "statusText": "运行正常 · 无阳极效应 · 排放合规 GB 25465"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-production-detail",
        "title": "P1-02 生产指标详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0d1a2e"
        },
        "items": [
          {
            "id": "prod-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "生产指标详情",
              "subtitle": "产量统计 · 能耗分析 · 电流效率 · 阳极效应记录 · 设备状态 · GB 21346 能效",
              "sectionTag": "生产详情"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "prod-voltage-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "槽电压",
              "value": "4.15",
              "unit": "V",
              "status": "normal",
              "threshold": 5.0
            },
            "bindingModels": [
              {
                "id": "bind-prod-voltage",
                "sourceType": "tag",
                "sourceRef": "cell_voltage",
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
            "id": "prod-current-card",
            "type": "IndustrialMetricCard",
            "x": 420,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "系列电流",
              "value": "320",
              "unit": "kA",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-prod-current",
                "sourceType": "tag",
                "sourceRef": "cell_current",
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
            "id": "prod-temp-card",
            "type": "IndustrialMetricCard",
            "x": 800,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "电解质温度",
              "value": "960",
              "unit": "℃",
              "status": "normal",
              "threshold": 970.0
            },
            "bindingModels": [
              {
                "id": "bind-prod-temp",
                "sourceType": "tag",
                "sourceRef": "bath_temp",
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
            "id": "prod-efficiency-card",
            "type": "IndustrialMetricCard",
            "x": 1180,
            "y": 130,
            "width": 350,
            "height": 200,
            "properties": {
              "title": "电流效率",
              "value": "93.5",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-prod-efficiency",
                "sourceType": "tag",
                "sourceRef": "current_efficiency",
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
            "id": "prod-energy-card",
            "type": "IndustrialMetricCard",
            "x": 1560,
            "y": 130,
            "width": 320,
            "height": 200,
            "properties": {
              "title": "直流电耗",
              "value": "13200",
              "unit": "kWh/t",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-prod-energy",
                "sourceType": "tag",
                "sourceRef": "specific_energy",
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
            "id": "prod-cumulative-label",
            "type": "IndustrialLabeledValue",
            "x": 40,
            "y": 370,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "累计产量",
              "value": "1250",
              "unit": "t"
            },
            "bindingModels": [
              {
                "id": "bind-prod-cumulative",
                "sourceType": "tag",
                "sourceRef": "cum_production",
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
            "id": "prod-busbar-label",
            "type": "IndustrialLabeledValue",
            "x": 370,
            "y": 370,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "阳极母线温度",
              "value": "85",
              "unit": "℃"
            },
            "bindingModels": [
              {
                "id": "bind-prod-busbar",
                "sourceType": "tag",
                "sourceRef": "busbar_temp",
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
            "id": "prod-cooling-label",
            "type": "IndustrialLabeledValue",
            "x": 700,
            "y": 370,
            "width": 300,
            "height": 140,
            "properties": {
              "title": "冷却水温度",
              "value": "45",
              "unit": "℃"
            },
            "bindingModels": [
              {
                "id": "bind-prod-cooling",
                "sourceType": "tag",
                "sourceRef": "cooling_water_temp",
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
            "id": "prod-trend-voltage",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 550,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "槽电压与电流趋势 (24h)",
              "unit": "V / kA"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "prod-trend-efficiency",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 550,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "温度与效率趋势 (24h)",
              "unit": "℃ / %"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "prod-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 940,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "生产指标摘要",
              "value": "电压 4.15 V · 电流 320 kA · 温度 960℃ · 效率 93.5% · 能耗 13200 kWh/t · 产量 1250 t",
              "statusText": "电流效率达标 · 能耗符合 GB 21346 · 排放合规 YS/T"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
