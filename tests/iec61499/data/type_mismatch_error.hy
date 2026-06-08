{
  "name": "TypeMismatchDevice",
  "deviceId": "type-mismatch-001",
  "description": "Test: EventConnection targets data port, DataConnection type mismatch",
  "resources": [
    {
      "name": "R1",
      "fbNetwork": {
        "name": "TypeMismatchNet",
        "functionBlocks": [
          {
            "name": "FB_A",
            "fbType": "BASIC",
            "comment": "Source FB with INT output",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0}],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          },
          {
            "name": "FB_B",
            "fbType": "BASIC",
            "comment": "Target FB with STRING input",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": "", "defaultValue": ""}],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": "", "defaultValue": ""}],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          }
        ],
        "eventConnections": [
          {
            "sourceBlock": "FB_A",
            "sourcePort": "EO1",
            "targetBlock": "FB_B",
            "targetPort": "DI1"
          }
        ],
        "dataConnections": [
          {
            "sourceBlock": "FB_A",
            "sourcePort": "DO1",
            "targetBlock": "FB_B",
            "targetPort": "DI1"
          }
        ]
      }
    }
  ]
}
