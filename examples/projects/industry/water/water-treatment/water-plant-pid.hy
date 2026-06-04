{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "projectId": "scenario-wt-pid-01",
    "name": "水处理PID工艺监控",
    "entryPageId": "pid-main",
    "schemaVersion": "1.0.0",
    "designResolution": { "width": 1920, "height": 1080 },
    "theme": {
      "type": "dark-teal",
      "background": "#073042"
    },
    "tags": [
      { "name": "raw_water_flow", "dataType": "double", "value": 3500.0 },
      { "name": "raw_water_turbidity", "dataType": "double", "value": 25.8 },
      { "name": "raw_water_ph", "dataType": "double", "value": 7.35 },
      { "name": "coarse_screen_status", "dataType": "string", "value": "运行" },
      { "name": "fine_screen_status", "dataType": "string", "value": "运行" },
      { "name": "grit_removal_rate", "dataType": "double", "value": 85.0 },
      { "name": "primary_sludge_flow", "dataType": "double", "value": 12.5 },
      { "name": "aao_do_aerobic", "dataType": "double", "value": 2.8 },
      { "name": "aao_do_anoxic", "dataType": "double", "value": 0.3 },
      { "name": "aao_mlss", "dataType": "double", "value": 3200.0 },
      { "name": "aao_orp", "dataType": "double", "value": -150.0 },
      { "name": "blower_frequency", "dataType": "double", "value": 42.5 },
      { "name": "blower_status", "dataType": "string", "value": "运行" },
      { "name": "return_sludge_flow", "dataType": "double", "value": 1750.0 },
      { "name": "secondary_effluent_turbidity", "dataType": "double", "value": 3.5 },
      { "name": "secondary_scraper_status", "dataType": "string", "value": "运行" },
      { "name": "chlorine_residual", "dataType": "double", "value": 0.85 },
      { "name": "uv_intensity", "dataType": "double", "value": 40.0 },
      { "name": "effluent_flow", "dataType": "double", "value": 3400.0 },
      { "name": "effluent_cod", "dataType": "double", "value": 18.5 },
      { "name": "effluent_nh3n", "dataType": "double", "value": 1.2 },
      { "name": "effluent_tp", "dataType": "double", "value": 0.32 },
      { "name": "pump_inlet_1_status", "dataType": "string", "value": "运行" },
      { "name": "pump_inlet_2_status", "dataType": "string", "value": "备用" },
      { "name": "dosing_pac_flow", "dataType": "double", "value": 800.0 }
    ],
    "pages": [
      {
        "id": "pid-main",
        "title": "工艺总览",
        "templateType": "process",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#073042" },
        "items": [
          {
            "id": "wq-cod",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 140, "width": 400, "height": 44,
            "properties": { "label": "COD", "unit": "mg/L", "emphasis": false },
            "bindingModels": [
              { "id": "bm-cod-val", "sourceType": "tag", "sourceRef": "effluent_cod", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-cod-status", "sourceType": "tag", "sourceRef": "effluent_cod", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "wq-nh3n",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 192, "width": 400, "height": 44,
            "properties": { "label": "NH₃-N", "unit": "mg/L", "emphasis": false },
            "bindingModels": [
              { "id": "bm-nh3n-val", "sourceType": "tag", "sourceRef": "effluent_nh3n", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-nh3n-status", "sourceType": "tag", "sourceRef": "effluent_nh3n", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "wq-tp",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 244, "width": 400, "height": 44,
            "properties": { "label": "TP", "unit": "mg/L", "emphasis": false },
            "bindingModels": [
              { "id": "bm-tp-val", "sourceType": "tag", "sourceRef": "effluent_tp", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-tp-status", "sourceType": "tag", "sourceRef": "effluent_tp", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "wq-ph",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 296, "width": 400, "height": 44,
            "properties": { "label": "pH", "unit": "", "emphasis": false },
            "bindingModels": [
              { "id": "bm-ph-val", "sourceType": "tag", "sourceRef": "raw_water_ph", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-ph-status", "sourceType": "tag", "sourceRef": "raw_water_ph", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "wq-turb",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 348, "width": 400, "height": 44,
            "properties": { "label": "浊度", "unit": "NTU", "emphasis": false },
            "bindingModels": [
              { "id": "bm-turb-val", "sourceType": "tag", "sourceRef": "raw_water_turbidity", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-turb-status", "sourceType": "tag", "sourceRef": "raw_water_turbidity", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "eq-pump1",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 430, "width": 400, "height": 44,
            "properties": { "label": "进水泵 1#", "unit": "", "emphasis": false },
            "bindingModels": [
              { "id": "bm-pump1-val", "sourceType": "tag", "sourceRef": "pump_inlet_1_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "string" } },
              { "id": "bm-pump1-status", "sourceType": "tag", "sourceRef": "pump_inlet_1_status", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "eq-pump2",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 482, "width": 400, "height": 44,
            "properties": { "label": "进水泵 2#", "unit": "", "emphasis": false },
            "bindingModels": [
              { "id": "bm-pump2-val", "sourceType": "tag", "sourceRef": "pump_inlet_2_status", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "string" } },
              { "id": "bm-pump2-status", "sourceType": "tag", "sourceRef": "pump_inlet_2_status", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "eq-blower",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 534, "width": 400, "height": 44,
            "properties": { "label": "鼓风机频率", "unit": "Hz", "emphasis": false },
            "bindingModels": [
              { "id": "bm-blower-val", "sourceType": "tag", "sourceRef": "blower_frequency", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-blower-status", "sourceType": "tag", "sourceRef": "blower_frequency", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "eq-sludge",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 586, "width": 400, "height": 44,
            "properties": { "label": "回流污泥", "unit": "m³/h", "emphasis": false },
            "bindingModels": [
              { "id": "bm-sludge-val", "sourceType": "tag", "sourceRef": "return_sludge_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-sludge-status", "sourceType": "tag", "sourceRef": "return_sludge_flow", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          },
          {
            "id": "eq-pac",
            "type": "IndustrialLabeledValue",
            "x": 1400, "y": 638, "width": 400, "height": 44,
            "properties": { "label": "PAC 加药", "unit": "L/h", "emphasis": false },
            "bindingModels": [
              { "id": "bm-pac-val", "sourceType": "tag", "sourceRef": "dosing_pac_flow", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "---", "valueType": "double" } },
              { "id": "bm-pac-status", "sourceType": "tag", "sourceRef": "dosing_pac_flow", "sourcePath": "status", "targetProperty": "status", "enabled": true, "options": { "fallback": "normal", "valueType": "string" } }
            ]
          }
        ]
      }
    ]
  },
  "metadata": {
    "industry": "water",
    "scenario": "water-treatment",
    "description": "WT-PID-01 水处理PID工艺监控，涵盖进水、格栅、沉砂、AAO生化池、二沉池、消毒到出水的完整链路的PID闭环控制与实时监控",
    "author": "Huayan AI Generator",
    "createdAt": "2026-06-03T12:00:00Z"
  }
}
