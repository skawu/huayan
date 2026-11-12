{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "substation-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "power-substation",
    "description": "变电站监控场景，覆盖主变压器、GIS、母线、馈线、直流系统及综合自动化系统",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-power-substation-monitoring",
    "name": "变电站监控",
    "entryPageId": "page-substation-overview",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "tags": [
      {
        "name": "header_payload",
        "dataType": "object",
        "value": { "title": "PG-01 变电站监控", "subtitle": "110kV/35kV/10kV 主接线监控 | IEC 61850 / IEC 104" }
      },
      { "name": "voltage_110", "dataType": "double", "value": 118.5 },
      { "name": "voltage_35", "dataType": "double", "value": 36.2 },
      { "name": "voltage_10", "dataType": "double", "value": 10.3 },
      { "name": "trafo_load", "dataType": "double", "value": 68.5 },
      { "name": "trafo_oil_temp", "dataType": "double", "value": 58.1 },
      { "name": "trafo_winding_temp", "dataType": "double", "value": 62.3 },
      { "name": "bus_current_110", "dataType": "double", "value": 285 },
      { "name": "bus_current_35", "dataType": "double", "value": 620 },
      { "name": "bus_current_10", "dataType": "double", "value": 1850 },
      { "name": "frequency", "dataType": "double", "value": 50.02 },
      { "name": "power_factor", "dataType": "double", "value": 0.92 },
      { "name": "active_power", "dataType": "double", "value": 42.5 },
      { "name": "reactive_power", "dataType": "double", "value": 18.2 },
      { "name": "dc_voltage", "dataType": "double", "value": 220 },
      { "name": "dc_current", "dataType": "double", "value": 15 },
      { "name": "ups_status", "dataType": "string", "value": "正常" },
      { "name": "ups_battery_level", "dataType": "double", "value": 85 },
      { "name": "gis_pressure", "dataType": "double", "value": 0.52 },
      { "name": "feeder_1_status", "dataType": "string", "value": "运行" },
      { "name": "feeder_2_status", "dataType": "string", "value": "运行" },
      { "name": "feeder_3_status", "dataType": "string", "value": "备用" },
      { "name": "capacitor_status", "dataType": "string", "value": "运行" },
      { "name": "trafo_tap_pos", "dataType": "int", "value": 9 },
      {
        "name": "substation_alarm_rows",
        "dataType": "array",
        "value": [
          { "time": "16:22", "tag": "TRAFO-OIL", "message": "#1主变油温 58.1°C 正常", "state": "normal" },
          { "time": "16:15", "tag": "GIS-SF6", "message": "GIS SF6压力 0.52MPa 接近告警阈值", "state": "warning" },
          { "time": "16:10", "tag": "DC-VOLTAGE", "message": "直流母线电压 220V 正常", "state": "normal" },
          { "time": "16:00", "tag": "VOLTAGE-110", "message": "110kV母线电压 118.5kV 偏差+3.2% 正常", "state": "normal" }
        ]
      },
      {
        "name": "substation_summary_items",
        "dataType": "array",
        "value": [
          { "title": "主变负荷", "description": "68.5% / 额定 50MVA", "tone": "#4eb2ff" },
          { "title": "功率因数", "description": "0.92", "tone": "#20c997" },
          { "title": "频率", "description": "50.02 Hz", "tone": "#ffd43b" },
          { "title": "直流电压", "description": "220 V", "tone": "#ff6b6b" }
        ]
      }
    ],
    "pages": [
      {
        "id": "page-substation-overview",
        "title": "P3-01 变电站总览",
        "role": "substation-overview",
        "templateType": "overview",
        "width": 1920, "height": 1080,
        "background": { "color": "#0a1020" },
        "items": [
          {
            "id": "sub-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "PG-01 变电站监控", "subtitle": "110kV/35kV/10kV 主接线监控 | IEC 61850 / IEC 104", "sectionTag": "POWER-SUB-01" },
            "bindingModels": [
              { "id": "bind-header-title", "sourceType": "tag", "sourceRef": "header_payload", "sourcePath": "value.title", "targetProperty": "title", "enabled": true, "options": { "fallback": "PG-01 变电站监控", "valueType": "string" } },
              { "id": "bind-header-subtitle", "sourceType": "tag", "sourceRef": "header_payload", "sourcePath": "value.subtitle", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "110kV/35kV/10kV 主接线监控", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-voltage-110-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 280, "height": 160,
            "properties": { "title": "110kV 母线电压", "value": "118.5", "unit": "kV", "status": "normal", "trend": "稳定", "emphasis": true },
            "bindingModels": [
              { "id": "bind-voltage-110", "sourceType": "tag", "sourceRef": "voltage_110", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 118.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-voltage-35-card",
            "type": "IndustrialMetricCard",
            "x": 380, "y": 176, "width": 280, "height": 160,
            "properties": { "title": "35kV 母线电压", "value": "36.2", "unit": "kV", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-voltage-35", "sourceType": "tag", "sourceRef": "voltage_35", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 36.2, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-trafo-load-card",
            "type": "IndustrialMetricCard",
            "x": 688, "y": 176, "width": 280, "height": 160,
            "properties": { "title": "主变负荷率", "value": "68.5", "unit": "%", "status": "normal", "trend": "上升", "emphasis": true },
            "bindingModels": [
              { "id": "bind-trafo-load", "sourceType": "tag", "sourceRef": "trafo_load", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 68.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-frequency-card",
            "type": "IndustrialMetricCard",
            "x": 996, "y": 176, "width": 280, "height": 160,
            "properties": { "title": "系统频率", "value": "50.02", "unit": "Hz", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-frequency", "sourceType": "tag", "sourceRef": "frequency", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 50.02, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-power-card",
            "type": "IndustrialMetricCard",
            "x": 1304, "y": 176, "width": 280, "height": 160,
            "properties": { "title": "有功功率", "value": "42.5", "unit": "MW", "status": "normal", "trend": "上升", "emphasis": false },
            "bindingModels": [
              { "id": "bind-active-power", "sourceType": "tag", "sourceRef": "active_power", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 42.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-trafo-temp-label",
            "type": "IndustrialLabeledValue",
            "x": 72, "y": 380, "width": 260, "height": 66,
            "properties": { "label": "主变油温", "value": "58.1", "unit": "°C", "status": "normal", "emphasis": false },
            "bindingModels": [
              { "id": "bind-trafo-oil-temp", "sourceType": "tag", "sourceRef": "trafo_oil_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 58.1, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-winding-temp-label",
            "type": "IndustrialLabeledValue",
            "x": 360, "y": 380, "width": 260, "height": 66,
            "properties": { "label": "绕组温度", "value": "62.3", "unit": "°C", "status": "normal", "emphasis": false },
            "bindingModels": [
              { "id": "bind-winding-temp", "sourceType": "tag", "sourceRef": "trafo_winding_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 62.3, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-trafo-status",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 488, "width": 280, "height": 148,
            "properties": { "title": "#1 主变压器", "status": "运行", "subtitle": "50MVA / 68.5% 负荷 / 调压9档", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-trafo-status", "sourceType": "tag", "sourceRef": "trafo_load", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "50MVA / 68.5% 负荷", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-gis-status",
            "type": "IndustrialStatusCard",
            "x": 380, "y": 488, "width": 280, "height": 148,
            "properties": { "title": "GIS 组合电器", "status": "预警", "subtitle": "SF6压力 0.52MPa / 告警0.50MPa", "severity": "warning" },
            "bindingModels": [
              { "id": "bind-gis-pressure", "sourceType": "tag", "sourceRef": "gis_pressure", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "SF6压力 0.52MPa", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-ups-status",
            "type": "IndustrialStatusCard",
            "x": 688, "y": 488, "width": 280, "height": 148,
            "properties": { "title": "UPS", "status": "正常", "subtitle": "电池85% / 直流220V", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-ups-status", "sourceType": "tag", "sourceRef": "ups_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "正常", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-feeder-1-status",
            "type": "IndustrialStatusCard",
            "x": 996, "y": 488, "width": 220, "height": 148,
            "properties": { "title": "馈线 #1", "status": "运行", "subtitle": "10kV 馈线 / 额定630A", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-feeder-1", "sourceType": "tag", "sourceRef": "feeder_1_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-feeder-2-status",
            "type": "IndustrialStatusCard",
            "x": 1244, "y": 488, "width": 220, "height": 148,
            "properties": { "title": "馈线 #2", "status": "运行", "subtitle": "10kV 馈线 / 额定630A", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-feeder-2", "sourceType": "tag", "sourceRef": "feeder_2_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 680, "width": 1200, "height": 210,
            "properties": { "title": "变电站告警" },
            "bindingModels": [
              { "id": "bind-alarms", "sourceType": "tag", "sourceRef": "substation_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "sub-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 920, "width": 1300, "height": 120,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-summary", "sourceType": "tag", "sourceRef": "substation_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-open-transformer", "type": "switchPage", "title": "主变详情", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-transformer-detail" } }
            ]
          }
        ]
      },
      {
        "id": "page-transformer-detail",
        "title": "P3-02 主变详情",
        "role": "transformer-detail",
        "templateType": "detail",
        "width": 1920, "height": 1080,
        "background": { "color": "#0a1020" },
        "items": [
          {
            "id": "trafo-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "#1 主变压器详情", "subtitle": "OSFPS-Z-240000/220 | 油温 / 负荷 / 绕组温度 / 有载调压", "sectionTag": "POWER-TRAFO-01" },
            "bindingModels": [], "actionModels": []
          },
          {
            "id": "trafo-oil-temp-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "顶层油温", "value": "58.1", "unit": "°C", "status": "normal", "trend": "上升", "emphasis": true },
            "bindingModels": [
              { "id": "bind-trafo-oil-temp", "sourceType": "tag", "sourceRef": "trafo_oil_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 58.1, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-winding-temp-card",
            "type": "IndustrialMetricCard",
            "x": 440, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "绕组热点温度", "value": "62.3", "unit": "°C", "status": "normal", "trend": "上升", "emphasis": false },
            "bindingModels": [
              { "id": "bind-winding-temp", "sourceType": "tag", "sourceRef": "trafo_winding_temp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 62.3, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-load-card",
            "type": "IndustrialMetricCard",
            "x": 808, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "变压器负荷", "value": "68.5", "unit": "%", "status": "normal", "trend": "上升", "emphasis": true },
            "bindingModels": [
              { "id": "bind-load", "sourceType": "tag", "sourceRef": "trafo_load", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 68.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-voltage-card",
            "type": "IndustrialMetricCard",
            "x": 1176, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "110kV 母线电压", "value": "118.5", "unit": "kV", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-voltage", "sourceType": "tag", "sourceRef": "voltage_110", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 118.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-electrical-status",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 380, "width": 340, "height": 148,
            "properties": { "title": "电气参数", "status": "正常", "subtitle": "有功42.5MW / 无功18.2MVAr / PF 0.92", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-electrical", "sourceType": "tag", "sourceRef": "active_power", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "有功42.5MW", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-tap-status",
            "type": "IndustrialStatusCard",
            "x": 440, "y": 380, "width": 340, "height": 148,
            "properties": { "title": "有载调压", "status": "正常", "subtitle": "当前档位9 / 额定档9 / 电压118.5kV", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-tap", "sourceType": "tag", "sourceRef": "trafo_tap_pos", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "当前档位9", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-gis-card",
            "type": "IndustrialStatusCard",
            "x": 808, "y": 380, "width": 340, "height": 148,
            "properties": { "title": "GIS 断路器", "status": "预警", "subtitle": "SF6压力0.52MPa / 额定0.60MPa", "severity": "warning" },
            "bindingModels": [
              { "id": "bind-gis", "sourceType": "tag", "sourceRef": "gis_pressure", "sourcePath": "value", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "SF6压力0.52MPa", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 572, "width": 1200, "height": 240,
            "properties": { "title": "主变相关告警" },
            "bindingModels": [
              { "id": "bind-alarms", "sourceType": "tag", "sourceRef": "substation_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "trafo-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 852, "width": 1300, "height": 186,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-summary", "sourceType": "tag", "sourceRef": "substation_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-open-overview", "type": "switchPage", "title": "返回总览", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-substation-overview" } },
              { "id": "action-open-feeder", "type": "switchPage", "title": "馈线详情", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-feeder-detail" } }
            ]
          }
        ]
      },
      {
        "id": "page-feeder-detail",
        "title": "P3-03 馈线详情",
        "role": "feeder-detail",
        "templateType": "detail",
        "width": 1920, "height": 1080,
        "background": { "color": "#0a1020" },
        "items": [
          {
            "id": "feeder-header",
            "type": "HyIndustrialOverviewHeaderSection",
            "x": 48, "y": 36, "width": 1824, "height": 96,
            "properties": { "title": "10kV 馈线详情", "subtitle": "馈线负荷 / 电流 / 电压 / 电容器组运行状态", "sectionTag": "POWER-FEEDER-01" },
            "bindingModels": [], "actionModels": []
          },
          {
            "id": "feeder-current-card",
            "type": "IndustrialMetricCard",
            "x": 72, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "10kV 母线电流", "value": "1850", "unit": "A", "status": "normal", "trend": "上升", "emphasis": true },
            "bindingModels": [
              { "id": "bind-current-10", "sourceType": "tag", "sourceRef": "bus_current_10", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 1850, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-voltage-card",
            "type": "IndustrialMetricCard",
            "x": 440, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "10kV 母线电压", "value": "10.3", "unit": "kV", "status": "normal", "trend": "稳定", "emphasis": false },
            "bindingModels": [
              { "id": "bind-voltage-10", "sourceType": "tag", "sourceRef": "voltage_10", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 10.3, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-power-card",
            "type": "IndustrialMetricCard",
            "x": 808, "y": 176, "width": 340, "height": 160,
            "properties": { "title": "有功功率", "value": "42.5", "unit": "MW", "status": "normal", "trend": "上升", "emphasis": false },
            "bindingModels": [
              { "id": "bind-active-power", "sourceType": "tag", "sourceRef": "active_power", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": 42.5, "valueType": "number" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-f1-status",
            "type": "IndustrialStatusCard",
            "x": 72, "y": 380, "width": 280, "height": 148,
            "properties": { "title": "馈线 #1", "status": "运行", "subtitle": "10kV / 630A / 负荷正常", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-feeder-1", "sourceType": "tag", "sourceRef": "feeder_1_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-f2-status",
            "type": "IndustrialStatusCard",
            "x": 380, "y": 380, "width": 280, "height": 148,
            "properties": { "title": "馈线 #2", "status": "运行", "subtitle": "10kV / 500A / 负荷正常", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-feeder-2", "sourceType": "tag", "sourceRef": "feeder_2_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-f3-status",
            "type": "IndustrialStatusCard",
            "x": 688, "y": 380, "width": 280, "height": 148,
            "properties": { "title": "馈线 #3", "status": "备用", "subtitle": "10kV / 备用间隔", "severity": "info" },
            "bindingModels": [
              { "id": "bind-feeder-3", "sourceType": "tag", "sourceRef": "feeder_3_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "备用", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-capacitor-status",
            "type": "IndustrialStatusCard",
            "x": 996, "y": 380, "width": 280, "height": 148,
            "properties": { "title": "电容器组", "status": "运行", "subtitle": "TBB10-5010 / 5010kvar投入", "severity": "normal" },
            "bindingModels": [
              { "id": "bind-capacitor", "sourceType": "tag", "sourceRef": "capacitor_status", "sourcePath": "value", "targetProperty": "status", "enabled": true, "options": { "fallback": "运行", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-alarm-table",
            "type": "IndustrialAlarmTable",
            "x": 72, "y": 572, "width": 1200, "height": 240,
            "properties": { "title": "馈线告警" },
            "bindingModels": [
              { "id": "bind-alarms", "sourceType": "tag", "sourceRef": "substation_alarm_rows", "sourcePath": "value", "targetProperty": "rows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "feeder-summary-strip",
            "type": "IndustrialSummaryStrip",
            "x": 72, "y": 852, "width": 1300, "height": 186,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-summary", "sourceType": "tag", "sourceRef": "substation_summary_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-open-overview", "type": "switchPage", "title": "返回总览", "trigger": "openSummary", "enabled": true, "parameters": { "pageId": "page-substation-overview" } }
            ]
          }
        ]
      }
    ]
  }
}
