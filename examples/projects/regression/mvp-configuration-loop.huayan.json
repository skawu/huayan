{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "configuration-mvp-phase-3",
    "description": "组态 MVP 闭环回归样例工程"
  },
  "project": {
    "projectId": "mvp-configuration-loop",
    "name": "组态 MVP 闭环工程",
    "entryPageId": "page-1",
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
        "name": "pressure",
        "dataType": "double",
        "value": 42.5,
        "description": "压力值",
        "isValid": true
      },
      {
        "name": "motor_status",
        "dataType": "string",
        "value": "运行",
        "description": "电机状态",
        "isValid": true
      },
      {
        "name": "valve_open",
        "dataType": "bool",
        "value": true,
        "description": "阀门开关状态",
        "isValid": true
      },
      {
        "name": "loop_writeback",
        "dataType": "string",
        "value": "待机",
        "description": "动作回写状态",
        "isValid": true
      }
    ],
    "pages": [
      {
        "id": "page-1",
        "title": "MVP 闭环验证页",
        "templateType": "video-p0",
        "width": 1920,
        "height": 1080,
        "background": {
          "color": "#08111b"
        },
        "items": [
          {
            "id": "status-card-1",
            "type": "IndustrialStatusCard",
            "x": 96,
            "y": 92,
            "width": 260,
            "height": 120,
            "zIndex": 0,
            "visible": true,
            "properties": {
              "title": "压力监控",
              "value": "0.0",
              "statusText": "正常",
              "fillColor": "#33c7a5",
              "libraryCategory": "Monitoring Blocks"
            },
            "bindingModels": [
              {
                "id": "binding-status-value",
                "targetProperty": "value",
                "sourceTag": "pressure",
                "expression": "toFixed(pressure, 1)",
                "enabled": true
              },
              {
                "id": "binding-status-text",
                "targetProperty": "statusText",
                "sourceTag": "motor_status",
                "expression": "motor_status",
                "enabled": true
              }
            ],
            "actionModels": [
              {
                "id": "action-set-status",
                "actionType": "setProperty",
                "trigger": "click",
                "targetId": "summary-strip-1",
                "payload": {
                  "property": "statusText",
                  "value": "已确认"
                },
                "enabled": true
              }
            ]
          },
          {
            "id": "summary-strip-1",
            "type": "IndustrialSummaryStrip",
            "x": 96,
            "y": 240,
            "width": 820,
            "height": 80,
            "zIndex": 1,
            "visible": true,
            "properties": {
              "title": "运行摘要",
              "statusText": "待确认",
              "value": "42.5",
              "libraryCategory": "Summary"
            },
            "bindingModels": [
              {
                "id": "binding-strip-value",
                "targetProperty": "value",
                "sourceTag": "pressure",
                "expression": "toString(pressure)",
                "enabled": true
              }
            ],
            "actionModels": [
              {
                "id": "action-strip-writeback",
                "actionType": "setProperty",
                "trigger": "click",
                "targetId": "status-card-1",
                "payload": {
                  "property": "statusText",
                  "value": "回写完成"
                },
                "enabled": true
              }
            ]
          }
        ]
      }
    ]
  }
}
