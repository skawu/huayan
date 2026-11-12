{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "mining-production-demo",
    "sampleRole": "v1-demo",
    "description": "煤矿生产 SCADA 监控系统 — 生产总览/运输监控/通风监控",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "mining-production-demo",
    "name": "煤矿生产监控系统",
    "entryPageId": "page-overview",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "theme": {
      "designerTarget": "SCADARuntime",
      "designerThemeIndex": 0
    },
    "tags": [
      {"name":"coal_output","dataType":"double","value":8500.0},
      {"name":"equipment_rate","dataType":"double","value":91.2},
      {"name":"belt_speed","dataType":"double","value":3.2},
      {"name":"coal_flow","dataType":"double","value":1200.0},
      {"name":"gas_concentration","dataType":"double","value":0.28},
      {"name":"fan_status","dataType":"string","value":"运行"},
      {"name":"air_volume","dataType":"double","value":4200.0},
      {"name":"temp_main","dataType":"double","value":26.5},
      {"name":"pressure_main","dataType":"double","value":1.85},
      {"name":"vibration_main","dataType":"double","value":3.2},
      {"name":"motor_current","dataType":"double","value":185.0},
      {"name":"alarm_count","dataType":"double","value":2},
      {"name":"overview_header_payload","dataType":"object","value":{
        "title":"煤矿生产总览",
        "subtitle":"甲班 | 8500t | 设备开机率 91.2% | 瓦斯正常"
      }},
      {"name":"overview_alarm_rows","dataType":"array","value":[
        {"time":"14:30","tag":"BELT-01","message":"1#皮带电机电流 185A，超过额定值","state":"alarm"},
        {"time":"14:15","tag":"GAS-02","message":"采煤工作面瓦斯浓度 0.52%，接近预警","state":"warning"},
        {"time":"13:50","tag":"FAN-01","message":"主通风机振动 3.2mm/s，状态正常","state":"normal"},
        {"time":"13:20","tag":"BELT-03","message":"3#皮带跑偏 6mm，已自动调节","state":"normal"}
      ]},
      {"name":"overview_summary_items","dataType":"array","value":[
        {"title":"产量","description":"本班原煤 8500t · 日计划 24000t · 完成 35%","tone":"#2196F3","count":3},
        {"title":"设备","description":"开机率 91.2% · 主运输系统运行 · 电机电流偏高","tone":"#FFA500","count":2},
        {"title":"安全","description":"瓦斯 0.28% · 风量 4200m³/min · 全部达标","tone":"#4CAF50","count":3}
      ]},
      {"name":"belt_header_payload","dataType":"object","value":{
        "title":"运输监控",
        "subtitle":"1#主皮带 | 带速 3.2m/s | 煤流 1200t/h | 运行中"
      }},
      {"name":"belt_alarm_rows","dataType":"array","value":[
        {"time":"14:30","tag":"BELT-01","message":"1#皮带电机电流 185A，超过额定值 170A","state":"alarm"},
        {"time":"14:00","tag":"BELT-02","message":"2#皮带电机电流 168A，正常范围","state":"normal"},
        {"time":"13:50","tag":"BELT-03","message":"3#皮带跑偏 6mm，已自动调节","state":"normal"},
        {"time":"13:10","tag":"BELT-01","message":"1#皮带启动完成，运行平稳","state":"normal"},
        {"time":"12:45","tag":"BELT-02","message":"2#皮带张紧力偏低 22kN，已预警","state":"warning"}
      ]},
      {"name":"ventilation_header_payload","dataType":"object","value":{
        "title":"通风监控",
        "subtitle":"主通风机运行中 | 风量 4200m³/min | 瓦斯 0.28%"
      }},
      {"name":"ventilation_alarm_rows","dataType":"array","value":[
        {"time":"14:15","tag":"GAS-02","message":"采煤工作面瓦斯 0.52%，接近预警值 0.50%","state":"warning"},
        {"time":"13:30","tag":"GAS-01","message":"掘进面瓦斯 0.28%，正常范围","state":"normal"},
        {"time":"12:50","tag":"FAN-01","message":"主通风机轴承温度 26.5°C，正常","state":"normal"},
        {"time":"12:10","tag":"GAS-03","message":"回风巷瓦斯 0.35%，正常范围","state":"normal"}
      ]},
      {"name":"belt_control","dataType":"double","value":1.0}
    ],
    "pages": [
      {
        "id": "page-overview",
        "title": "生产总览",
        "role": "global-overview",
        "templateType": "overview-p0",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#1A1A2E"},
        "items": [
          {
            "id": "ov-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "煤矿生产总览",
              "subtitle": "甲班 | 实时监控 | 稳定运行"
            },
            "bindingModels": [
              {"id":"bind-ov-header-title","sourceType":"tag","sourceRef":"overview_header_payload","sourcePath":"value.title","targetProperty":"title","enabled":true,"options":{"fallback":"煤矿生产总览","valueType":"string"}},
              {"id":"bind-ov-header-subtitle","sourceType":"tag","sourceRef":"overview_header_payload","sourcePath":"value.subtitle","targetProperty":"subtitle","enabled":true,"options":{"fallback":"甲班 | 实时监控","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-output",
            "type": "IndustrialMetricCard",
            "x": 30, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"原煤产量","value":"--","unit":"t/h","trend":"up","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-output","sourceType":"tag","sourceRef":"coal_output","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"8500","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-rate",
            "type": "IndustrialMetricCard",
            "x": 330, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"设备开机率","value":"--","unit":"%","trend":"up","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-rate","sourceType":"tag","sourceRef":"equipment_rate","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"91.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-flow",
            "type": "IndustrialMetricCard",
            "x": 630, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"煤流量","value":"--","unit":"t/h","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-flow","sourceType":"tag","sourceRef":"coal_flow","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"1200","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-status-belt",
            "type": "IndustrialStatusCard",
            "x": 30, "y": 240, "width": 400, "height": 130,
            "properties": {"title":"主运输皮带","value":"运行中","status":"运行","subtitle":"带速 3.2m/s · 煤流 1200t/h · 电机电流 185A","severity":"warning"},
            "bindingModels": [
              {"id":"bind-ov-belt-speed","sourceType":"tag","sourceRef":"belt_speed","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"3.2","valueType":"number"}}
            ],
            "actionModels": [
              {"id":"act-start-belt","type":"writeTag","params":{"tagId":"belt_speed","value":"running"},"label":"启动皮带"}
            ]
          },
          {
            "id": "ov-status-vibration",
            "type": "IndustrialStatusCard",
            "x": 450, "y": 240, "width": 400, "height": 130,
            "properties": {"title":"主通风机振动","value":"3.2 mm/s","status":"正常","subtitle":"限值 5.0 mm/s · 轴承温度 26.5°C","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-vibration","sourceType":"tag","sourceRef":"vibration_main","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"3.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-summary",
            "type": "IndustrialSummaryStrip",
            "x": 30, "y": 390, "width": 820, "height": 200,
            "properties": {"items":[],"blockSpacing":16},
            "bindingModels": [
              {"id":"bind-ov-summary","sourceType":"tag","sourceRef":"overview_summary_items","sourcePath":"value","targetProperty":"items","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-alarms",
            "type": "IndustrialAlarmTable",
            "x": 900, "y": 100, "width": 980, "height": 490,
            "properties": {
              "title": "关键告警",
              "rows": [
                {"time":"14:30","tag":"BELT-01","message":"1#皮带电机电流 185A，超过额定值","state":"alarm"},
                {"time":"14:15","tag":"GAS-02","message":"采煤工作面瓦斯浓度 0.52%，接近预警","state":"warning"},
                {"time":"13:50","tag":"FAN-01","message":"主通风机振动 3.2mm/s，状态正常","state":"normal"}
              ]
            },
            "bindingModels": [
              {"id":"bind-ov-alarms","sourceType":"tag","sourceRef":"overview_alarm_rows","sourcePath":"value","targetProperty":"rows","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-trend-output",
            "type": "HyTrend",
            "x": 1100, "y": 100, "width": 350, "height": 200,
            "properties": {"title":"产量趋势","dataSeries":[],"timeRange":3600,"thresholdLines":[]},
            "bindingModels": [
              {"id":"bind-ov-trend-output","sourceType":"tag","sourceRef":"coal_output","sourcePath":"value","targetProperty":"dataSeries","enabled":true,"options":{"fallback":"8500","valueType":"number"}}
            ],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-belt",
        "title": "运输监控",
        "role": "belt-monitoring",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#1A1A2E"},
        "items": [
          {
            "id": "belt-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "运输监控",
              "subtitle": "皮带运输系统 | 实时参数"
            },
            "bindingModels": [
              {"id":"bind-belt-header-title","sourceType":"tag","sourceRef":"belt_header_payload","sourcePath":"value.title","targetProperty":"title","enabled":true,"options":{"fallback":"运输监控","valueType":"string"}},
              {"id":"bind-belt-header-subtitle","sourceType":"tag","sourceRef":"belt_header_payload","sourcePath":"value.subtitle","targetProperty":"subtitle","enabled":true,"options":{"fallback":"皮带运输系统 | 实时参数","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "belt-kpi-speed",
            "type": "IndustrialMetricCard",
            "x": 30, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"皮带速度","value":"--","unit":"m/s","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-belt-speed","sourceType":"tag","sourceRef":"belt_speed","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"3.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "belt-kpi-flow",
            "type": "IndustrialMetricCard",
            "x": 330, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"煤流量","value":"--","unit":"t/h","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-belt-flow","sourceType":"tag","sourceRef":"coal_flow","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"1200","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "belt-kpi-current",
            "type": "IndustrialMetricCard",
            "x": 630, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"电机电流","value":"--","unit":"A","trend":"up","status":"warning","emphasis":true},
            "bindingModels": [
              {"id":"bind-belt-current","sourceType":"tag","sourceRef":"motor_current","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"185","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "belt-motor-card",
            "type": "IndustrialStatusCard",
            "x": 30, "y": 240, "width": 430, "height": 140,
            "properties": {"title":"1#皮带电机","value":"运行中","status":"运行","subtitle":"电流 185A · 温度 42°C · 运行时长 6.5h","severity":"warning"},
            "bindingModels": [
              {"id":"bind-belt-motor","sourceType":"tag","sourceRef":"motor_current","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"185","valueType":"number"}}
            ],
            "actionModels": [
              {"id":"action-belt-reset-alarm","type":"writeTag","trigger":"onClick","tag":"alarm_count","value":0}
            ]
          },
          {
            "id": "belt-alarms",
            "type": "IndustrialAlarmTable",
            "x": 480, "y": 240, "width": 1400, "height": 300,
            "properties": {
              "title": "皮带告警",
              "rows": [
                {"time":"14:30","tag":"BELT-01","message":"1#皮带电机电流 185A，超过额定值 170A","state":"alarm"},
                {"time":"14:00","tag":"BELT-02","message":"2#皮带电机电流 168A，正常范围","state":"normal"},
                {"time":"13:50","tag":"BELT-03","message":"3#皮带跑偏 6mm，已自动调节","state":"normal"}
              ]
            },
            "bindingModels": [
              {"id":"bind-belt-alarms","sourceType":"tag","sourceRef":"belt_alarm_rows","sourcePath":"value","targetProperty":"rows","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          },
          {
            "id": "belt-status-rate",
            "type": "IndustrialStatusCard",
            "x": 30, "y": 400, "width": 430, "height": 140,
            "properties": {"title":"设备开机率","value":"91.2%","status":"正常","subtitle":"日累计运行时长 21.8h · 停机 2.2h","severity":"normal"},
            "bindingModels": [
              {"id":"bind-belt-rate","sourceType":"tag","sourceRef":"equipment_rate","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"91.2","valueType":"number"}}
            ],
            "actionModels": [
              {"id":"action-belt-ack-alarm","type":"writeTag","trigger":"onClick","tag":"alarm_count","value":0}
            ]
          },
          {
            "id": "belt-trend-flow",
            "type": "HyTrend",
            "x": 1100, "y": 100, "width": 350, "height": 200,
            "properties": {"title":"煤流量趋势","dataSeries":[],"timeRange":3600,"thresholdLines":[]},
            "bindingModels": [
              {"id":"bind-belt-trend-flow","sourceType":"tag","sourceRef":"coal_flow","sourcePath":"value","targetProperty":"dataSeries","enabled":true,"options":{"fallback":"1200","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pipe-coal-flow",
            "type": "HyPipeFlow",
            "x": 1100,
            "y": 340,
            "width": 350,
            "height": 60,
            "properties": {
              "flowRate": 1200,
              "critical": false
            },
            "bindingModels": [
              {"id":"bind-pipe-coal-flow","sourceType":"tag","sourceRef":"coal_flow","sourcePath":"value","targetProperty":"flowRate","enabled":true,"options":{"fallback":1200,"valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "belt-ctrl-stop",
            "type": "IndustrialActionEntry",
            "x": 30,
            "y": 560,
            "width": 180,
            "height": 70,
            "properties": {
              "label": "皮带控制",
              "hint": "紧急停止",
              "accentColor": "#f44336"
            },
            "actionModels": [
              {"id":"act-belt-stop","trigger":"actionTriggered","type":"writeTag","tag":"belt_control","value":0}
            ]
          },
          {
            "id": "belt-ctrl-start",
            "type": "IndustrialActionEntry",
            "x": 230,
            "y": 560,
            "width": 180,
            "height": 70,
            "properties": {
              "label": "重新启动",
              "hint": "启动皮带系统",
              "accentColor": "#4CAF50"
            },
            "actionModels": [
              {"id":"act-belt-start","trigger":"actionTriggered","type":"writeTag","tag":"belt_control","value":1}
            ]
          }
        ]
      },
      {
        "id": "page-ventilation",
        "title": "通风监控",
        "role": "ventilation-monitoring",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#1A1A2E"},
        "items": [
          {
            "id": "vent-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 80,
            "properties": {
              "title": "通风监控",
              "subtitle": "主通风系统 | 环境参数"
            },
            "bindingModels": [
              {"id":"bind-vent-header-title","sourceType":"tag","sourceRef":"ventilation_header_payload","sourcePath":"value.title","targetProperty":"title","enabled":true,"options":{"fallback":"通风监控","valueType":"string"}},
              {"id":"bind-vent-header-subtitle","sourceType":"tag","sourceRef":"ventilation_header_payload","sourcePath":"value.subtitle","targetProperty":"subtitle","enabled":true,"options":{"fallback":"主通风系统 | 环境参数","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-kpi-air",
            "type": "IndustrialMetricCard",
            "x": 30, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"巷道风量","value":"--","unit":"m³/min","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-vent-air","sourceType":"tag","sourceRef":"air_volume","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"4200","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-kpi-gas",
            "type": "IndustrialMetricCard",
            "x": 330, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"瓦斯浓度","value":"--","unit":"%","trend":"stable","status":"normal","emphasis":true},
            "bindingModels": [
              {"id":"bind-vent-gas","sourceType":"tag","sourceRef":"gas_concentration","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"0.28","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-kpi-temp",
            "type": "IndustrialMetricCard",
            "x": 630, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"主通风机温度","value":"--","unit":"°C","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-vent-temp","sourceType":"tag","sourceRef":"temp_main","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"26.5","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-kpi-pressure",
            "type": "IndustrialMetricCard",
            "x": 930, "y": 100, "width": 280, "height": 120,
            "properties": {"title":"风压","value":"--","unit":"kPa","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-vent-pressure","sourceType":"tag","sourceRef":"pressure_main","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"1.85","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-fan-card",
            "type": "IndustrialStatusCard",
            "x": 30, "y": 240, "width": 430, "height": 140,
            "properties": {"title":"主通风机","value":"运行中","status":"运行","subtitle":"风量 4200m³/min · 转速 980rpm · 温度 26.5°C","severity":"normal"},
            "bindingModels": [
              {"id":"bind-vent-fan","sourceType":"tag","sourceRef":"fan_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": [
              {"id":"action-vent-toggle","type":"writeTag","trigger":"onClick","tag":"fan_status","value":"停止"},
              {"id":"act-start-fan","type":"writeTag","params":{"tagId":"fan_status","value":"running"},"label":"启动风机"},
              {"id":"act-stop-fan","type":"writeTag","params":{"tagId":"fan_status","value":"stopped"},"label":"停止风机"}
            ]
          },
          {
            "id": "vent-alarms",
            "type": "IndustrialAlarmTable",
            "x": 480, "y": 240, "width": 1400, "height": 300,
            "properties": {
              "title": "瓦斯告警",
              "rows": [
                {"time":"14:15","tag":"GAS-02","message":"采煤工作面瓦斯 0.52%，接近预警值 0.50%","state":"warning"},
                {"time":"13:30","tag":"GAS-01","message":"掘进面瓦斯 0.28%，正常范围","state":"normal"},
                {"time":"12:50","tag":"FAN-01","message":"主通风机轴承温度 26.5°C，正常","state":"normal"}
              ]
            },
            "bindingModels": [
              {"id":"bind-vent-alarms","sourceType":"tag","sourceRef":"ventilation_alarm_rows","sourcePath":"value","targetProperty":"rows","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": [
              {"id":"action-vent-ack","type":"writeTag","trigger":"onClick","tag":"gas_concentration","value":0.0}
            ]
          },
          {
            "id": "vent-vibration-card",
            "type": "IndustrialStatusCard",
            "x": 30, "y": 400, "width": 430, "height": 140,
            "properties": {"title":"通风机振动","value":"3.2 mm/s","status":"正常","subtitle":"限值 5.0 mm/s · 压力 1.85kPa","severity":"normal"},
            "bindingModels": [
              {"id":"bind-vent-vibration","sourceType":"tag","sourceRef":"vibration_main","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"3.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-trend-gas",
            "type": "HyTrend",
            "x": 800, "y": 150, "width": 350, "height": 200,
            "properties": {"title":"瓦斯浓度趋势","dataSeries":[],"timeRange":3600,"thresholdLines":[]},
            "bindingModels": [
              {"id":"bind-vent-trend-gas","sourceType":"tag","sourceRef":"gas_concentration","sourcePath":"value","targetProperty":"dataSeries","enabled":true,"options":{"fallback":"0.28","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "vent-gauge-air",
            "type": "HyGauge",
            "x": 1200, "y": 150, "width": 200, "height": 200,
            "properties": {"label":"风量","value":0.0,"rangeMin":0,"rangeMax":30,"unit":"m/s","decimals":1},
            "bindingModels": [
              {"id":"bind-vent-gauge-air","sourceType":"tag","sourceRef":"air_volume","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"4200","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pipe-air-flow",
            "type": "HyPipeFlow",
            "x": 500,
            "y": 320,
            "width": 350,
            "height": 60,
            "properties": {
              "flowRate": 4200,
              "critical": false
            },
            "bindingModels": [
              {"id":"bind-pipe-air-flow","sourceType":"tag","sourceRef":"air_volume","sourcePath":"value","targetProperty":"flowRate","enabled":true,"options":{"fallback":4200,"valueType":"number"}}
            ],
            "actionModels": []
          }
        ]
      }
    ]
  }
}