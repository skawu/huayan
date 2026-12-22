{
  "schemaVersion": "1.0.0",
  "metadata": {
    "id": "a6201222-0000-4000-8000-000000000301",
    "name": "公用工程动力设备监测",
    "description": "只读参考工程候选；未配置现场数据源，不预置观测值。",
    "industry": "utilities",
    "scenario": "utility-drive-monitoring"
  },
  "revision": {
    "revisionId": "a6201222-0000-4000-8000-000000000302",
    "sequence": 1,
    "parentRevision": null,
    "sourceRevision": null,
    "committedAt": "2026-12-22T00:00:00Z",
    "committedBy": "designer",
    "changeSummary": "创建参考工程候选"
  },
  "content": {
    "definitions": {
      "applicationDefinitions": [],
      "objectTypes": []
    },
    "objects": {
      "instances": []
    },
    "applications": {
      "applicationInstances": []
    },
    "presentation": {
      "entryPageId": "page-utilities",
      "designResolution": {
        "width": 1920,
        "height": 1080
      },
      "pages": [
        {
          "id": "page-utilities",
          "title": "公用工程动力设备监测",
          "width": 1920,
          "height": 1080,
          "background": {
            "color": "#0b1220"
          },
          "items": [
            {
              "id": "utilities-1",
              "assetId": "component.industrial.motor",
              "type": "IndustrialMotor",
              "x": 160,
              "y": 200,
              "width": 720,
              "height": 360,
              "properties": {
                "title": "工业电机",
                "unitName": "UTILITIES-1"
              },
              "bindingModels": [
                {
                  "id": "bm.utilities1.current",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities1.current",
                  "sourcePath": "value",
                  "targetProperty": "current",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.utilities1.rpm",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities1.rpm",
                  "sourcePath": "value",
                  "targetProperty": "rpm",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.utilities1.temperature",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities1.temperature",
                  "sourcePath": "value",
                  "targetProperty": "temperature",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.utilities1.isRunning",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities1.isRunning",
                  "sourcePath": "value",
                  "targetProperty": "isRunning",
                  "transformExpression": "",
                  "options": {
                    "valueType": "bool"
                  }
                }
              ],
              "bindableProperties": [
                "current",
                "rpm",
                "temperature",
                "isRunning"
              ],
              "bindings": [],
              "designerEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialMotor.qml",
              "runtimeEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialMotor.qml",
              "sourceVersion": "0.1.0",
              "fromAssetCatalog": true
            },
            {
              "id": "utilities-2",
              "assetId": "component.industrial.motor",
              "type": "IndustrialMotor",
              "x": 960,
              "y": 200,
              "width": 720,
              "height": 360,
              "properties": {
                "title": "工业电机",
                "unitName": "UTILITIES-2"
              },
              "bindingModels": [
                {
                  "id": "bm.utilities2.current",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities2.current",
                  "sourcePath": "value",
                  "targetProperty": "current",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.utilities2.rpm",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities2.rpm",
                  "sourcePath": "value",
                  "targetProperty": "rpm",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.utilities2.temperature",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities2.temperature",
                  "sourcePath": "value",
                  "targetProperty": "temperature",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.utilities2.isRunning",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "utilities2.isRunning",
                  "sourcePath": "value",
                  "targetProperty": "isRunning",
                  "transformExpression": "",
                  "options": {
                    "valueType": "bool"
                  }
                }
              ],
              "bindableProperties": [
                "current",
                "rpm",
                "temperature",
                "isRunning"
              ],
              "bindings": [],
              "designerEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialMotor.qml",
              "runtimeEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialMotor.qml",
              "sourceVersion": "0.1.0",
              "fromAssetCatalog": true
            }
          ]
        }
      ]
    },
    "data": {
      "dataSources": [],
      "tags": [
        {
          "name": "utilities1.current",
          "dataType": "double",
          "description": "电流",
          "unit": "A"
        },
        {
          "name": "utilities1.rpm",
          "dataType": "double",
          "description": "转速",
          "unit": "RPM"
        },
        {
          "name": "utilities1.temperature",
          "dataType": "double",
          "description": "温度",
          "unit": "°C"
        },
        {
          "name": "utilities1.isRunning",
          "dataType": "bool",
          "description": "运行状态",
          "unit": ""
        },
        {
          "name": "utilities2.current",
          "dataType": "double",
          "description": "电流",
          "unit": "A"
        },
        {
          "name": "utilities2.rpm",
          "dataType": "double",
          "description": "转速",
          "unit": "RPM"
        },
        {
          "name": "utilities2.temperature",
          "dataType": "double",
          "description": "温度",
          "unit": "°C"
        },
        {
          "name": "utilities2.isRunning",
          "dataType": "bool",
          "description": "运行状态",
          "unit": ""
        }
      ]
    },
    "monitoring": {
      "trendConfigs": []
    }
  }
}
