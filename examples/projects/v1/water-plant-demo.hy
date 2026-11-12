{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "water-plant-demo",
    "sampleRole": "v1-scenario",
    "description": "水处理厂 SCADA 生产监控系统 — 水厂自动化监控示例",
    "productVersion": "V1.0.0.0",
    "scenarioRefs": []
  },
  "project": {
    "projectId": "water-plant-demo",
    "name": "水厂生产监控系统",
    "entryPageId": "page-overview",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "theme": {
      "id": "water-plant-teal",
      "colors": {
        "background": "#021B20",
        "surface": "#075265",
        "primary": "#1A748F",
        "text": "#E0F0F5",
        "accent": "#2AAAC8"
      }
    },
    "tags": [
      {"name":"shift_name","dataType":"string","value":"甲班"},
      {"name":"plant_status","dataType":"string","value":"稳定运行"},
      {"name":"alarm_count","dataType":"double","value":2},
      {"name":"water_flow_in","dataType":"double","value":520.0},
      {"name":"water_flow_out","dataType":"double","value":498.0},
      {"name":"pump_status","dataType":"string","value":"运行"},
      {"name":"tank_level","dataType":"double","value":72.5},
      {"name":"ph_value","dataType":"double","value":7.2},
      {"name":"chlorine_level","dataType":"double","value":0.5},
      {"name":"turbidity","dataType":"double","value":0.8},
      {"name":"pipe_pressure","dataType":"double","value":0.45},
      {"name":"water_temperature","dataType":"double","value":18.6},
      {"name":"water_flow_total","dataType":"double","value":12580.0},
      {"name":"equipment_uptime","dataType":"double","value":96.5},
      {"name":"power_consumption","dataType":"double","value":385.2},
      {"name":"running_hours","dataType":"double","value":156.0},
      {"name":"dosing_amount","dataType":"double","value":2.8},
      {"name":"filter_level","dataType":"double","value":68.3},
      {"name":"overview_header_payload","dataType":"object","value":{
        "title":"水厂生产总览",
        "subtitle":"甲班 | 进水 520m³/h | 稳定运行 · 设备运行正常"
      }},
      {"name":"process_header_payload","dataType":"object","value":{
        "title":"工艺参数监控",
        "subtitle":"水质参数 · 加药系统 · 过滤工艺 | 实时监测"
      }},
      {"name":"overview_alarm_rows","dataType":"array","value":[
        {"time":"14:22","tag":"WP-01","message":"进水流量超限 540m³/h，超设计值 5%","state":"alarm"},
        {"time":"14:08","tag":"WP-02","message":"清水池液位下降至 45%，请关注用水调度","state":"warning"},
        {"time":"13:45","tag":"TK-01","message":"加药系统 P-03 运行正常，加药量 2.8mg/L","state":"normal"},
        {"time":"13:12","tag":"QL-01","message":"出厂水余氯 0.4mg/L 偏低，已调整加氯量","state":"alarm"},
        {"time":"12:30","tag":"PH-01","message":"原水 pH 7.6，正常范围","state":"normal"}
      ]},
      {"name":"process_alarm_rows","dataType":"array","value":[
        {"time":"14:30","tag":"FL-01","message":"滤池 FL-02 反冲洗完成，恢复正常过滤","state":"normal"},
        {"time":"14:15","tag":"DS-01","message":"加药泵 P-03 出口压力 0.32MPa，运行稳定","state":"normal"},
        {"time":"13:50","tag":"CL-01","message":"加氯间余氯检测仪校准到期，请安排维护","state":"warning"},
        {"time":"13:20","tag":"PH-02","message":"出水 pH 7.1，达标","state":"normal"}
      ]},
      {"name":"overview_summary_items","dataType":"array","value":[
        {"title":"生产","description":"进水 520m³/h · 出水 498m³/h · 产水率 95.8%","tone":"#2AAAC8","count":3},
        {"title":"设备","description":"水泵运行正常 · 累计运行 156h · 开机率 96.5%","tone":"#1A748F","count":2},
        {"title":"水质","description":"pH 7.2 · 余氯 0.5mg/L · 浊度 0.8NTU，全部达标","tone":"#4CAF50","count":3},
        {"title":"能耗","description":"电力消耗 385.2kWh · 单位能耗 0.74kWh/m³","tone":"#FFA500","count":2}
      ]},
      {"name":"process_summary_items","dataType":"array","value":[
        {"title":"加药系统","description":"加药量 2.8mg/L · 药液余量 42% · 运行正常","tone":"#2AAAC8","count":3},
        {"title":"过滤工艺","description":"滤池水位 68.3% · 滤速 8.2m/h · 出水浊度 0.3NTU","tone":"#4CAF50","count":3},
        {"title":"消毒系统","description":"加氯量 2.0mg/L · 接触时间 32min · 余氯达标","tone":"#2196F3","count":3}
      ]},
      {"name":"pump_status","dataType":"double","value":1.0},
      {"name":"flow_setpoint","dataType":"double","value":300.0},
      {"name":"valve_control","dataType":"double","value":75.0}
    ],
    "pages": [
      {
        "id": "page-overview",
        "title": "生产总览",
        "role": "global-overview",
        "templateType": "overview-p0",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#021B20"},
        "items": [
          {
            "id": "ov-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 72,
            "properties": {
              "title": "水厂生产总览",
              "subtitle": "甲班 | 进水 520m³/h | 稳定运行"
            },
            "bindingModels": [
              {"id":"bind-ov-header-title","sourceType":"tag","sourceRef":"overview_header_payload","sourcePath":"value.title","targetProperty":"title","enabled":true,"options":{"fallback":"水厂生产总览","valueType":"string"}},
              {"id":"bind-ov-header-subtitle","sourceType":"tag","sourceRef":"overview_header_payload","sourcePath":"value.subtitle","targetProperty":"subtitle","enabled":true,"options":{"fallback":"甲班 | 进水 520m³/h | 稳定运行","valueType":"string"}}
            ],
            "actionModels": [
              {"id":"act-ov-header-click","trigger":"onClick","action":"navigate","target":"page-process","params":{}}
            ]
          },
          {
            "id": "ov-kpi-flow-in",
            "type": "IndustrialMetricCard",
            "x": 80, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"进水流量","value":"--","unit":"m³/h","trend":"up","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-flow-in","sourceType":"tag","sourceRef":"water_flow_in","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"520","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-flow-out",
            "type": "IndustrialMetricCard",
            "x": 340, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"出水流量","value":"--","unit":"m³/h","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-flow-out","sourceType":"tag","sourceRef":"water_flow_out","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"498","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-pressure",
            "type": "IndustrialMetricCard",
            "x": 600, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"管网压力","value":"--","unit":"MPa","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-pressure","sourceType":"tag","sourceRef":"pipe_pressure","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"0.45","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-ph",
            "type": "IndustrialMetricCard",
            "x": 860, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"pH值","value":"--","unit":"pH","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-ph","sourceType":"tag","sourceRef":"ph_value","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"7.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-flow-total",
            "type": "IndustrialMetricCard",
            "x": 1120, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"出水累计","value":"--","unit":"m³","trend":"up","status":"normal","emphasis":true},
            "bindingModels": [
              {"id":"bind-ov-flow-total","sourceType":"tag","sourceRef":"water_flow_total","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"12580","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-uptime",
            "type": "IndustrialMetricCard",
            "x": 1380, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"设备开机率","value":"--","unit":"%","trend":"up","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-uptime","sourceType":"tag","sourceRef":"equipment_uptime","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"96.5","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-power",
            "type": "IndustrialMetricCard",
            "x": 1640, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"电力消耗","value":"--","unit":"kWh","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-power","sourceType":"tag","sourceRef":"power_consumption","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"385.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-pump-status",
            "type": "IndustrialStatusCard",
            "x": 80, "y": 230, "width": 340, "height": 130,
            "properties": {"title":"水泵状态","value":"运行中","status":"运行","subtitle":"1#泵 85.3A | 2#泵 92.1A | 累计运行 156h","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-pump","sourceType":"tag","sourceRef":"pump_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": [
              {"id":"act-ov-pump-click","trigger":"onClick","action":"navigate","target":"page-process","params":{}},
              {"id":"act-start-pump","type":"writeTag","params":{"tagId":"pump_status","value":"running"},"label":"启动水泵"}
            ]
          },
          {
            "id": "ov-tank-status",
            "type": "IndustrialStatusCard",
            "x": 460, "y": 230, "width": 340, "height": 130,
            "properties": {"title":"水箱液位","value":"72.5%","status":"正常","subtitle":"清水池 72.5% | 原水池 65.0% | 调节池 58.0%","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-tank","sourceType":"tag","sourceRef":"tank_level","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"72.5","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-chlorine",
            "type": "IndustrialStatusCard",
            "x": 840, "y": 230, "width": 340, "height": 130,
            "properties": {"title":"余氯监测","value":"0.5 mg/L","status":"正常","subtitle":"标准 0.3-1.0 mg/L | 加氯量 2.0mg/L","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-chlorine","sourceType":"tag","sourceRef":"chlorine_level","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"0.5","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-temperature",
            "type": "IndustrialStatusCard",
            "x": 1220, "y": 230, "width": 340, "height": 130,
            "properties": {"title":"水温监测","value":"18.6 °C","status":"正常","subtitle":"原水温度 · 工艺范围 5-35°C","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-temp","sourceType":"tag","sourceRef":"water_temperature","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"18.6","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-running-hours",
            "type": "IndustrialStatusCard",
            "x": 1600, "y": 230, "width": 260, "height": 130,
            "properties": {"title":"运行时长","value":"156 h","status":"运行","subtitle":"本班累计 · 设备运行平稳","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-hours","sourceType":"tag","sourceRef":"running_hours","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"156","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-alarms",
            "type": "IndustrialAlarmTable",
            "x": 80, "y": 390, "width": 880, "height": 280,
            "properties": {
              "title": "设备告警",
              "rows": [
                {"time":"14:22","tag":"WP-01","message":"进水流量超限 540m³/h，超设计值 5%","state":"alarm"},
                {"time":"14:08","tag":"WP-02","message":"清水池液位下降至 45%，请关注用水调度","state":"warning"},
                {"time":"13:45","tag":"TK-01","message":"加药系统 P-03 运行正常，加药量 2.8mg/L","state":"normal"},
                {"time":"13:12","tag":"QL-01","message":"出厂水余氯 0.4mg/L 偏低，已调整加氯量","state":"alarm"},
                {"time":"12:30","tag":"PH-01","message":"原水 pH 7.6，正常范围","state":"normal"}
              ]
            },
            "bindingModels": [
              {"id":"bind-ov-alarms","sourceType":"tag","sourceRef":"overview_alarm_rows","sourcePath":"value","targetProperty":"rows","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": [
              {"id":"act-ack-alarm","type":"writeTag","params":{"tagId":"alarm_count","value":0},"label":"确认告警"}
            ]
          },
          {
            "id": "ov-summary",
            "type": "IndustrialSummaryStrip",
            "x": 1000, "y": 390, "width": 860, "height": 280,
            "properties": {"items":[],"blockSpacing":16},
            "bindingModels": [
              {"id":"bind-ov-summary","sourceType":"tag","sourceRef":"overview_summary_items","sourcePath":"value","targetProperty":"items","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": [
              {"id":"act-ov-summary-click","trigger":"onClick","action":"navigate","target":"page-process","params":{}}
            ]
          }
        ]
      },
      {
        "id": "page-process",
        "title": "工艺监控",
        "role": "process-monitoring",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#021B20"},
        "items": [
          {
            "id": "pr-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 72,
            "properties": {"title":"工艺参数监控","subtitle":"水质参数 · 加药系统 · 过滤工艺 | 实时监测"},
            "bindingModels": [
              {"id":"bind-pr-header-title","sourceType":"tag","sourceRef":"process_header_payload","sourcePath":"value.title","targetProperty":"title","enabled":true,"options":{"fallback":"工艺参数监控","valueType":"string"}},
              {"id":"bind-pr-header-subtitle","sourceType":"tag","sourceRef":"process_header_payload","sourcePath":"value.subtitle","targetProperty":"subtitle","enabled":true,"options":{"fallback":"水质参数 · 加药系统 · 过滤工艺 | 实时监测","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-dosing",
            "type": "IndustrialMetricCard",
            "x": 80, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"加药量","value":"--","unit":"mg/L","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-dosing","sourceType":"tag","sourceRef":"dosing_amount","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"2.8","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-filter",
            "type": "IndustrialMetricCard",
            "x": 340, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"滤池水位","value":"--","unit":"%","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-filter","sourceType":"tag","sourceRef":"filter_level","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"68.3","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-turbidity",
            "type": "IndustrialMetricCard",
            "x": 600, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"浊度","value":"--","unit":"NTU","trend":"down","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-turbidity","sourceType":"tag","sourceRef":"turbidity","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"0.8","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-chlorine",
            "type": "IndustrialMetricCard",
            "x": 860, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"余氯","value":"--","unit":"mg/L","trend":"down","status":"warning","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-chlorine","sourceType":"tag","sourceRef":"chlorine_level","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"0.5","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-ph",
            "type": "IndustrialMetricCard",
            "x": 1120, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"pH值","value":"--","unit":"pH","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-ph","sourceType":"tag","sourceRef":"ph_value","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"7.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-pressure",
            "type": "IndustrialMetricCard",
            "x": 1380, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"管网压力","value":"--","unit":"MPa","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-pressure","sourceType":"tag","sourceRef":"pipe_pressure","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"0.45","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-kpi-temp",
            "type": "IndustrialMetricCard",
            "x": 1640, "y": 96, "width": 220, "height": 110,
            "properties": {"title":"温度","value":"--","unit":"°C","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-pr-temp","sourceType":"tag","sourceRef":"water_temperature","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"18.6","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-status-dosing",
            "type": "IndustrialStatusCard",
            "x": 80, "y": 230, "width": 370, "height": 140,
            "properties": {"title":"加药系统","value":"运行中","status":"运行","subtitle":"加药量 2.8mg/L | 药液余量 42% | 泵出口 0.32MPa","severity":"normal"},
            "bindingModels": [
              {"id":"bind-pr-dosing-status","sourceType":"tag","sourceRef":"dosing_amount","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-status-filter",
            "type": "IndustrialStatusCard",
            "x": 480, "y": 230, "width": 370, "height": 140,
            "properties": {"title":"过滤系统","value":"运行中","status":"运行","subtitle":"滤池水位 68.3% | 滤速 8.2m/h | 出水浊度 0.3NTU","severity":"normal"},
            "bindingModels": [
              {"id":"bind-pr-filter-status","sourceType":"tag","sourceRef":"filter_level","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-status-disinfection",
            "type": "IndustrialStatusCard",
            "x": 880, "y": 230, "width": 370, "height": 140,
            "properties": {"title":"消毒系统","value":"运行中","status":"运行","subtitle":"加氯量 2.0mg/L | 接触时间 32min | 余氯 0.5mg/L","severity":"normal"},
            "bindingModels": [
              {"id":"bind-pr-disinfection","sourceType":"tag","sourceRef":"chlorine_level","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-status-pump",
            "type": "IndustrialStatusCard",
            "x": 1280, "y": 230, "width": 370, "height": 140,
            "properties": {"title":"水泵系统","value":"运行中","status":"运行","subtitle":"进水 520m³/h | 出水 498m³/h | 累计 12580m³","severity":"normal"},
            "bindingModels": [
              {"id":"bind-pr-pump-status","sourceType":"tag","sourceRef":"pump_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": [
              {"id":"act-stop-pump","type":"writeTag","params":{"tagId":"pump_status","value":"stopped"},"label":"停止水泵"}
            ]
          },
          {
            "id": "pr-alarms",
            "type": "IndustrialAlarmTable",
            "x": 80, "y": 400, "width": 880, "height": 260,
            "properties": {
              "title": "工艺告警",
              "rows": [
                {"time":"14:30","tag":"FL-01","message":"滤池 FL-02 反冲洗完成，恢复正常过滤","state":"normal"},
                {"time":"14:15","tag":"DS-01","message":"加药泵 P-03 出口压力 0.32MPa，运行稳定","state":"normal"},
                {"time":"13:50","tag":"CL-01","message":"加氯间余氯检测仪校准到期，请安排维护","state":"warning"},
                {"time":"13:20","tag":"PH-02","message":"出水 pH 7.1，达标","state":"normal"}
              ]
            },
            "bindingModels": [
              {"id":"bind-pr-alarms","sourceType":"tag","sourceRef":"process_alarm_rows","sourcePath":"value","targetProperty":"rows","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-summary",
            "type": "IndustrialSummaryStrip",
            "x": 1000, "y": 400, "width": 860, "height": 260,
            "properties": {"items":[],"blockSpacing":16},
            "bindingModels": [
              {"id":"bind-pr-summary","sourceType":"tag","sourceRef":"process_summary_items","sourcePath":"value","targetProperty":"items","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-trend-flow",
            "type": "HyTrend",
            "x": 100, "y": 200, "width": 400, "height": 200,
            "properties": {
              "title": "进水流量趋势",
              "curves": [
                {"name":"进水流量 WT-001","color":"#2196F3","data":[]},
                {"name":"出水流量 WT-002","color":"#4CAF50","data":[]},
                {"name":"管网压力 WT-003","color":"#FF9800","data":[]}
              ]
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "pr-gauge-ph",
            "type": "HyGauge",
            "x": 550, "y": 200, "width": 220, "height": 200,
            "properties": {
              "label": "pH Value",
              "unit": "pH",
              "rangeMin": 0,
              "rangeMax": 14,
              "decimals": 1
            },
            "bindingModels": [
              {"id":"bind-pr-gauge-ph","sourceType":"tag","sourceRef":"ph_value","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"7.2","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "pr-pid-pressure",
            "type": "HyPIDCanvas",
            "x": 1000,
            "y": 200,
            "width": 400,
            "height": 220,
            "properties": {
              "nodes": [
                {"deviceType":"pump","x":80,"y":80,"label":"P-101","data":{"flowRate":50,"pressure":0.45}},
                {"deviceType":"valve","x":250,"y":80,"label":"V-101","data":{"opening":75}},
                {"deviceType":"sensor","x":180,"y":190,"label":"PT-101","data":{"pressure":0.45}}
              ],
              "edges": [
                {"from":0,"to":1,"medium":"water","label":"DN100"},
                {"from":1,"to":2,"medium":"water","label":"DN80"}
              ],
              "deviceStateStore": [0, 0, 0],
              "flowAnimationEnabled": true,
              "animationSpeed": 1.0
            },
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "pr-ctrl-pump",
            "type": "IndustrialActionEntry",
            "x": 100,
            "y": 710,
            "width": 180,
            "height": 70,
            "properties": {
              "label": "水泵控制",
              "hint": "点击切换",
              "accentColor": "#2196F3"
            },
            "actionModels": [
              {"id":"act-pump-toggle","trigger":"actionTriggered","type":"writeTag","tag":"pump_status","value":0}
            ]
          },
          {
            "id": "pr-ctrl-valve",
            "type": "IndustrialActionEntry",
            "x": 300,
            "y": 710,
            "width": 180,
            "height": 70,
            "properties": {
              "label": "阀门控制",
              "hint": "点击切换开度",
              "accentColor": "#FF9800"
            },
            "actionModels": [
              {"id":"act-valve-toggle","trigger":"actionTriggered","type":"writeTag","tag":"valve_control","value":50}
            ]
          },
          {
            "id": "pr-ctrl-flow",
            "type": "IndustrialActionEntry",
            "x": 500,
            "y": 710,
            "width": 180,
            "height": 70,
            "properties": {
              "label": "流量设定",
              "hint": "增加设定值 50t/h",
              "accentColor": "#4CAF50"
            },
            "actionModels": [
              {"id":"act-flow-increase","trigger":"actionTriggered","type":"writeTag","tag":"flow_setpoint","value":350}
            ]
          },
          {
            "id": "pr-ctrl-ack",
            "type": "IndustrialActionEntry",
            "x": 700,
            "y": 710,
            "width": 180,
            "height": 70,
            "properties": {
              "label": "确认告警",
              "hint": "清除所有告警",
              "accentColor": "#f44336"
            },
            "actionModels": [
              {"id":"act-alarm-ack","trigger":"actionTriggered","type":"writeTag","tag":"alarm_count","value":0}
            ]
          }
        ]
      }
    ]
  }
}