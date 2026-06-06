{
  "name": "UnconnectedInputDevice",
  "deviceId": "unconnected-001",
  "description": "Test: FB with unconnected data input port",
  "resources": [
    {
      "name": "R1",
      "fbNetwork": {
        "name": "UnconnectedInputNet",
        "functionBlocks": [
          {
            "name": "FB_A",
            "fbType": "BASIC",
            "comment": "FB with one unconnected input",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [
              {"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0},
              {"name": "DI2", "isInput": true, "value": 0, "defaultValue": 0}
            ],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          },
          {
            "name": "FB_B",
            "fbType": "BASIC",
            "comment": "FB with all inputs connected",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0}],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          }
        ],
        "eventConnections": [
          {
            "sourceBlock": "FB_A",
            "sourcePort": "EO1",
            "targetBlock": "FB_B",
            "targetPort": "EI1"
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
