{
  "schemaVersion": "1.0.0",
  "metadata": {
    "id": "a6201222-0000-4000-8000-000000000301",
    "name": "公用工程动力设备监测",
    "description": "只读参考工程候选；对象与应用模型为设计期草稿，现有画面使用独立标签绑定，未配置现场数据源。",
    "industry": "utilities",
    "scenario": "utility-drive-monitoring"
  },
  "revision": {
    "revisionId": "a6201222-0000-4000-8000-000000000303",
    "sequence": 2,
    "parentRevision": "a6201222-0000-4000-8000-000000000302",
    "sourceRevision": null,
    "committedAt": "2026-12-22T00:00:00Z",
    "committedBy": "designer",
    "changeSummary": "补充设计期对象与应用模型，尚未建立成员运行投影"
  },
  "content": {
    "definitions": {
      "objectTypes": [
        {
          "id": "a6201222-0000-4000-8000-000000000320",
          "name": "工业电机",
          "kind": "atomic",
          "members": [
            {
              "id": "a6201222-0000-4000-8000-000000000310",
              "name": "电流",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000311",
              "name": "转速",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000312",
              "name": "温度",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000313",
              "name": "运行状态",
              "category": "measurement",
              "configurable": false,
              "valueType": "boolean"
            }
          ],
          "status": "draft",
          "version": "1.0.0"
        }
      ],
      "applicationDefinitions": [
        {
          "id": "a6201222-0000-4000-8000-000000000322",
          "name": "公用工程动力设备监测",
          "roles": [
            {
              "id": "a6201222-0000-4000-8000-000000000321",
              "name": "监测设备",
              "min": 1,
              "max": 2,
              "typeRef": {
                "id": "a6201222-0000-4000-8000-000000000320",
                "version": "1.0.0"
              }
            }
          ],
          "status": "draft",
          "version": "1.0.0"
        }
      ]
    },
    "objects": {
      "instances": [
        {
          "id": "a6201222-0000-4000-8000-000000000330",
          "name": "UTILITIES-1",
          "parameterValues": {},
          "status": "draft",
          "typeRef": {
            "id": "a6201222-0000-4000-8000-000000000320",
            "version": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000331",
          "name": "UTILITIES-2",
          "parameterValues": {},
          "status": "draft",
          "typeRef": {
            "id": "a6201222-0000-4000-8000-000000000320",
            "version": "1.0.0"
          }
        }
      ]
    },
    "applications": {
      "applicationInstances": [
        {
          "id": "a6201222-0000-4000-8000-000000000340",
          "name": "公用工程动力设备监测",
          "definitionRef": {
            "id": "a6201222-0000-4000-8000-000000000322",
            "version": "1.0.0"
          },
          "status": "draft",
          "roleAssignments": [
            {
              "id": "a6201222-0000-4000-8000-000000000341",
              "objectInstanceId": "a6201222-0000-4000-8000-000000000330",
              "roleId": "a6201222-0000-4000-8000-000000000321"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000342",
              "objectInstanceId": "a6201222-0000-4000-8000-000000000331",
              "roleId": "a6201222-0000-4000-8000-000000000321"
            }
          ]
        }
      ]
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
