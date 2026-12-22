{
  "schemaVersion": "1.0.0",
  "metadata": {
    "id": "a6201222-0000-4000-8000-000000000101",
    "name": "物料输送监测",
    "description": "只读参考工程候选；对象与应用模型为设计期草稿，现有画面使用独立标签绑定，未配置现场数据源。",
    "industry": "material-handling",
    "scenario": "conveyor-monitoring"
  },
  "revision": {
    "revisionId": "a6201222-0000-4000-8000-000000000103",
    "sequence": 2,
    "parentRevision": "a6201222-0000-4000-8000-000000000102",
    "sourceRevision": null,
    "committedAt": "2026-12-22T00:00:00Z",
    "committedBy": "designer",
    "changeSummary": "补充设计期对象与应用模型，尚未建立成员运行投影"
  },
  "content": {
    "definitions": {
      "objectTypes": [
        {
          "id": "a6201222-0000-4000-8000-000000000120",
          "name": "带式输送机",
          "kind": "atomic",
          "members": [
            {
              "id": "a6201222-0000-4000-8000-000000000110",
              "name": "带速",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000111",
              "name": "跑偏状态",
              "category": "measurement",
              "configurable": false,
              "valueType": "boolean"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000112",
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
          "id": "a6201222-0000-4000-8000-000000000122",
          "name": "物料输送监测",
          "roles": [
            {
              "id": "a6201222-0000-4000-8000-000000000121",
              "name": "监测设备",
              "min": 1,
              "max": 2,
              "typeRef": {
                "id": "a6201222-0000-4000-8000-000000000120",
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
          "id": "a6201222-0000-4000-8000-000000000130",
          "name": "CONVEYOR-1",
          "parameterValues": {},
          "status": "draft",
          "typeRef": {
            "id": "a6201222-0000-4000-8000-000000000120",
            "version": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000131",
          "name": "CONVEYOR-2",
          "parameterValues": {},
          "status": "draft",
          "typeRef": {
            "id": "a6201222-0000-4000-8000-000000000120",
            "version": "1.0.0"
          }
        }
      ]
    },
    "applications": {
      "applicationInstances": [
        {
          "id": "a6201222-0000-4000-8000-000000000140",
          "name": "物料输送监测",
          "definitionRef": {
            "id": "a6201222-0000-4000-8000-000000000122",
            "version": "1.0.0"
          },
          "status": "draft",
          "roleAssignments": [
            {
              "id": "a6201222-0000-4000-8000-000000000141",
              "objectInstanceId": "a6201222-0000-4000-8000-000000000130",
              "roleId": "a6201222-0000-4000-8000-000000000121"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000142",
              "objectInstanceId": "a6201222-0000-4000-8000-000000000131",
              "roleId": "a6201222-0000-4000-8000-000000000121"
            }
          ]
        }
      ]
    },
    "presentation": {
      "entryPageId": "page-conveyor",
      "designResolution": {
        "width": 1920,
        "height": 1080
      },
      "pages": [
        {
          "id": "page-conveyor",
          "title": "物料输送监测",
          "width": 1920,
          "height": 1080,
          "background": {
            "color": "#0b1220"
          },
          "items": [
            {
              "id": "conveyor-1",
              "assetId": "component.industrial.belt-conveyor",
              "type": "IndustrialBeltConveyor",
              "x": 160,
              "y": 200,
              "width": 720,
              "height": 360,
              "properties": {
                "title": "带式输送机",
                "unitName": "CONVEYOR-1"
              },
              "bindingModels": [
                {
                  "id": "bm.conveyor1.speed",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "conveyor1.speed",
                  "sourcePath": "value",
                  "targetProperty": "speed",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.conveyor1.deviation",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "conveyor1.deviation",
                  "sourcePath": "value",
                  "targetProperty": "deviation",
                  "transformExpression": "",
                  "options": {
                    "valueType": "bool"
                  }
                },
                {
                  "id": "bm.conveyor1.isRunning",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "conveyor1.isRunning",
                  "sourcePath": "value",
                  "targetProperty": "isRunning",
                  "transformExpression": "",
                  "options": {
                    "valueType": "bool"
                  }
                }
              ],
              "bindableProperties": [
                "speed",
                "deviation",
                "isRunning"
              ],
              "bindings": [],
              "designerEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml",
              "runtimeEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml",
              "sourceVersion": "0.1.0",
              "fromAssetCatalog": true
            },
            {
              "id": "conveyor-2",
              "assetId": "component.industrial.belt-conveyor",
              "type": "IndustrialBeltConveyor",
              "x": 960,
              "y": 200,
              "width": 720,
              "height": 360,
              "properties": {
                "title": "带式输送机",
                "unitName": "CONVEYOR-2"
              },
              "bindingModels": [
                {
                  "id": "bm.conveyor2.speed",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "conveyor2.speed",
                  "sourcePath": "value",
                  "targetProperty": "speed",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.conveyor2.deviation",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "conveyor2.deviation",
                  "sourcePath": "value",
                  "targetProperty": "deviation",
                  "transformExpression": "",
                  "options": {
                    "valueType": "bool"
                  }
                },
                {
                  "id": "bm.conveyor2.isRunning",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "conveyor2.isRunning",
                  "sourcePath": "value",
                  "targetProperty": "isRunning",
                  "transformExpression": "",
                  "options": {
                    "valueType": "bool"
                  }
                }
              ],
              "bindableProperties": [
                "speed",
                "deviation",
                "isRunning"
              ],
              "bindings": [],
              "designerEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml",
              "runtimeEntryUri": "qrc:/apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml",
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
          "name": "conveyor1.speed",
          "dataType": "double",
          "description": "带速",
          "unit": "m/s"
        },
        {
          "name": "conveyor1.deviation",
          "dataType": "bool",
          "description": "跑偏状态",
          "unit": ""
        },
        {
          "name": "conveyor1.isRunning",
          "dataType": "bool",
          "description": "运行状态",
          "unit": ""
        },
        {
          "name": "conveyor2.speed",
          "dataType": "double",
          "description": "带速",
          "unit": "m/s"
        },
        {
          "name": "conveyor2.deviation",
          "dataType": "bool",
          "description": "跑偏状态",
          "unit": ""
        },
        {
          "name": "conveyor2.isRunning",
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
