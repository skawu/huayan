{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "metadata": {
    "sample": "video-joint-monitoring",
    "sampleRole": "v1-scenario",
    "scenarioType": "video-joint-monitoring",
    "description": "视频联合监控与告警核验场景",
    "productVersion": "V1.0.0.0"
  },
  "project": {
    "projectId": "scenario-video-joint-monitoring",
    "name": "视频联合监控",
    "entryPageId": "page-video-joint",
    "schemaVersion": "1.0.0",
    "designResolution": {
      "width": 1920,
      "height": 1080
    },
    "tags": [
      { "name": "video_header_payload", "dataType": "object", "value": { "title": "联合视频监控", "subtitle": "视频主墙 / 告警核验 / 值守联动" } },
      { "name": "video_focus", "dataType": "string", "value": "破碎站入口" },
      { "name": "video_visible", "dataType": "bool", "value": true },
      { "name": "video_monitor_items", "dataType": "array", "value": [
        { "label": "主线 01", "value": "在线", "tone": "#20c997" },
        { "label": "料仓 A", "value": "待复核", "tone": "#ffb347" }
      ] },
      { "name": "video_alarm_rows", "dataType": "array", "value": [
        { "time": "12:04", "tag": "CAM-01", "message": "画面遮挡告警，需巡检", "state": "alarm" },
        { "time": "12:08", "tag": "CAM-03", "message": "网络链路恢复", "state": "normal" }
      ] },
      { "name": "video_joint_items", "dataType": "array", "value": [
        { "title": "调度", "description": "夜班交接完成", "tone": "#4eb2ff" },
        { "title": "告警", "description": "优先复核 CAM-01", "tone": "#ff6f6f" },
        { "title": "现场", "description": "巡检通道开放", "tone": "#20c997" },
        { "title": "值守", "description": "中控一班在线值守", "tone": "#4eb2ff" }
      ] },
      { "name": "video_ack", "dataType": "string", "value": "待确认" }
    ],
    "pages": [
      {
        "id": "page-video-joint",
        "title": "视频联合监控页",
        "role": "video-joint-monitoring",
        "templateType": "video-p0",
        "width": 1920,
        "height": 1080,
        "background": { "color": "#08111b" },
        "items": [
          {
            "id": "video-joint-header",
            "type": "HyIndustrialVideoP0HeaderSection",
            "x": 34, "y": 24, "width": 1852, "height": 88,
            "properties": { "title": "联合视频监控", "subtitle": "视频主墙 / 告警核验 / 值守联动" },
            "bindingModels": [
              { "id": "bind-video-joint-title", "sourceType": "tag", "sourceRef": "video_header_payload", "sourcePath": "value.title", "targetProperty": "title", "enabled": true, "options": { "fallback": "联合视频监控", "valueType": "string" } },
              { "id": "bind-video-joint-subtitle", "sourceType": "tag", "sourceRef": "video_header_payload", "sourcePath": "value.subtitle", "targetProperty": "subtitle", "enabled": true, "options": { "fallback": "视频主墙 / 告警核验 / 值守联动", "valueType": "string" } }
            ],
            "actionModels": []
          },
          {
            "id": "video-joint-tile",
            "type": "HyIndustrialVideoTile",
            "x": 64, "y": 144, "width": 428, "height": 272,
            "properties": { "title": "重点画面", "statusText": "在线", "footerText": "视频联动稳定", "state": "online", "visible": true },
            "bindingModels": [
              { "id": "bind-video-joint-focus", "sourceType": "tag", "sourceRef": "video_focus", "sourcePath": "value", "targetProperty": "footerText", "enabled": true, "options": { "fallback": "破碎站入口", "valueType": "string" } },
              { "id": "bind-video-joint-visible", "sourceType": "tag", "sourceRef": "video_visible", "sourcePath": "value", "targetProperty": "visible", "enabled": true, "options": { "fallback": true, "valueType": "bool" } }
            ],
            "actionModels": []
          },
          {
            "id": "video-joint-rail",
            "type": "HyIndustrialVideoP0OperationsRail",
            "x": 1544, "y": 136, "width": 312, "height": 694,
            "properties": { "monitorItems": [], "eventItems": [], "alarmRows": [] },
            "bindingModels": [
              { "id": "bind-video-joint-monitor-items", "sourceType": "tag", "sourceRef": "video_monitor_items", "sourcePath": "value", "targetProperty": "monitorItems", "enabled": true, "options": { "fallback": [], "valueType": "array" } },
              { "id": "bind-video-joint-alarm-rows", "sourceType": "tag", "sourceRef": "video_alarm_rows", "sourcePath": "value", "targetProperty": "alarmRows", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": [
              { "id": "action-video-joint-ack", "type": "writeTag", "title": "确认视频告警", "trigger": "openOperationsRail", "enabled": true, "parameters": { "tag": "video_ack", "value": "视频场景已确认" } }
            ]
          },
          {
            "id": "video-joint-band",
            "type": "HyIndustrialVideoP0JointBand",
            "x": 64, "y": 842, "width": 1792, "height": 206,
            "properties": { "items": [] },
            "bindingModels": [
              { "id": "bind-video-joint-band-items", "sourceType": "tag", "sourceRef": "video_joint_items", "sourcePath": "value", "targetProperty": "items", "enabled": true, "options": { "fallback": [], "valueType": "array" } }
            ],
            "actionModels": []
          },
          {
            "id": "video-joint-status",
            "type": "IndustrialStatusCard",
            "x": 520, "y": 144, "width": 300, "height": 140,
            "properties": { "title": "联动状态", "value": "待确认" },
            "bindingModels": [
              { "id": "bind-video-joint-status", "sourceType": "tag", "sourceRef": "video_ack", "sourcePath": "value", "targetProperty": "value", "enabled": true, "options": { "fallback": "待确认", "valueType": "string" } }
            ],
            "actionModels": []
          }
        ]
      }
    ]
  }
}
