{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "scenario-tt-01",
    "name": "隧道监控",
    "entryPageId": "page-tunnel-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "theme": { "designerTarget": "SCADARuntime", "designerThemeIndex": 0 },
    "tags": [
      { "name": "co_concentration", "dataType": "double", "value": 12.5 },
      { "name": "vi_visibility", "dataType": "double", "value": 8.2 },
      { "name": "no2_concentration", "dataType": "double", "value": 0.35 },
      { "name": "wind_speed", "dataType": "double", "value": 6.5 },
      { "name": "jet_fan_1_status", "dataType": "string", "value": "运行" },
      { "name": "jet_fan_2_status", "dataType": "string", "value": "运行" },
      { "name": "jet_fan_3_status", "dataType": "string", "value": "停止" },
      { "name": "lighting_level", "dataType": "double", "value": 85.0 },
      { "name": "traffic_flow", "dataType": "int", "value": 1850 },
      { "name": "avg_speed", "dataType": "double", "value": 62.0 },
      { "name": "tunnel_temp", "dataType": "double", "value": 28.5 },
      { "name": "fire_sensor_1", "dataType": "string", "value": "正常" },
      { "name": "fire_sensor_2", "dataType": "string", "value": "正常" },
      { "name": "fire_sensor_3", "dataType": "string", "value": "正常" },
      { "name": "water_drain_level", "dataType": "double", "value": 1.2 },
      { "name": "tunnel_alarm_rows", "dataType": "array", "value": [] },
      { "name": "tunnel_summary_items", "dataType": "array", "value": [] }
    ],
    "pages": [
      {
        "id": "page-tunnel-overview",
        "title": "隧道总览",
        "templateType": "overview",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "item-header-section",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "TT-01 隧道监控系统",
              "subtitle": "通风 · 照明 · 排水 · 消防 · 交通 · 环境",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-header-status", "sourceType": "tag", "sourceRef": "jet_fan_1_status", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-co-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "CO 浓度",
              "unit": "ppm",
              "thresholdHigh": 100.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-co", "sourceType": "tag", "sourceRef": "co_concentration", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vi-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "VI 能见度",
              "unit": "m⁻¹",
              "thresholdHigh": 100.0,
              "thresholdLow": 5.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-vi", "sourceType": "tag", "sourceRef": "vi_visibility", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-no2-card",
            "type": "IndustrialMetricCard",
            "x": 500, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "NO₂ 浓度",
              "unit": "ppm",
              "thresholdHigh": 1.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-no2", "sourceType": "tag", "sourceRef": "no2_concentration", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-traffic-flow-card",
            "type": "IndustrialMetricCard",
            "x": 740, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "车流量",
              "unit": "辆/h",
              "thresholdHigh": 3000,
              "thresholdLow": 0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-traffic-flow", "sourceType": "tag", "sourceRef": "traffic_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "int" } }
            ]
          },
          {
            "id": "item-avg-speed-card",
            "type": "IndustrialMetricCard",
            "x": 980, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "平均车速",
              "unit": "km/h",
              "thresholdHigh": 100.0,
              "thresholdLow": 20.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-avg-speed", "sourceType": "tag", "sourceRef": "avg_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-tunnel-temp-card",
            "type": "IndustrialMetricCard",
            "x": 1220, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "隧道温度",
              "unit": "℃",
              "thresholdHigh": 40.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-tunnel-temp", "sourceType": "tag", "sourceRef": "tunnel_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-drain-level-card",
            "type": "IndustrialMetricCard",
            "x": 1460, "y": 100, "width": 220, "height": 140,
            "properties": {
              "label": "排水水位",
              "unit": "m",
              "thresholdHigh": 3.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-drain-level", "sourceType": "tag", "sourceRef": "water_drain_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-wind-speed-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 260, "width": 220, "height": 140,
            "properties": {
              "label": "风速",
              "unit": "m/s",
              "thresholdHigh": 15.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-wind-speed", "sourceType": "tag", "sourceRef": "wind_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-lighting-card",
            "type": "IndustrialMetricCard",
            "x": 260, "y": 260, "width": 220, "height": 140,
            "properties": {
              "label": "照明亮度",
              "unit": "%",
              "thresholdHigh": 100.0,
              "thresholdLow": 40.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-lighting", "sourceType": "tag", "sourceRef": "lighting_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-fan-1-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 420, "width": 250, "height": 90,
            "properties": {
              "label": "射流风机 JF-01",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-fan-1", "sourceType": "tag", "sourceRef": "jet_fan_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fan-2-status",
            "type": "IndustrialStatusCard",
            "x": 290, "y": 420, "width": 250, "height": 90,
            "properties": {
              "label": "射流风机 JF-02",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-fan-2", "sourceType": "tag", "sourceRef": "jet_fan_2_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fan-3-status",
            "type": "IndustrialStatusCard",
            "x": 560, "y": 420, "width": 250, "height": 90,
            "properties": {
              "label": "射流风机 JF-03",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-fan-3", "sourceType": "tag", "sourceRef": "jet_fan_3_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-1-status",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 530, "width": 250, "height": 90,
            "properties": {
              "label": "火灾探测器 FD-01",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-fire-1", "sourceType": "tag", "sourceRef": "fire_sensor_1", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-2-status",
            "type": "IndustrialStatusCard",
            "x": 290, "y": 530, "width": 250, "height": 90,
            "properties": {
              "label": "火灾探测器 FD-02",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-fire-2", "sourceType": "tag", "sourceRef": "fire_sensor_2", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-3-status",
            "type": "IndustrialStatusCard",
            "x": 560, "y": 530, "width": 250, "height": 90,
            "properties": {
              "label": "火灾探测器 FD-03",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-fire-3", "sourceType": "tag", "sourceRef": "fire_sensor_3", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 850, "y": 420, "width": 1050, "height": 320,
            "properties": {
              "title": "隧道报警列表",
              "maxRows": 12,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-tunnel-alarm", "sourceType": "tag", "sourceRef": "tunnel_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 20, "y": 640, "width": 800, "height": 200,
            "properties": {
              "title": "隧道运行摘要"
            },
            "bindingModels": [
              { "id": "bind-tunnel-summary", "sourceType": "tag", "sourceRef": "tunnel_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-co-trend",
            "type": "HyIndustrialTrendPanel",
            "x": 850, "y": 760, "width": 500, "height": 280,
            "properties": {
              "title": "CO 浓度趋势",
              "yAxisLabel": "ppm",
              "timeRange": 1800,
              "lineColor": "#ff6b4a"
            },
            "bindingModels": [
              { "id": "bind-co-trend", "sourceType": "tag", "sourceRef": "co_concentration", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vi-trend",
            "type": "HyIndustrialTrendPanel",
            "x": 1380, "y": 760, "width": 500, "height": 280,
            "properties": {
              "title": "VI 能见度趋势",
              "yAxisLabel": "m⁻¹",
              "timeRange": 1800,
              "lineColor": "#4a9eff"
            },
            "bindingModels": [
              { "id": "bind-vi-trend", "sourceType": "tag", "sourceRef": "vi_visibility", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          }
        ]
      },
      {
        "id": "page-ventilation-detail",
        "title": "通风详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "item-vent-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "通风系统详情 · 射流风机与风量监控",
              "subtitle": "CO/VI/NO₂ 实时监测 · 风机联动控制",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-vent-header", "sourceType": "tag", "sourceRef": "wind_speed", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-co-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "CO 浓度",
              "unit": "ppm",
              "thresholdHigh": 100.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-vent-co", "sourceType": "tag", "sourceRef": "co_concentration", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-vi-card",
            "type": "IndustrialMetricCard",
            "x": 320, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "VI 能见度",
              "unit": "m⁻¹",
              "thresholdHigh": 100.0,
              "thresholdLow": 5.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-vent-vi", "sourceType": "tag", "sourceRef": "vi_visibility", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-no2-card",
            "type": "IndustrialMetricCard",
            "x": 620, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "NO₂ 浓度",
              "unit": "ppm",
              "thresholdHigh": 1.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 2
            },
            "bindingModels": [
              { "id": "bind-vent-no2", "sourceType": "tag", "sourceRef": "no2_concentration", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.00", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-wind-card",
            "type": "IndustrialMetricCard",
            "x": 920, "y": 100, "width": 280, "height": 150,
            "properties": {
              "label": "隧道风速",
              "unit": "m/s",
              "thresholdHigh": 15.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-vent-wind", "sourceType": "tag", "sourceRef": "wind_speed", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-fan-1",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "射流风机 JF-01",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-vent-fan-1", "sourceType": "tag", "sourceRef": "jet_fan_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-vent-fan-2",
            "type": "IndustrialStatusCard",
            "x": 320, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "射流风机 JF-02",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-vent-fan-2", "sourceType": "tag", "sourceRef": "jet_fan_2_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-vent-fan-3",
            "type": "IndustrialStatusCard",
            "x": 620, "y": 280, "width": 280, "height": 90,
            "properties": {
              "label": "射流风机 JF-03",
              "statusNormal": "运行",
              "statusAbnormal": "停止"
            },
            "bindingModels": [
              { "id": "bind-vent-fan-3", "sourceType": "tag", "sourceRef": "jet_fan_3_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-vent-alarm",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 400, "width": 920, "height": 360,
            "properties": {
              "title": "通风系统报警",
              "maxRows": 12,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-vent-alarm", "sourceType": "tag", "sourceRef": "tunnel_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-vent-trend-co",
            "type": "HyIndustrialTrendPanel",
            "x": 960, "y": 400, "width": 460, "height": 320,
            "properties": {
              "title": "CO 趋势",
              "yAxisLabel": "ppm",
              "timeRange": 3600,
              "lineColor": "#ff6b4a"
            },
            "bindingModels": [
              { "id": "bind-vent-trend-co", "sourceType": "tag", "sourceRef": "co_concentration", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-trend-vi",
            "type": "HyIndustrialTrendPanel",
            "x": 1440, "y": 400, "width": 460, "height": 320,
            "properties": {
              "title": "VI 趋势",
              "yAxisLabel": "m⁻¹",
              "timeRange": 3600,
              "lineColor": "#4a9eff"
            },
            "bindingModels": [
              { "id": "bind-vent-trend-vi", "sourceType": "tag", "sourceRef": "vi_visibility", "sourcePath": "value", "targetProperty": "series", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-vent-summary",
            "type": "IndustrialSummaryStrip",
            "x": 20, "y": 780, "width": 1880, "height": 260,
            "properties": {
              "title": "通风系统运行摘要"
            },
            "bindingModels": [
              { "id": "bind-vent-summary", "sourceType": "tag", "sourceRef": "tunnel_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          }
        ]
      },
      {
        "id": "page-fire-safety-detail",
        "title": "消防详情",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#0d1a2d" },
        "items": [
          {
            "id": "item-fire-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "消防系统详情 · 火灾探测与联动控制",
              "subtitle": "火灾传感器 · 排水泵 · 应急照明 · 交通信号联动",
              "statusIcon": "online"
            },
            "bindingModels": [
              { "id": "bind-fire-header", "sourceType": "tag", "sourceRef": "fire_sensor_1", "sourcePath": "value", "targetProperty": "statusIcon", "enabled": true, "options": { "fallback": "离线", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-sensor-1",
            "type": "IndustrialStatusCard",
            "x": 20, "y": 110, "width": 300, "height": 100,
            "properties": {
              "label": "火灾探测器 FD-01",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-fire-s1", "sourceType": "tag", "sourceRef": "fire_sensor_1", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-sensor-2",
            "type": "IndustrialStatusCard",
            "x": 340, "y": 110, "width": 300, "height": 100,
            "properties": {
              "label": "火灾探测器 FD-02",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-fire-s2", "sourceType": "tag", "sourceRef": "fire_sensor_2", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-sensor-3",
            "type": "IndustrialStatusCard",
            "x": 660, "y": 110, "width": 300, "height": 100,
            "properties": {
              "label": "火灾探测器 FD-03",
              "statusNormal": "正常",
              "statusAbnormal": "报警"
            },
            "bindingModels": [
              { "id": "bind-fire-s3", "sourceType": "tag", "sourceRef": "fire_sensor_3", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "未知", "valueType": "string" } }
            ]
          },
          {
            "id": "item-fire-drain-card",
            "type": "IndustrialMetricCard",
            "x": 20, "y": 240, "width": 280, "height": 140,
            "properties": {
              "label": "排水泵站水位",
              "unit": "m",
              "thresholdHigh": 3.0,
              "thresholdLow": 0.0,
              "decimalPlaces": 1
            },
            "bindingModels": [
              { "id": "bind-fire-drain", "sourceType": "tag", "sourceRef": "water_drain_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0.0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-fire-lighting-card",
            "type": "IndustrialMetricCard",
            "x": 320, "y": 240, "width": 280, "height": 140,
            "properties": {
              "label": "应急照明亮度",
              "unit": "%",
              "thresholdHigh": 100.0,
              "thresholdLow": 40.0,
              "decimalPlaces": 0
            },
            "bindingModels": [
              { "id": "bind-fire-lighting", "sourceType": "tag", "sourceRef": "lighting_level", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "0", "valueType": "double" } }
            ]
          },
          {
            "id": "item-fire-alarm",
            "type": "IndustrialAlarmTable",
            "x": 20, "y": 410, "width": 1880, "height": 300,
            "properties": {
              "title": "消防报警记录",
              "maxRows": 10,
              "showSeverity": true,
              "showTime": true
            },
            "bindingModels": [
              { "id": "bind-fire-alarm", "sourceType": "tag", "sourceRef": "tunnel_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          },
          {
            "id": "item-fire-summary",
            "type": "IndustrialSummaryStrip",
            "x": 20, "y": 740, "width": 1880, "height": 300,
            "properties": {
              "title": "消防系统运行摘要"
            },
            "bindingModels": [
              { "id": "bind-fire-summary", "sourceType": "tag", "sourceRef": "tunnel_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": "[]", "valueType": "array" } }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {
    "industry": "transportation",
    "scenario": "tunnel-monitoring",
    "description": "TT-01 隧道综合监控系统，含通风（CO/VI/NO₂）、照明、排水、消防、交通监测，遵循 JT/T、GB/T 33660 标准",
    "author": "Huayan AI Generator",
    "createdAt": "2026-05-30T12:00:00Z"
  }
}
