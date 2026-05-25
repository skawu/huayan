{
  "schemaVersion": "1.2",
  "projectId": "trend-config-demo",
  "name": "V0.2 Trend Config Demo",
  "entryPageId": "page-overview",
  "designResolution": {
    "width": 1280,
    "height": 720
  },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 60.0, "description": "反应釜温度" },
    { "name": "pressure", "dataType": "double", "value": 2.5, "description": "反应釜压力" },
    { "name": "flow_rate", "dataType": "double", "value": 15.0, "description": "管道流量" }
  ],
  "trendConfig": [
    {
      "id": "trend-temp",
      "tagName": "temperature",
      "label": "反应釜温度趋势",
      "sampleIntervalMs": 1000,
      "maxSamples": 3600,
      "color": "#ff6b6b",
      "enabled": true,
      "unit": "°C",
      "scaleMin": 0,
      "scaleMax": 150
    },
    {
      "id": "trend-pressure",
      "tagName": "pressure",
      "label": "反应釜压力趋势",
      "sampleIntervalMs": 2000,
      "maxSamples": 1800,
      "color": "#4ecdc4",
      "enabled": true,
      "unit": "MPa",
      "scaleMin": 0,
      "scaleMax": 5
    },
    {
      "id": "trend-flow",
      "tagName": "flow_rate",
      "label": "管道流量趋势",
      "sampleIntervalMs": 500,
      "maxSamples": 7200,
      "color": "#45b7d1",
      "enabled": true,
      "unit": "m³/h",
      "scaleMin": 0,
      "scaleMax": 50
    }
  ],
  "pages": [
    {
      "id": "page-overview",
      "title": "Overview",
      "width": 1280,
      "height": 720,
      "background": { "color": "#08111a" },
      "items": []
    }
  ]
}
