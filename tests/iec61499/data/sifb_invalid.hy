{
  "name": "SIFBDevice",
  "deviceId": "sifb-001",
  "description": "Test: SIFB with invalid adapterType",
  "resources": [
    {
      "name": "R1",
      "fbNetwork": {
        "name": "SIFBNet",
        "functionBlocks": [
          {
            "name": "SIFB_Bad",
            "fbType": "SERVICE_INTERFACE",
            "comment": "SIFB with unregistered adapter type",
            "adapterType": "nonexistent_protocol_v2",
            "adapterConfig": {},
            "eventInputs": [{"name": "REQ", "isInput": true}],
            "eventOutputs": [{"name": "CNF", "isInput": false}],
            "dataInputs": [
              {"name": "QI", "isInput": true, "value": true, "defaultValue": true},
              {"name": "PARAMS", "isInput": true, "value": "", "defaultValue": ""}
            ],
            "dataOutputs": [
              {"name": "QO", "isInput": false, "value": true, "defaultValue": true},
              {"name": "STATUS", "isInput": false, "value": "", "defaultValue": ""}
            ]
          },
          {
            "name": "SIFB_OK",
            "fbType": "SERVICE_INTERFACE",
            "comment": "SIFB with valid adapter type",
            "adapterType": "MQTTInputSIFB",
            "adapterConfig": {},
            "eventInputs": [],
            "eventOutputs": [{"name": "DATA_RECEIVED", "isInput": false}],
            "dataInputs": [
              {"name": "topic", "isInput": true, "value": "", "defaultValue": ""},
              {"name": "payload", "isInput": true, "value": null, "defaultValue": null}
            ],
            "dataOutputs": [
              {"name": "receivedPayload", "isInput": false, "value": null, "defaultValue": null},
              {"name": "timestamp", "isInput": false, "value": 0, "defaultValue": 0}
            ]
          }
        ],
        "eventConnections": [],
        "dataConnections": []
      }
    }
  ]
}
