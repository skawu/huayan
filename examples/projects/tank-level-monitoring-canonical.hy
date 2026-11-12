{
  "schemaVersion": "1.0.0",
  "metadata": {
    "id": "c0a8e1f2-3b4d-4e5f-8a9b-1c2d3e4f5a6b",
    "name": "储罐液位监控样例工程",
    "description": "非泵代表性场景：储罐液位 + 温度 + 溢流状态，绑定 tank_level/temperature/overflow_status 实时标签。",
    "industry": "chemical",
    "scenario": "tank-level-monitoring"
  },
  "revision": {
    "revisionId": "d4e5f6a7-1234-4b56-9c7d-2e3f4a5b6c7d",
    "sequence": 0,
    "parentRevision": null,
    "committedAt": "2026-10-20T00:00:00Z",
    "committedBy": "huayan-example",
    "changeSummary": "model-driven dashboard: metric cards + tank status light with bindingModels"
  },
  "content": {
    "presentation": {
      "entryPageId": "page-tank-level",
      "designResolution": {
        "width": 1920,
        "height": 1080
      },
      "pages": [
        {
          "id": "page-tank-level",
          "title": "储罐液位监控总览",
          "width": 1920,
          "height": 1080,
          "background": {
            "color": "#0b1220"
          },
          "items": [
            {
              "id": "metric-level",
              "assetId": "component.industrial.metric-card",
              "type": "IndustrialMetricCard",
              "x": 173,
              "y": 162,
              "width": 432,
              "height": 216,
              "properties": {
                "title": "储罐液位",
                "unit": "m",
                "value": 4.82,
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.level",
                  "sourceType": "tag",
                  "sourceRef": "tank_level",
                  "sourcePath": "value",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": 4.82,
                    "valueType": "double"
                  }
                }
              ],
              "bindableProperties": [
                "level",
                "volume",
                "temperature",
                "status",
                "quality"
              ]
            },
            {
              "id": "metric-temperature",
              "assetId": "component.industrial.metric-card",
              "type": "IndustrialMetricCard",
              "x": 648,
              "y": 162,
              "width": 432,
              "height": 216,
              "properties": {
                "title": "罐内温度",
                "unit": "°C",
                "value": 38.6,
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.temperature",
                  "sourceType": "tag",
                  "sourceRef": "temperature",
                  "sourcePath": "value",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "",
                  "options": {
                    "fallback": 38.6,
                    "valueType": "double"
                  }
                }
              ],
              "bindableProperties": [
                "level",
                "volume",
                "temperature",
                "status",
                "quality"
              ]
            },
            {
              "id": "status-overflow",
              "assetId": "component.industrial.status-light",
              "type": "IndustrialStatusLight",
              "x": 173,
              "y": 558,
              "width": 288,
              "height": 58,
              "properties": {
                "label": "溢流状态",
                "showLabel": true,
                "state": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.overflow.state",
                  "sourceType": "tag",
                  "sourceRef": "overflow_status",
                  "sourcePath": "value",
                  "targetProperty": "state",
                  "enabled": true,
                  "transformExpression": "value === 2 ? \"alarm\" : (value === 1 ? \"warning\" : \"normal\")",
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
              "id": "labeled-level",
              "assetId": "component.industrial.labeled-value",
              "type": "IndustrialLabeledValue",
              "x": 173,
              "y": 414,
              "width": 432,
              "height": 115,
              "properties": {
                "label": "储罐液位",
                "unit": "m",
                "value": "4.82",
                "status": "normal"
              },
              "bindingModels": [
                {
                  "id": "bm.lv.value",
                  "sourceType": "tag",
                  "sourceRef": "tank_level",
                  "sourcePath": "value",
                  "targetProperty": "value",
                  "enabled": true,
                  "transformExpression": "value == null ? \"\" : Number(value).toFixed(2)",
                  "options": {
                    "fallback": "4.82",
                    "valueType": "double"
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
          "name": "tank_level",
          "dataType": "double",
          "value": 4.82,
          "unit": "m",
          "quality": "good",
          "description": "1#储罐液位"
        },
        {
          "name": "temperature",
          "dataType": "double",
          "value": 38.6,
          "unit": "°C",
          "description": "1#储罐温度"
        },
        {
          "name": "overflow_status",
          "dataType": "int",
          "value": 0,
          "description": "溢流状态（0=正常 / 1=偏高 / 2=溢流报警）"
        }
      ],
      "dataSources": []
    }
  }
}
