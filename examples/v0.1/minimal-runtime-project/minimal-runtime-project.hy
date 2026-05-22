{
  "schemaVersion": "1.1",
  "projectId": "minimal-runtime-project",
  "name": "V0.1 Minimal Runtime Project",
  "entryPageId": "page-overview",
  "designResolution": {
    "width": 1280,
    "height": 720
  },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5, "description": "温度模拟值" },
    { "name": "pressure", "dataType": "double", "value": 0.8, "description": "压力模拟值" },
    { "name": "motor_status", "dataType": "string", "value": "运行", "description": "电机状态" },
    { "name": "flow_rate", "dataType": "double", "value": 12.6, "description": "流量" },
    { "name": "vibration", "dataType": "double", "value": 0.15, "description": "振动值" },
    { "name": "power_consumption", "dataType": "double", "value": 45.2, "description": "功率消耗" }
  ],
  "pages": [
    {
      "id": "page-overview",
      "title": "Overview",
      "width": 1280,
      "height": 720,
      "background": { "color": "#08111a" },
      "items": [
        {
          "id": "card-temp",
          "type": "IndustrialMetricCard",
          "x": 20, "y": 20, "width": 240, "height": 120,
          "properties": { "title": "温度", "value": "23.5", "unit": "°C" },
          "bindingModels": [
            {
              "id": "bind-temp",
              "sourceType": "tag",
              "sourceRef": "temperature",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ]
        },
        {
          "id": "card-pressure",
          "type": "IndustrialMetricCard",
          "x": 280, "y": 20, "width": 240, "height": 120,
          "properties": { "title": "压力", "value": "0.8", "unit": "MPa" },
          "bindingModels": [
            {
              "id": "bind-pressure",
              "sourceType": "tag",
              "sourceRef": "pressure",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ]
        },
        {
          "id": "card-motor",
          "type": "IndustrialStatusCard",
          "x": 540, "y": 20, "width": 240, "height": 120,
          "properties": { "title": "电机状态", "status": "运行" },
          "bindingModels": [
            {
              "id": "bind-motor",
              "sourceType": "tag",
              "sourceRef": "motor_status",
              "sourcePath": "value",
              "targetProperty": "status"
            }
          ]
        },
        {
          "id": "card-flow",
          "type": "IndustrialMetricCard",
          "x": 20, "y": 160, "width": 240, "height": 120,
          "properties": { "title": "流量", "value": "12.6", "unit": "m³/h" },
          "bindingModels": [
            {
              "id": "bind-flow",
              "sourceType": "tag",
              "sourceRef": "flow_rate",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ]
        },
        {
          "id": "card-vibration",
          "type": "IndustrialMetricCard",
          "x": 280, "y": 160, "width": 240, "height": 120,
          "properties": { "title": "振动", "value": "0.15", "unit": "mm/s" },
          "bindingModels": [
            {
              "id": "bind-vibration",
              "sourceType": "tag",
              "sourceRef": "vibration",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ]
        },
        {
          "id": "card-power",
          "type": "IndustrialMetricCard",
          "x": 540, "y": 160, "width": 240, "height": 120,
          "properties": { "title": "功率消耗", "value": "45.2", "unit": "kW" },
          "bindingModels": [
            {
              "id": "bind-power",
              "sourceType": "tag",
              "sourceRef": "power_consumption",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ]
        }
      ]
    }
  ]
}
