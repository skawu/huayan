{
  "schemaVersion": "1.2",
  "projectId": "mqtt-datasource-demo",
  "name": "V0.2 MQTT DataSource Demo",
  "entryPageId": "page-overview",
  "designResolution": {
    "width": 1280,
    "height": 720
  },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 0.0, "description": "设备温度" },
    { "name": "pressure", "dataType": "double", "value": 0.0, "description": "管道压力" },
    { "name": "motor_status", "dataType": "string", "value": "stopped", "description": "电机状态" }
  ],
  "dataSources": [
    {
      "type": "mqtt",
      "id": "ds-factory-floor",
      "label": "Factory Floor MQTT",
      "enabled": true,
      "pollingIntervalMs": 1000,
      "config": {
        "brokerUrl": "tcp://192.168.1.100:1883",
        "clientId": "huayan-runtime-01",
        "username": "huayan",
        "password": "changeme",
        "keepAliveInterval": 60,
        "cleanSession": true,
        "reconnectIntervalMs": 5000,
        "defaultQos": 1,
        "timeoutMs": 5000
      },
      "tagMappings": [
        {
          "tagName": "temperature",
          "topic": "factory/sensor/temperature",
          "payloadPath": "data.value",
          "dataType": "number",
          "qos": 1,
          "readOnly": true
        },
        {
          "tagName": "pressure",
          "topic": "factory/sensor/pressure",
          "payloadPath": "data.value",
          "dataType": "number",
          "qos": 1,
          "readOnly": true
        },
        {
          "tagName": "motor_status",
          "topic": "factory/actuator/motor/status",
          "payloadPath": "state",
          "dataType": "string",
          "qos": 0,
          "readOnly": true,
          "writeTopic": "factory/actuator/motor/cmd",
          "writePayloadTemplate": "{\"cmd\": \"set\", \"value\": ${value}}"
        }
      ]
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
  ],
  "theme": {}
}
