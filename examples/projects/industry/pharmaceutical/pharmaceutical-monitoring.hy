{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "pharmaceutical-api-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "api-manufacturing",
    "description": "PH-01 原料药合成监控 - 反应釜/离心机/干燥机工艺监控，CPP 关键工艺参数偏差追踪，GMP 合规数据完整性，ISA-88 批次控制",
    "productVersion": "V1.0.0.0",
    "standards": ["GMP", "ISA-88", "21 CFR Part 11", "GB 50457"]
  },
  "project": {
    "projectId": "scenario-ph-01",
    "name": "原料药合成监控系统",
    "entryPageId": "page-api-reactor",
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
        "name": "api_reactor_temp",
        "dataType": "double",
        "value": 82.5
      },
      {
        "name": "api_reactor_pressure",
        "dataType": "double",
        "value": 0.38
      },
      {
        "name": "api_stirrer_speed",
        "dataType": "double",
        "value": 150.0
      },
      {
        "name": "api_stirrer_current",
        "dataType": "double",
        "value": 28.5
      },
      {
        "name": "api_jacket_temp",
        "dataType": "double",
        "value": 125.0
      },
      {
        "name": "api_ph",
        "dataType": "double",
        "value": 6.85
      },
      {
        "name": "api_feed_rate",
        "dataType": "double",
        "value": 250.0
      },
      {
        "name": "api_feed_cumulative",
        "dataType": "double",
        "value": 1850.0
      },
      {
        "name": "api_reactor_level",
        "dataType": "double",
        "value": 55.0
      },
      {
        "name": "api_reflux_temp",
        "dataType": "double",
        "value": 65.0
      },
      {
        "name": "centrifuge_speed",
        "dataType": "double",
        "value": 1200.0
      },
      {
        "name": "centrifuge_vibration",
        "dataType": "double",
        "value": 3.2
      },
      {
        "name": "batch_name",
        "dataType": "string",
        "value": "API-B2026-0052"
      },
      {
        "name": "batch_step",
        "dataType": "string",
        "value": "反应保温"
      },
      {
        "name": "batch_progress",
        "dataType": "double",
        "value": 55.0
      },
      {
        "name": "batch_status",
        "dataType": "string",
        "value": "运行中"
      },
      {
        "name": "cpp_temp_status",
        "dataType": "string",
        "value": "正常"
      },
      {
        "name": "cpp_pressure_status",
        "dataType": "string",
        "value": "正常"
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
        "id": "page-api-reactor",
        "title": "P1-01 反应釜工艺监控",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0d1a2e"
        },
        "items": [
          {
            "id": "api-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "原料药合成监控系统",
              "subtitle": "API 合成 · 反应釜 R-1001 · 搪玻璃 3000L · 滴加/回流 · CPP 合规",
              "sectionTag": "反应工艺"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "api-reactor-temp-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "反应温度",
              "value": "82.5",
              "unit": "℃",
              "status": "normal",
              "threshold": 86.0
            },
            "bindingModels": [
              {
                "id": "bind-reactor-temp",
                "sourceType": "tag",
                "sourceRef": "api_reactor_temp",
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
            "id": "api-reactor-pressure-card",
            "type": "IndustrialMetricCard",
            "x": 350,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "反应压力",
              "value": "0.38",
              "unit": "MPa",
              "status": "normal",
              "threshold": 0.8
            },
            "bindingModels": [
              {
                "id": "bind-reactor-pressure",
                "sourceType": "tag",
                "sourceRef": "api_reactor_pressure",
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
            "id": "api-stirrer-card",
            "type": "IndustrialMetricCard",
            "x": 660,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "搅拌转速 / 电流",
              "value": "150",
              "unit": "rpm / A",
              "status": "normal",
              "threshold": 200.0
            },
            "bindingModels": [
              {
                "id": "bind-stirrer-speed",
                "sourceType": "tag",
                "sourceRef": "api_stirrer_speed",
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
            "id": "api-feed-card",
            "type": "IndustrialMetricCard",
            "x": 970,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "滴加速度",
              "value": "250",
              "unit": "kg/h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-feed-rate",
                "sourceType": "tag",
                "sourceRef": "api_feed_rate",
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
            "id": "api-jacket-temp-card",
            "type": "IndustrialMetricCard",
            "x": 1280,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "夹套温度",
              "value": "125",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-jacket-temp",
                "sourceType": "tag",
                "sourceRef": "api_jacket_temp",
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
            "id": "api-ph-card",
            "type": "IndustrialMetricCard",
            "x": 1590,
            "y": 130,
            "width": 280,
            "height": 170,
            "properties": {
              "title": "pH 值",
              "value": "6.85",
              "unit": "pH",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-ph",
                "sourceType": "tag",
                "sourceRef": "api_ph",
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
            "id": "api-cpp-temp-status",
            "type": "IndustrialStatusCard",
            "x": 40,
            "y": 340,
            "width": 400,
            "height": 160,
            "properties": {
              "title": "CPP 温度状态",
              "value": "正常",
              "statusText": "反应温度 ±2℃ 偏差范围内 · 偏差记录: 无",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cpp-temp-status",
                "sourceType": "tag",
                "sourceRef": "cpp_temp_status",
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
            "id": "api-cpp-pressure-status",
            "type": "IndustrialStatusCard",
            "x": 470,
            "y": 340,
            "width": 400,
            "height": 160,
            "properties": {
              "title": "CPP 压力状态",
              "value": "正常",
              "statusText": "反应压力 0.38 MPa · 超压泄放阀 0.8 MPa 设定",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-cpp-pressure-status",
                "sourceType": "tag",
                "sourceRef": "cpp_pressure_status",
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
            "id": "api-centrifuge-status",
            "type": "IndustrialStatusCard",
            "x": 900,
            "y": 340,
            "width": 400,
            "height": 160,
            "properties": {
              "title": "离心机",
              "value": "1200",
              "statusText": "卧式刮刀离心机 · 转鼓 φ1250mm · 运行中",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-centrifuge-speed",
                "sourceType": "tag",
                "sourceRef": "centrifuge_speed",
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
            "id": "api-level-card",
            "type": "IndustrialMetricCard",
            "x": 1330,
            "y": 340,
            "width": 280,
            "height": 160,
            "properties": {
              "title": "釜内液位",
              "value": "55",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-level",
                "sourceType": "tag",
                "sourceRef": "api_reactor_level",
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
            "id": "api-reflux-temp-card",
            "type": "IndustrialMetricCard",
            "x": 1640,
            "y": 340,
            "width": 240,
            "height": 160,
            "properties": {
              "title": "回流温度",
              "value": "65",
              "unit": "℃",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-reflux-temp",
                "sourceType": "tag",
                "sourceRef": "api_reflux_temp",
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
            "id": "api-trend",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 540,
            "width": 860,
            "height": 280,
            "properties": {
              "title": "反应温度与压力趋势 (4h)",
              "unit": "℃ / MPa"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "api-trend-stirrer",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 540,
            "width": 860,
            "height": 280,
            "properties": {
              "title": "搅拌电流与滴加速度趋势 (4h)",
              "unit": "A / kg/h"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "api-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 40,
            "y": 850,
            "width": 1100,
            "height": 200,
            "properties": {
              "title": "GMP 偏差报警记录"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "api-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 1170,
            "y": 860,
            "width": 710,
            "height": 80,
            "properties": {
              "title": "批次运行摘要",
              "value": "API-B2026-0052 · 反应保温 · 55% 进度 · CPP 全部正常",
              "statusText": "符合 GMP 偏差控制要求"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-batch-status",
        "title": "P1-02 批次状态详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0d1a2e"
        },
        "items": [
          {
            "id": "batch-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 90,
            "properties": {
              "title": "批次状态详情",
              "subtitle": "ISA-88 批次控制 · BPR 执行追踪 · 偏差记录 · 电子批记录",
              "sectionTag": "批次详情"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "batch-name-card",
            "type": "IndustrialMetricCard",
            "x": 40,
            "y": 130,
            "width": 400,
            "height": 200,
            "properties": {
              "title": "批号",
              "value": "API-B2026-0052",
              "unit": "",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-batch-name",
                "sourceType": "tag",
                "sourceRef": "batch_name",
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
            "id": "batch-step-card",
            "type": "IndustrialMetricCard",
            "x": 480,
            "y": 130,
            "width": 400,
            "height": 200,
            "properties": {
              "title": "当前工序",
              "value": "反应保温",
              "unit": "",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-batch-step",
                "sourceType": "tag",
                "sourceRef": "batch_step",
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
            "id": "batch-progress-card",
            "type": "IndustrialMetricCard",
            "x": 920,
            "y": 130,
            "width": 400,
            "height": 200,
            "properties": {
              "title": "批次进度",
              "value": "55",
              "unit": "%",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-batch-progress",
                "sourceType": "tag",
                "sourceRef": "batch_progress",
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
            "id": "batch-status-card",
            "type": "IndustrialStatusCard",
            "x": 1360,
            "y": 130,
            "width": 520,
            "height": 200,
            "properties": {
              "title": "批次运行状态",
              "value": "运行中",
              "statusText": "投料确认 ✓ · 升温完成 ✓ · 保温阶段 · 预计剩余 4h",
              "status": "normal"
            },
            "bindingModels": [
              {
                "id": "bind-batch-status",
                "sourceType": "tag",
                "sourceRef": "batch_status",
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
            "id": "batch-cumulative-card",
            "type": "IndustrialLabeledValue",
            "x": 40,
            "y": 370,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "累计滴加量",
              "value": "1850",
              "unit": "kg"
            },
            "bindingModels": [
              {
                "id": "bind-cumulative-feed",
                "sourceType": "tag",
                "sourceRef": "api_feed_cumulative",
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
            "id": "batch-stirrer-current-card",
            "type": "IndustrialLabeledValue",
            "x": 420,
            "y": 370,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "搅拌电机电流",
              "value": "28.5",
              "unit": "A"
            },
            "bindingModels": [
              {
                "id": "bind-batch-stirrer-current",
                "sourceType": "tag",
                "sourceRef": "api_stirrer_current",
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
            "id": "batch-centrifuge-vibration-card",
            "type": "IndustrialLabeledValue",
            "x": 800,
            "y": 370,
            "width": 340,
            "height": 140,
            "properties": {
              "title": "离心机振动",
              "value": "3.2",
              "unit": "mm/s"
            },
            "bindingModels": [
              {
                "id": "bind-centrifuge-vibration",
                "sourceType": "tag",
                "sourceRef": "centrifuge_vibration",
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
            "id": "batch-trend-temp",
            "type": "HyIndustrialTrendPanel",
            "x": 40,
            "y": 550,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "批次温度曲线 (全周期)",
              "unit": "℃"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "batch-trend-pressure",
            "type": "HyIndustrialTrendPanel",
            "x": 940,
            "y": 550,
            "width": 860,
            "height": 350,
            "properties": {
              "title": "批次压力曲线 (全周期)",
              "unit": "MPa"
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "batch-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 40,
            "y": 940,
            "width": 1760,
            "height": 80,
            "properties": {
              "title": "批记录摘要",
              "value": "批号 API-B2026-0052 · 工序 反应保温 · 进度 55% · 温度 82.5℃ · 压力 0.38 MPa · 搅拌 150 rpm",
              "statusText": "21 CFR Part 11 审计追踪已激活 · 偏差记录 0"
            },
            "bindingModels": [],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
