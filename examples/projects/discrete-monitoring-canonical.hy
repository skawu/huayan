{
  "schemaVersion": "1.0.0",
  "metadata": {
    "id": "a6201222-0000-4000-8000-000000000201",
    "name": "离散制造电机监测",
    "description": "只读参考工程候选；对象与应用模型为设计期草稿，现有画面使用独立标签绑定，未配置现场数据源。",
    "industry": "discrete-manufacturing",
    "scenario": "motor-monitoring"
  },
  "revision": {
    "revisionId": "a6201222-0000-4000-8000-000000000204",
    "sequence": 3,
    "parentRevision": "a6201222-0000-4000-8000-000000000203",
    "sourceRevision": null,
    "committedAt": "2026-12-22T00:00:00Z",
    "committedBy": "designer",
    "changeSummary": "建立设计期成员连接及画面表现引用，未接入现场数据源"
  },
  "content": {
    "definitions": {
      "objectTypes": [
        {
          "id": "a6201222-0000-4000-8000-000000000220",
          "name": "工业电机",
          "kind": "atomic",
          "members": [
            {
              "id": "a6201222-0000-4000-8000-000000000210",
              "name": "电流",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000211",
              "name": "转速",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000212",
              "name": "温度",
              "category": "measurement",
              "configurable": false,
              "valueType": "number"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000213",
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
          "id": "a6201222-0000-4000-8000-000000000222",
          "name": "离散制造电机监测",
          "roles": [
            {
              "id": "a6201222-0000-4000-8000-000000000221",
              "name": "监测设备",
              "min": 1,
              "max": 2,
              "typeRef": {
                "id": "a6201222-0000-4000-8000-000000000220",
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
          "id": "a6201222-0000-4000-8000-000000000230",
          "name": "DISCRETE-1",
          "parameterValues": {},
          "status": "draft",
          "typeRef": {
            "id": "a6201222-0000-4000-8000-000000000220",
            "version": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000231",
          "name": "DISCRETE-2",
          "parameterValues": {},
          "status": "draft",
          "typeRef": {
            "id": "a6201222-0000-4000-8000-000000000220",
            "version": "1.0.0"
          }
        }
      ]
    },
    "applications": {
      "applicationInstances": [
        {
          "id": "a6201222-0000-4000-8000-000000000240",
          "name": "离散制造电机监测",
          "definitionRef": {
            "id": "a6201222-0000-4000-8000-000000000222",
            "version": "1.0.0"
          },
          "status": "draft",
          "roleAssignments": [
            {
              "id": "a6201222-0000-4000-8000-000000000241",
              "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
              "roleId": "a6201222-0000-4000-8000-000000000221"
            },
            {
              "id": "a6201222-0000-4000-8000-000000000242",
              "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
              "roleId": "a6201222-0000-4000-8000-000000000221"
            }
          ]
        }
      ]
    },
    "presentation": {
      "entryPageId": "page-discrete",
      "designResolution": {
        "width": 1920,
        "height": 1080
      },
      "pages": [
        {
          "id": "page-discrete",
          "title": "离散制造电机监测",
          "width": 1920,
          "height": 1080,
          "background": {
            "color": "#0b1220"
          },
          "items": [
            {
              "id": "discrete-1",
              "assetId": "component.industrial.motor",
              "type": "IndustrialMotor",
              "x": 160,
              "y": 200,
              "width": 720,
              "height": 360,
              "properties": {
                "title": "工业电机",
                "unitName": "DISCRETE-1"
              },
              "bindingModels": [
                {
                  "id": "bm.discrete1.current",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete1.current",
                  "sourcePath": "value",
                  "targetProperty": "current",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.discrete1.rpm",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete1.rpm",
                  "sourcePath": "value",
                  "targetProperty": "rpm",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.discrete1.temperature",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete1.temperature",
                  "sourcePath": "value",
                  "targetProperty": "temperature",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.discrete1.isRunning",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete1.isRunning",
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
              "fromAssetCatalog": true,
              "memberPresentationRefs": [
                {
                  "id": "a6201222-0000-4000-8000-000000000290",
                  "connectionId": "a6201222-0000-4000-8000-000000000270",
                  "memberId": "a6201222-0000-4000-8000-000000000210",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
                  "status": "draft",
                  "targetProperty": "current"
                },
                {
                  "id": "a6201222-0000-4000-8000-000000000291",
                  "connectionId": "a6201222-0000-4000-8000-000000000271",
                  "memberId": "a6201222-0000-4000-8000-000000000211",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
                  "status": "draft",
                  "targetProperty": "rpm"
                },
                {
                  "id": "a6201222-0000-4000-8000-000000000292",
                  "connectionId": "a6201222-0000-4000-8000-000000000272",
                  "memberId": "a6201222-0000-4000-8000-000000000212",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
                  "status": "draft",
                  "targetProperty": "temperature"
                },
                {
                  "id": "a6201222-0000-4000-8000-000000000293",
                  "connectionId": "a6201222-0000-4000-8000-000000000273",
                  "memberId": "a6201222-0000-4000-8000-000000000213",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
                  "status": "draft",
                  "targetProperty": "isRunning"
                }
              ]
            },
            {
              "id": "discrete-2",
              "assetId": "component.industrial.motor",
              "type": "IndustrialMotor",
              "x": 960,
              "y": 200,
              "width": 720,
              "height": 360,
              "properties": {
                "title": "工业电机",
                "unitName": "DISCRETE-2"
              },
              "bindingModels": [
                {
                  "id": "bm.discrete2.current",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete2.current",
                  "sourcePath": "value",
                  "targetProperty": "current",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.discrete2.rpm",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete2.rpm",
                  "sourcePath": "value",
                  "targetProperty": "rpm",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.discrete2.temperature",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete2.temperature",
                  "sourcePath": "value",
                  "targetProperty": "temperature",
                  "transformExpression": "",
                  "options": {
                    "valueType": "double"
                  }
                },
                {
                  "id": "bm.discrete2.isRunning",
                  "enabled": true,
                  "sourceType": "tag",
                  "sourceRef": "discrete2.isRunning",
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
              "fromAssetCatalog": true,
              "memberPresentationRefs": [
                {
                  "id": "a6201222-0000-4000-8000-000000000295",
                  "connectionId": "a6201222-0000-4000-8000-000000000280",
                  "memberId": "a6201222-0000-4000-8000-000000000210",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
                  "status": "draft",
                  "targetProperty": "current"
                },
                {
                  "id": "a6201222-0000-4000-8000-000000000296",
                  "connectionId": "a6201222-0000-4000-8000-000000000281",
                  "memberId": "a6201222-0000-4000-8000-000000000211",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
                  "status": "draft",
                  "targetProperty": "rpm"
                },
                {
                  "id": "a6201222-0000-4000-8000-000000000297",
                  "connectionId": "a6201222-0000-4000-8000-000000000282",
                  "memberId": "a6201222-0000-4000-8000-000000000212",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
                  "status": "draft",
                  "targetProperty": "temperature"
                },
                {
                  "id": "a6201222-0000-4000-8000-000000000298",
                  "connectionId": "a6201222-0000-4000-8000-000000000283",
                  "memberId": "a6201222-0000-4000-8000-000000000213",
                  "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
                  "status": "draft",
                  "targetProperty": "isRunning"
                }
              ]
            }
          ]
        }
      ]
    },
    "data": {
      "dataSources": [],
      "tags": [
        {
          "name": "discrete1.current",
          "dataType": "double",
          "description": "电流",
          "unit": "A",
          "id": "a6201222-0000-4000-8000-000000000250"
        },
        {
          "name": "discrete1.rpm",
          "dataType": "double",
          "description": "转速",
          "unit": "RPM",
          "id": "a6201222-0000-4000-8000-000000000251"
        },
        {
          "name": "discrete1.temperature",
          "dataType": "double",
          "description": "温度",
          "unit": "°C",
          "id": "a6201222-0000-4000-8000-000000000252"
        },
        {
          "name": "discrete1.isRunning",
          "dataType": "bool",
          "description": "运行状态",
          "unit": "",
          "id": "a6201222-0000-4000-8000-000000000253"
        },
        {
          "name": "discrete2.current",
          "dataType": "double",
          "description": "电流",
          "unit": "A",
          "id": "a6201222-0000-4000-8000-000000000260"
        },
        {
          "name": "discrete2.rpm",
          "dataType": "double",
          "description": "转速",
          "unit": "RPM",
          "id": "a6201222-0000-4000-8000-000000000261"
        },
        {
          "name": "discrete2.temperature",
          "dataType": "double",
          "description": "温度",
          "unit": "°C",
          "id": "a6201222-0000-4000-8000-000000000262"
        },
        {
          "name": "discrete2.isRunning",
          "dataType": "bool",
          "description": "运行状态",
          "unit": "",
          "id": "a6201222-0000-4000-8000-000000000263"
        }
      ],
      "objectMemberConnections": [
        {
          "id": "a6201222-0000-4000-8000-000000000270",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000241",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000250"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000210",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000271",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000241",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000251"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000211",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000272",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000241",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000252"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000212",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000273",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000241",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000253"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000213",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000230",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000280",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000242",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000260"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000210",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000281",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000242",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000261"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000211",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000282",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000242",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000262"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000212",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
            "typeVersion": "1.0.0"
          }
        },
        {
          "id": "a6201222-0000-4000-8000-000000000283",
          "applicationInstanceId": "a6201222-0000-4000-8000-000000000240",
          "roleAssignmentId": "a6201222-0000-4000-8000-000000000242",
          "direction": "Read",
          "formation": "Direct",
          "resolution": "Unresolved",
          "source": {
            "kind": "projectPoint",
            "pointId": "a6201222-0000-4000-8000-000000000263"
          },
          "target": {
            "memberId": "a6201222-0000-4000-8000-000000000213",
            "objectInstanceId": "a6201222-0000-4000-8000-000000000231",
            "typeVersion": "1.0.0"
          }
        }
      ]
    },
    "monitoring": {
      "trendConfigs": []
    }
  }
}
