{
  "schemaVersion": "1.2",
  "projectId": "alarm-rule-demo",
  "name": "V0.2 Alarm Rule Demo",
  "entryPageId": "page-overview",
  "designResolution": {
    "width": 1280,
    "height": 720
  },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5, "description": "温度模拟值" },
    { "name": "pressure", "dataType": "double", "value": 0.8, "description": "压力模拟值" },
    { "name": "motor_status", "dataType": "string", "value": "运行", "description": "电机状态" },
    { "name": "flow_rate", "dataType": "double", "value": 12.6, "description": "流量" }
  ],
  "alarmRules": [
    {
      "id": "alarm-temp-high",
      "tagName": "temperature",
      "condition": ">",
      "threshold": 80.0,
      "priority": "high",
      "message": "温度超限：{value}°C（阈值 80°C）",
      "enabled": true,
      "hysteresis": 2.0
    },
    {
      "id": "alarm-pressure-low",
      "tagName": "pressure",
      "condition": "<",
      "threshold": 0.3,
      "priority": "critical",
      "message": "压力过低：{value}MPa（阈值 0.3MPa）",
      "enabled": true,
      "hysteresis": 0.05
    },
    {
      "id": "alarm-flow-high",
      "tagName": "flow_rate",
      "condition": ">=",
      "threshold": 20.0,
      "priority": "medium",
      "message": "流量偏高：{value}m³/h（阈值 20m³/h）",
      "enabled": true,
      "hysteresis": 1.0
    }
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
          "id": "card-flow",
          "type": "IndustrialMetricCard",
          "x": 540, "y": 20, "width": 240, "height": 120,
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
        }
      ]
    }
  ]
}
