{
  "schemaVersion": "1.0.0",
  "metadata": {
    "id": "f47ac10b-58cc-4372-a567-0e02b2c3d479",
    "name": "泵站监控样例工程",
    "description": "模型驱动看板样例：指标卡 + 水泵，绑定 pressure/flow_rate/motor_status 实时标签。",
    "industry": "water-treatment",
    "scenario": "pump-station-monitoring"
  },
  "revision": {
    "revisionId": "9c5b1e2d-7f3a-4b21-9d4e-1a2b3c4d5e6f",
    "sequence": 1,
    "parentRevision": null,
    "committedAt": "2026-10-20T00:00:00Z",
    "committedBy": "huayan-example",
    "changeSummary": "model-driven dashboard: metric cards + pump with bindingModels"
  },
  "content": {
    "presentation": {
      "entryPageId": "page-pump-station",
      "designResolution": {
        "width": 1920,
        "height": 1080
      },
      "pages": [
        {
          "id": "page-pump-station",
          "title": "泵站监控总览",
          "width": 1920,
          "height": 1080,
          "background": {
            "color": "#0b1220"
          },
          "items": [
            {
              "id": "metric-pressure",
              "assetId": "component.industrial.metric-card",
              "type": "IndustrialMetricCard",
              "x": 173,
              "y": 162,
              "width": 432,
              "height": 216,
              "properties": {
                "title": "出口压力",
                "unit": "MPa",
                "value": 1.28,
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.pressure",
                  "sourceType": "tag",
                  "sourceRef": "pressure",
                  "sourcePath": "value",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": 1.28,
                    "valueType": "double"
                  }
                }
              ],
              "bindableProperties": [
                "pressure",
                "flow",
                "level",
                "temperature",
                "status",
                "quality"
              ]
            },
            {
              "id": "metric-flow",
              "assetId": "component.industrial.metric-card",
              "type": "IndustrialMetricCard",
              "x": 648,
              "y": 162,
              "width": 432,
              "height": 216,
              "properties": {
                "title": "实时流量",
                "unit": "m³/h",
                "value": 86.5,
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.flow",
                  "sourceType": "tag",
                  "sourceRef": "flow_rate",
                  "sourcePath": "value",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": 86.5,
                    "valueType": "double"
                  }
                }
              ],
              "bindableProperties": [
                "pressure",
                "flow",
                "level",
                "temperature",
                "status",
                "quality"
              ]
            },
            {
              "id": "pump-01",
              "assetId": "component.industrial.pump",
              "type": "IndustrialPump",
              "x": 1242,
              "y": 504,
              "width": 396,
              "height": 270,
              "properties": {
                "title": "1# 排水泵",
                "dischargePressure": 1.28,
                "flowRate": 86.5,
                "isRunning": true,
                "hasAlarm": false,
                "currentState": 0
              },
              "bindingModels": [
                {
                  "id": "bm.pump.pressure",
                  "sourceType": "tag",
                  "sourceRef": "pressure",
                  "sourcePath": "value",
                  "targetProperty": "dischargePressure",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": 1.28,
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.pump.flow",
                  "sourceType": "tag",
                  "sourceRef": "flow_rate",
                  "sourcePath": "value",
                  "targetProperty": "flowRate",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": 86.5,
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.pump.running",
                  "sourceType": "tag",
                  "sourceRef": "motor_status",
                  "sourcePath": "value",
                  "targetProperty": "isRunning",
                  "enabled": true,
                  "transformExpression": "value === 1",
                  "options": {
                    "fallback": true,
                    "valueType": "bool"
                  }
                },
                {
                  "id": "bm.pump.alarm",
                  "sourceType": "tag",
                  "sourceRef": "motor_status",
                  "sourcePath": "value",
                  "targetProperty": "hasAlarm",
                  "enabled": true,
                  "transformExpression": "value === 2",
                  "options": {
                    "fallback": false,
                    "valueType": "bool"
                  }
                }
              ],
              "bindableProperties": [
                "runState",
                "faultState",
                "power",
                "frequency",
                "speed",
                "status"
              ]
            },
            {
              "id": "labeled-pressure",
              "assetId": "component.industrial.labeled-value",
              "type": "IndustrialLabeledValue",
              "x": 173,
              "y": 414,
              "width": 432,
              "height": 115,
              "properties": {
                "label": "出口压力",
                "unit": "MPa",
                "value": "1.28",
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.lv.value",
                  "sourceType": "tag",
                  "sourceRef": "pressure",
                  "sourcePath": "value",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "value == null ? \"\" : Number(value).toFixed(2)",
                  "options": {
                    "fallback": "1.28",
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.lv.status",
                  "sourceType": "tag",
                  "sourceRef": "motor_status",
                  "sourcePath": "value",
                  "targetProperty": "status",
                  "enabled": true,
                  "transformExpression": "value === 2 ? \"alarm\" : \"normal\"",
                  "options": {
                    "fallback": "normal",
                    "valueType": "string"
                  }
                }
              ],
              "bindableProperties": [
                "value",
                "status",
                "quality"
              ]
            },
            {
              "id": "status-motor",
              "assetId": "component.industrial.status-light",
              "type": "IndustrialStatusLight",
              "x": 1242,
              "y": 828,
              "width": 288,
              "height": 58,
              "properties": {
                "label": "1#泵状态",
                "showLabel": true,
                "state": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.status.state",
                  "sourceType": "tag",
                  "sourceRef": "motor_status",
                  "sourcePath": "value",
                  "targetProperty": "state",
                  "enabled": true,
                  "transformExpression": "value === 2 ? \"alarm\" : (value === 0 ? \"stopped\" : \"normal\")",
                  "options": {
                    "fallback": "normal",
                    "valueType": "string"
                  }
                }
              ],
              "bindableProperties": [
                "runState",
                "faultState",
                "status"
              ]
            },
            {
              "id": "quality-pressure",
              "assetId": "component.industrial.labeled-value",
              "type": "IndustrialLabeledValue",
              "x": 173,
              "y": 558,
              "width": 432,
              "height": 101,
              "properties": {
                "label": "压力数据质量",
                "unit": "",
                "value": "good",
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.quality.value",
                  "sourceType": "tag",
                  "sourceRef": "pressure",
                  "sourcePath": "quality",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": "good",
                    "valueType": "string"
                  }
                }
              ],
              "bindableProperties": [
                "value",
                "status",
                "quality"
              ]
            }
          ]
        }
      ]
    },
    "data": {
      "tags": [
        {
          "name": "pressure",
          "dataType": "double",
          "value": 1.28,
          "unit": "MPa",
          "quality": "good",
          "description": "出口压力"
        },
        {
          "name": "flow_rate",
          "dataType": "double",
          "value": 86.5,
          "unit": "m³/h",
          "description": "实时流量"
        },
        {
          "name": "motor_status",
          "dataType": "int",
          "value": 1,
          "description": "1#泵电机状态（0=停止 / 1=运行 / 2=故障）"
        }
      ],
      "dataSources": []
    }
  }
}