{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "schemaVersion": "1.0.0",
    "projectId": "minimal-demo",
    "name": "Runtime Minimal Demo",
    "entryPageId": "page-main",
    "designResolution": { "width": 1280, "height": 720 },
    "tags": [
      { "name": "temperature", "dataType": "double", "value": 23.5, "description": "温度模拟值" },
      { "name": "pressure", "dataType": "double", "value": 0.8, "description": "压力模拟值" },
      { "name": "motor_status", "dataType": "string", "value": "运行", "description": "电机状态" }
    ],
    "pages": [
      {
        "id": "page-main",
        "title": "Minimal Demo",
        "width": 1280,
        "height": 720,
        "background": { "color": "#1a1a2e" },
        "items": [
          {
            "id": "card-temp",
            "type": "HyMetricCard",
            "x": 20, "y": 20, "width": 240, "height": 120,
            "properties": { "title": "温度", "value": "23.5", "unit": "°C" },
            "bindingModels": [
              {
                "id": "card-temp-bind",
                "sourceType": "tag",
                "sourceRef": "temperature",
                "sourcePath": "value",
                "targetProperty": "value"
              }
            ]
          },
          {
            "id": "card-pressure",
            "type": "HyMetricCard",
            "x": 280, "y": 20, "width": 240, "height": 120,
            "properties": { "title": "压力", "value": "0.8", "unit": "MPa" },
            "bindingModels": [
              {
                "id": "card-pressure-bind",
                "sourceType": "tag",
                "sourceRef": "pressure",
                "sourcePath": "value",
                "targetProperty": "value"
              }
            ]
          },
          {
            "id": "card-motor",
            "type": "HyStatusCard",
            "x": 540, "y": 20, "width": 240, "height": 120,
            "properties": { "title": "电机状态", "status": "运行" },
            "bindingModels": [
              {
                "id": "card-motor-bind",
                "sourceType": "tag",
                "sourceRef": "motor_status",
                "sourcePath": "value",
                "targetProperty": "status"
              }
            ]
          }
        ]
      }
    ],
    "theme": {}
  },
  "metadata": {
    "name": "Runtime Minimal Demo",
    "industry": "demo",
    "targetRuntime": "0.1.0.0"
  }
}
