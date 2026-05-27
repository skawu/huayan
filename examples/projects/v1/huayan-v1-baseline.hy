{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "huayan-v1-baseline",
    "sampleRole": "v1-formal",
    "description": "华颜 V1 正式主样例工程",
    "productVersion": "V1.0.0.0",
    "scenarioRefs": [
      "examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json",
      "examples/projects/v1/scenarios/pump-station-monitoring.huayan.json",
      "examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json",
      "examples/projects/v1/scenarios/video-joint-monitoring.huayan.json",
      "examples/projects/v1/scenarios/power-environment-monitoring.huayan.json"
    ]
  },
  "project": {
    "projectId": "huayan-v1-baseline",
    "name": "华颜 V1.0.0.0 正式主样例",
    "entryPageId": "page-overview",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "theme": {
      "designerTarget": "Designer",
      "designerThemeIndex": 0
    },
    "tags": [
      {
        "name": "dispatch_mode",
        "dataType": "string",
        "value": "联合巡检"
      },
      {
        "name": "plant_status",
        "dataType": "string",
        "value": "稳定运行"
      },
      {
        "name": "throughput_tph",
        "dataType": "double",
        "value": 85.6
      },
      {
        "name": "energy_kwh",
        "dataType": "double",
        "value": 1247.8
      },
      {
        "name": "camera_focus",
        "dataType": "string",
        "value": "破碎站入口"
      },
      {
        "name": "camera_tile_visible",
        "dataType": "bool",
        "value": true
      },
      {
        "name": "loop_writeback",
        "dataType": "string",
        "value": "待确认"
      },
      {
        "name": "overview_header_payload",
        "dataType": "object",
        "value": {
          "title": "华颜 V1 集控总览",
          "subtitle": "调度摘要 / 全场状态 / 运行焦点"
        }
      },
      {
        "name": "overview_summary_items",
        "dataType": "array",
        "value": [
          {
            "title": "调度",
            "description": "联合巡检窗口已开启",
            "tone": "#4eb2ff"
          },
          {
            "title": "告警",
            "description": "2 条待复核，优先处理破碎站",
            "tone": "#ffb347"
          },
          {
            "title": "值守",
            "description": "中控一班在线值守",
            "tone": "#20c997"
          }
        ]
      },
      {
        "name": "video_monitor_items",
        "dataType": "array",
        "value": [
          {
            "label": "主线 01",
            "value": "在线",
            "tone": "#20c997"
          },
          {
            "label": "料仓 A",
            "value": "待复核",
            "tone": "#ffb347"
          }
        ]
      },
      {
        "name": "video_alarm_rows",
        "dataType": "array",
        "value": [
          {
            "time": "18:24",
            "tag": "CR-02",
            "message": "粉尘阈值超限，等待视频复核",
            "state": "alarm"
          },
          {
            "time": "18:27",
            "tag": "CAM-05",
            "message": "链路恢复，等待班组确认",
            "state": "normal"
          }
        ]
      },
      {
        "name": "joint_band_items",
        "dataType": "array",
        "value": [
          {
            "title": "调度",
            "description": "夜班调度计划已生效",
            "tone": "#4eb2ff"
          },
          {
            "title": "告警",
            "description": "优先核验 CAM-05",
            "tone": "#ff6f6f"
          },
          {
            "title": "现场",
            "description": "巡检通道已开启",
            "tone": "#20c997"
          },
          {
            "title": "值守",
            "description": "中控一班在线",
            "tone": "#4eb2ff"
          }
        ]
      }
    ],
    "pages": [
      {
        "id": "page-overview",
        "title": "P0-01 集控总览",
        "role": "global-overview",
        "templateType": "overview-p0",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#08111b"
        },
        "items": [
          {
            "id": "overview-header-1",
            "type": "IndustrialOverviewHeaderSection",
            "x": 0,
            "y": 0,
            "width": 1920,
            "height": 96,
            "properties": {
              "title": "华颜 V1 集控总览",
              "subtitle": "调度摘要 / 全场状态 / 运行焦点",
              "sectionTag": "V1 OVERVIEW"
            },
            "bindingModels": [
              {
                "id": "bind-overview-header-title",
                "sourceType": "tag",
                "sourceRef": "overview_header_payload",
                "sourcePath": "value.title",
                "targetProperty": "title",
                "enabled": true,
                "options": {
                  "fallback": "华颜 V1 集控总览",
                  "valueType": "string"
                }
              },
              {
                "id": "bind-overview-header-subtitle",
                "sourceType": "tag",
                "sourceRef": "overview_header_payload",
                "sourcePath": "value.subtitle",
                "targetProperty": "subtitle",
                "enabled": true,
                "options": {
                  "fallback": "调度摘要 / 全场状态 / 运行焦点",
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "overview-metric-throughput",
            "type": "IndustrialMetricCard",
            "x": 96,
            "y": 144,
            "width": 280,
            "height": 136,
            "properties": {
              "title": "当前产量",
              "value": "85.6",
              "unit": "t/h"
            },
            "bindingModels": [
              {
                "id": "bind-overview-throughput",
                "sourceType": "tag",
                "sourceRef": "throughput_tph",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "fallback": 85.6,
                  "valueType": "number"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "overview-status-dispatch",
            "type": "IndustrialStatusCard",
            "x": 404,
            "y": 144,
            "width": 280,
            "height": 136,
            "properties": {
              "title": "调度模式",
              "value": "联合巡检"
            },
            "bindingModels": [
              {
                "id": "bind-overview-dispatch",
                "sourceType": "tag",
                "sourceRef": "dispatch_mode",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "fallback": "联合巡检",
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "overview-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 96,
            "y": 312,
            "width": 880,
            "height": 260,
            "properties": {
              "title": "关键告警",
              "rows": [
                {"time": "18:24", "tag": "CR-02", "message": "粉尘阈值超限，等待视频复核", "state": "alarm"},
                {"time": "18:27", "tag": "CAM-05", "message": "链路恢复，等待班组确认", "state": "normal"},
                {"time": "19:02", "tag": "PU-03", "message": "泵体温度偏高，建议检修", "state": "alarm"},
                {"time": "19:15", "tag": "CV-07", "message": "皮带跑偏，已自动调整", "state": "normal"},
                {"time": "19:38", "tag": "SI-02", "message": "料位低于警戒线，通知补料", "state": "alarm"}
              ]
            },
            "bindingModels": [
              {
                "id": "bind-overview-alarms",
                "sourceType": "tag",
                "sourceRef": "video_alarm_rows",
                "sourcePath": "value",
                "targetProperty": "rows",
                "enabled": true,
                "options": {
                  "fallback": [],
                  "valueType": "array"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "overview-metric-energy",
            "type": "IndustrialMetricCard",
            "x": 712,
            "y": 144,
            "width": 280,
            "height": 136,
            "properties": {
              "title": "本班次能耗",
              "value": "1247.8",
              "unit": "kWh"
            },
            "bindingModels": [
              {
                "id": "bind-overview-energy",
                "sourceType": "tag",
                "sourceRef": "energy_kwh",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "fallback": 1247.8,
                  "valueType": "number"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "overview-status-plant",
            "type": "IndustrialStatusCard",
            "x": 96,
            "y": 300,
            "width": 280,
            "height": 136,
            "properties": {
              "title": "全场状态",
              "value": "稳定运行"
            },
            "bindingModels": [
              {
                "id": "bind-overview-plant-status",
                "sourceType": "tag",
                "sourceRef": "plant_status",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "fallback": "稳定运行",
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "overview-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 96,
            "y": 604,
            "width": 980,
            "height": 112,
            "properties": {
              "items": []
            },
            "bindingModels": [
              {
                "id": "bind-overview-summary-items",
                "sourceType": "tag",
                "sourceRef": "overview_summary_items",
                "sourcePath": "value",
                "targetProperty": "items",
                "enabled": true,
                "options": {
                  "fallback": [],
                  "valueType": "array"
                }
              }
            ],
            "actionModels": [
              {
                "id": "action-overview-open-video",
                "type": "switchPage",
                "title": "切换到联合监控页",
                "trigger": "openSummary",
                "enabled": true,
                "parameters": {
                  "pageId": "page-video"
                }
              }
            ]
          }
        ]
      },
      {
        "id": "page-video",
        "title": "P0-02 联合视频监控",
        "role": "joint-video-monitoring",
        "templateType": "video-p0",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#08111b"
        },
        "items": [
          {
            "id": "video-header-1",
            "type": "IndustrialVideoP0HeaderSection",
            "x": 34,
            "y": 24,
            "width": 1852,
            "height": 88,
            "properties": {
              "title": "P0 联合视频监控",
              "subtitle": "视频主墙 / 告警核验 / 联合值守"
            },
            "bindingModels": [
              {
                "id": "bind-video-header-title",
                "sourceType": "tag",
                "sourceRef": "camera_focus",
                "sourcePath": "value",
                "targetProperty": "title",
                "enabled": true,
                "options": {
                  "fallback": "P0 联合视频监控",
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "video-wall-tile-1",
            "type": "IndustrialVideoTile",
            "x": 64,
            "y": 144,
            "width": 428,
            "height": 272,
            "properties": {
              "title": "主输送线 01",
              "statusText": "在线",
              "footerText": "视频联动稳定",
              "state": "online",
              "visible": true
            },
            "bindingModels": [
              {
                "id": "bind-video-tile-status",
                "sourceType": "tag",
                "sourceRef": "plant_status",
                "sourcePath": "value",
                "targetProperty": "statusText",
                "enabled": true,
                "options": {
                  "fallback": "在线",
                  "valueType": "string"
                }
              },
              {
                "id": "bind-video-tile-footer",
                "sourceType": "tag",
                "sourceRef": "camera_focus",
                "sourcePath": "value",
                "targetProperty": "footerText",
                "enabled": true,
                "options": {
                  "fallback": "视频联动稳定",
                  "valueType": "string"
                }
              },
              {
                "id": "bind-video-tile-visible",
                "sourceType": "tag",
                "sourceRef": "camera_tile_visible",
                "sourcePath": "value",
                "targetProperty": "visible",
                "enabled": true,
                "options": {
                  "fallback": true,
                  "valueType": "bool"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "video-operations-rail-1",
            "type": "IndustrialVideoP0OperationsRail",
            "x": 1544,
            "y": 136,
            "width": 312,
            "height": 694,
            "properties": {
              "monitorItems": [],
              "eventItems": [],
              "alarmRows": []
            },
            "bindingModels": [
              {
                "id": "bind-video-rail-monitor-items",
                "sourceType": "tag",
                "sourceRef": "video_monitor_items",
                "sourcePath": "value",
                "targetProperty": "monitorItems",
                "enabled": true,
                "options": {
                  "fallback": [],
                  "valueType": "array"
                }
              },
              {
                "id": "bind-video-rail-alarm-rows",
                "sourceType": "tag",
                "sourceRef": "video_alarm_rows",
                "sourcePath": "value",
                "targetProperty": "alarmRows",
                "enabled": true,
                "options": {
                  "fallback": [],
                  "valueType": "array"
                }
              }
            ],
            "actionModels": [
              {
                "id": "action-video-rail-writeback",
                "type": "writeTag",
                "title": "写回联调确认",
                "trigger": "openOperationsRail",
                "enabled": true,
                "parameters": {
                  "tag": "loop_writeback",
                  "value": "已从视频联动侧栏发起确认"
                }
              }
            ]
          },
          {
            "id": "video-joint-band-1",
            "type": "IndustrialVideoP0JointBand",
            "x": 64,
            "y": 842,
            "width": 1792,
            "height": 206,
            "properties": {
              "items": []
            },
            "bindingModels": [
              {
                "id": "bind-video-joint-band-items",
                "sourceType": "tag",
                "sourceRef": "joint_band_items",
                "sourcePath": "value",
                "targetProperty": "items",
                "enabled": true,
                "options": {
                  "fallback": [],
                  "valueType": "array"
                }
              }
            ],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-detail",
        "title": "P0-03 设备详情与处置",
        "role": "detail-disposal",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#0a1521"
        },
        "items": [
          {
            "id": "detail-status-card-1",
            "type": "IndustrialStatusCard",
            "x": 92,
            "y": 206,
            "width": 260,
            "height": 132,
            "properties": {
              "title": "联调回写",
              "value": "待确认"
            },
            "bindingModels": [
              {
                "id": "bind-detail-loop-writeback",
                "sourceType": "tag",
                "sourceRef": "loop_writeback",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "fallback": "待确认",
                  "valueType": "string"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "detail-metric-energy",
            "type": "IndustrialMetricCard",
            "x": 384,
            "y": 206,
            "width": 260,
            "height": 132,
            "properties": {
              "title": "本班次能耗",
              "value": "1247.8",
              "unit": "kWh"
            },
            "bindingModels": [
              {
                "id": "bind-detail-energy",
                "sourceType": "tag",
                "sourceRef": "energy_kwh",
                "sourcePath": "value",
                "targetProperty": "value",
                "enabled": true,
                "options": {
                  "fallback": 1247.8,
                  "valueType": "number"
                }
              }
            ],
            "actionModels": []
          },
          {
            "id": "detail-trend-panel-1",
            "type": "IndustrialTrendPanel",
            "x": 92,
            "y": 388,
            "width": 552,
            "height": 220,
            "properties": {
              "title": "能耗趋势",
              "summaryValue": "1247.8",
              "summaryLabel": "kWh"
            },
            "bindingModels": [
              {
                "id": "bind-detail-trend-summary",
                "sourceType": "tag",
                "sourceRef": "energy_kwh",
                "sourcePath": "value",
                "targetProperty": "summaryValue",
                "enabled": true,
                "options": {
                  "fallback": 1247.8,
                  "valueType": "number"
                }
              }
            ],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
