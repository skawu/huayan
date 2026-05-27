{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "huayan-v1-baseline",
    "sampleRole": "v1-formal",
    "description": "选矿厂 SCADA 生产监控系统 — 真实工业业务场景基线",
    "productVersion": "V1.0.0.0",
    "scenarioRefs": [
      "examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json",
      "examples/projects/v1/scenarios/pump-station-monitoring.huayan.json",
      "examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json",
      "examples/projects/v1/scenarios/video-joint-monitoring.huayan.json",
      "examples/projects/v1/scenarios/power-environment-monitoring.huayan.json"
    ]
  },
  "project": {
    "projectId": "huayan-v1-baseline",
    "name": "选矿厂生产监控系统",
    "entryPageId": "page-overview",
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
      {"name":"shift_name","dataType":"string","value":"甲班"},
      {"name":"plant_status","dataType":"string","value":"稳定运行"},
      {"name":"alarm_count","dataType":"double","value":3},

      {"name":"prod_throughput","dataType":"double","value":185.6},
      {"name":"prod_oee","dataType":"double","value":87.3},
      {"name":"prod_shift_actual","dataType":"double","value":2480.0},
      {"name":"prod_fineness","dataType":"double","value":92.1},
      {"name":"prod_concentrate_grade","dataType":"double","value":58.6},

      {"name":"crusher_status","dataType":"string","value":"运行"},
      {"name":"crusher_current","dataType":"double","value":142.5},
      {"name":"crusher_bearing_temp","dataType":"double","value":76.2},
      {"name":"mill_status","dataType":"string","value":"运行"},
      {"name":"mill_power","dataType":"double","value":1250.0},
      {"name":"mill_vibration","dataType":"double","value":2.8},
      {"name":"conveyor_status","dataType":"string","value":"运行"},
      {"name":"conveyor_speed","dataType":"double","value":2.4},
      {"name":"pump_status","dataType":"string","value":"运行"},
      {"name":"pump_flow","dataType":"double","value":320.0},
      {"name":"pump_pressure","dataType":"double","value":0.38},

      {"name":"env_dust","dataType":"double","value":1.8},
      {"name":"env_noise","dataType":"double","value":72.0},

      {"name":"overview_header_payload","dataType":"object","value":{
        "title":"选矿厂生产总览",
        "subtitle":"甲班 | 185.6t/h | 稳定运行 · 破碎机轴承温度偏高"
      }},
      {"name":"overview_alarm_rows","dataType":"array","value":[
        {"time":"14:22","tag":"CR-01","message":"破碎机轴承温度 76.2°C，接近预警值 80°C","state":"alarm"},
        {"time":"14:08","tag":"ML-02","message":"球磨机加载率 85%，建议调整给矿量","state":"warning"},
        {"time":"13:45","tag":"CV-03","message":"3#皮带跑偏 8mm，已自动调节","state":"normal"},
        {"time":"13:12","tag":"PU-04","message":"渣浆泵密封水流量偏低，请检查管路","state":"alarm"},
        {"time":"12:30","tag":"SI-05","message":"粉矿仓料位 32%，通知采矿车间补料","state":"alarm"}
      ]},
      {"name":"overview_summary_items","dataType":"array","value":[
        {"title":"生产","description":"本班产量 2480t，OEE 87.3%，运行平稳","tone":"#2196F3","count":3},
        {"title":"设备","description":"破碎机轴承温度偏高(76°C)，其余设备正常","tone":"#FFA500","count":2},
        {"title":"质量","description":"细度 92.1% · 品位 58.6% · 水分 8.2%，全部达标","tone":"#4CAF50","count":3}
      ]},
      {"name":"equip_summary_items","dataType":"array","value":[
        {"title":"破碎机","description":"电流 142.5A  轴承温度 76.2°C  状态：运行","tone":"#FFA500","count":2},
        {"title":"球磨机","description":"功率 1250kW  振动 2.8mm/s  加载率 85%","tone":"#2196F3","count":3},
        {"title":"皮带机","description":"速度 2.4m/s  跑偏已校正  料流稳定","tone":"#4CAF50","count":1},
        {"title":"渣浆泵","description":"流量 320m³/h  压力 0.38MPa  密封水偏低","tone":"#FF4444","count":2}
      ]}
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
            "type": "IndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 96,
            "properties": {
              "title": "选矿厂生产总览",
              "subtitle": "甲班 | 实时监控 | 稳定运行"
            },
            "bindingModels": [
              {"id":"bind-ov-header-title","sourceType":"tag","sourceRef":"overview_header_payload","sourcePath":"value.title","targetProperty":"title","enabled":true,"options":{"fallback":"选矿厂生产总览","valueType":"string"}},
              {"id":"bind-ov-header-subtitle","sourceType":"tag","sourceRef":"overview_header_payload","sourcePath":"value.subtitle","targetProperty":"subtitle","enabled":true,"options":{"fallback":"甲班 | 实时监控 | 稳定运行","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-throughput",
            "type": "IndustrialMetricCard",
            "x": 96, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"实时产量","value":"--","unit":"t/h","trend":"up","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-throughput","sourceType":"tag","sourceRef":"prod_throughput","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"185.6","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-oee",
            "type": "IndustrialMetricCard",
            "x": 404, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"设备综合效率","value":"--","unit":"%","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-oee","sourceType":"tag","sourceRef":"prod_oee","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"87.3","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-shift",
            "type": "IndustrialMetricCard",
            "x": 712, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"本班产量","value":"--","unit":"t","trend":"up","status":"normal","emphasis":true},
            "bindingModels": [
              {"id":"bind-ov-shift","sourceType":"tag","sourceRef":"prod_shift_actual","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"2480","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-kpi-fineness",
            "type": "IndustrialMetricCard",
            "x": 1020, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"产品细度","value":"--","unit":"-200目%","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ov-fineness","sourceType":"tag","sourceRef":"prod_fineness","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"92.1","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-alarms",
            "type": "IndustrialAlarmTable",
            "x": 96, "y": 280, "width": 800, "height": 260,
            "properties": {
              "title": "关键告警",
              "rows": [
                {"time":"14:22","tag":"CR-01","message":"破碎机轴承温度 76.2°C，接近预警值 80°C","state":"alarm"},
                {"time":"14:08","tag":"ML-02","message":"球磨机加载率 85%，建议调整给矿量","state":"warning"},
                {"time":"13:45","tag":"CV-03","message":"3#皮带跑偏 8mm，已自动调节","state":"normal"},
                {"time":"13:12","tag":"PU-04","message":"渣浆泵密封水流量偏低，请检查管路","state":"alarm"},
                {"time":"12:30","tag":"SI-05","message":"粉矿仓料位 32%，通知采矿车间补料","state":"alarm"}
              ]
            },
            "bindingModels": [
              {"id":"bind-ov-alarms","sourceType":"tag","sourceRef":"overview_alarm_rows","sourcePath":"value","targetProperty":"rows","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-status-crusher",
            "type": "IndustrialStatusCard",
            "x": 940, "y": 280, "width": 280, "height": 120,
            "properties": {"title":"破碎机","value":"运行中","status":"运行","subtitle":"电流 142.5A  温度 76.2°C","severity":"warning"},
            "bindingModels": [
              {"id":"bind-ov-crusher-status","sourceType":"tag","sourceRef":"crusher_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-status-mill",
            "type": "IndustrialStatusCard",
            "x": 940, "y": 420, "width": 280, "height": 120,
            "properties": {"title":"球磨机","value":"运行中","status":"运行","subtitle":"功率 1250kW  振动 2.8mm/s","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ov-mill-status","sourceType":"tag","sourceRef":"mill_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行中","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "ov-summary",
            "type": "IndustrialSummaryStrip",
            "x": 96, "y": 580, "width": 1124, "height": 120,
            "properties": {"items":[],"blockSpacing":16},
            "bindingModels": [
              {"id":"bind-ov-summary","sourceType":"tag","sourceRef":"overview_summary_items","sourcePath":"value","targetProperty":"items","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-equipment",
        "title": "设备监控",
        "role": "equipment-monitoring",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#1A1A2E"},
        "items": [
          {
            "id": "eq-header",
            "type": "IndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 96,
            "properties": {"title":"关键设备监控","subtitle":"破碎机 · 球磨机 · 皮带机 · 渣浆泵 | 4台在线 0台停机"},
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "eq-card-crusher",
            "type": "IndustrialStatusCard",
            "x": 96, "y": 120, "width": 400, "height": 200,
            "properties": {"title":"破碎机 CR-01","value":"运行","status":"运行","subtitle":"电流 142.5A | 轴承温度 76.2°C | 转速 980rpm","severity":"warning"},
            "bindingModels": [
              {"id":"bind-eq-crusher-status","sourceType":"tag","sourceRef":"crusher_status","sourcePath":"value","targetProperty":"status","enabled":true,"options":{"fallback":"运行","valueType":"string"}},
              {"id":"bind-eq-crusher-value","sourceType":"tag","sourceRef":"crusher_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "eq-card-mill",
            "type": "IndustrialStatusCard",
            "x": 520, "y": 120, "width": 400, "height": 200,
            "properties": {"title":"球磨机 ML-02","value":"运行","status":"运行","subtitle":"功率 1250kW | 振动 2.8mm/s | 加载率 85%","severity":"normal"},
            "bindingModels": [
              {"id":"bind-eq-mill-status","sourceType":"tag","sourceRef":"mill_status","sourcePath":"value","targetProperty":"status","enabled":true,"options":{"fallback":"运行","valueType":"string"}},
              {"id":"bind-eq-mill-value","sourceType":"tag","sourceRef":"mill_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "eq-card-conveyor",
            "type": "IndustrialStatusCard",
            "x": 96, "y": 340, "width": 400, "height": 200,
            "properties": {"title":"皮带机 CV-03","value":"运行","status":"运行","subtitle":"带速 2.4m/s | 跑偏校正 | 料流稳定","severity":"normal"},
            "bindingModels": [
              {"id":"bind-eq-conveyor-status","sourceType":"tag","sourceRef":"conveyor_status","sourcePath":"value","targetProperty":"status","enabled":true,"options":{"fallback":"运行","valueType":"string"}},
              {"id":"bind-eq-conveyor-value","sourceType":"tag","sourceRef":"conveyor_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "eq-card-pump",
            "type": "IndustrialStatusCard",
            "x": 520, "y": 340, "width": 400, "height": 200,
            "properties": {"title":"渣浆泵 PU-04","value":"运行","status":"运行","subtitle":"流量 320m³/h | 压力 0.38MPa | 密封水偏低","severity":"alarm"},
            "bindingModels": [
              {"id":"bind-eq-pump-status","sourceType":"tag","sourceRef":"pump_status","sourcePath":"value","targetProperty":"status","enabled":true,"options":{"fallback":"运行","valueType":"string"}},
              {"id":"bind-eq-pump-value","sourceType":"tag","sourceRef":"pump_status","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"运行","valueType":"string"}}
            ],
            "actionModels": []
          },
          {
            "id": "eq-summary",
            "type": "IndustrialSummaryStrip",
            "x": 96, "y": 580, "width": 824, "height": 120,
            "properties": {"items":[],"blockSpacing":16},
            "bindingModels": [
              {"id":"bind-eq-summary","sourceType":"tag","sourceRef":"equip_summary_items","sourcePath":"value","targetProperty":"items","enabled":true,"options":{"fallback":[],"valueType":"array"}}
            ],
            "actionModels": []
          }
        ]
      },
      {
        "id": "page-quality",
        "title": "质量与安全",
        "role": "quality-safety",
        "templateType": "detail",
        "width": 1920,
        "height": 1080,
        "background": {"color": "#1A1A2E"},
        "items": [
          {
            "id": "ql-header",
            "type": "IndustrialOverviewHeaderSection",
            "x": 0, "y": 0, "width": 1920, "height": 96,
            "properties": {"title":"质量与安全监控","subtitle":"产品质量 · 环境监测 · 安全合规"},
            "bindingModels": [],
            "actionModels": []
          },
          {
            "id": "ql-kpi-grade",
            "type": "IndustrialMetricCard",
            "x": 96, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"精矿品位","value":"58.6","unit":"%","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ql-grade","sourceType":"tag","sourceRef":"prod_concentrate_grade","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"58.6","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ql-kpi-fineness",
            "type": "IndustrialMetricCard",
            "x": 404, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"产品细度","value":"92.1","unit":"-200目%","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ql-fineness","sourceType":"tag","sourceRef":"prod_fineness","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"92.1","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ql-kpi-oee",
            "type": "IndustrialMetricCard",
            "x": 712, "y": 120, "width": 280, "height": 130,
            "properties": {"title":"OEE","value":"--","unit":"%","trend":"stable","status":"normal","emphasis":false},
            "bindingModels": [
              {"id":"bind-ql-oee","sourceType":"tag","sourceRef":"prod_oee","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"87.3","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ql-env-dust",
            "type": "IndustrialStatusCard",
            "x": 96, "y": 280, "width": 300, "height": 150,
            "properties": {"title":"粉尘浓度","value":"1.8 mg/m³","status":"正常","subtitle":"限值: 4.0 mg/m³ · 达标率 100%","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ql-dust","sourceType":"tag","sourceRef":"env_dust","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"1.8","valueType":"number"}}
            ],
            "actionModels": []
          },
          {
            "id": "ql-env-noise",
            "type": "IndustrialStatusCard",
            "x": 420, "y": 280, "width": 300, "height": 150,
            "properties": {"title":"噪声水平","value":"72 dB","status":"正常","subtitle":"限值: 85 dB · 达标率 100%","severity":"normal"},
            "bindingModels": [
              {"id":"bind-ql-noise","sourceType":"tag","sourceRef":"env_noise","sourcePath":"value","targetProperty":"value","enabled":true,"options":{"fallback":"72","valueType":"number"}}
            ],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
