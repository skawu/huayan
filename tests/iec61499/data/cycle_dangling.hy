{
  "name": "CycleDanglingDevice",
  "deviceId": "cycle-dangling-001",
  "description": "Test: Event cycle A->B->C->A and dangling output",
  "resources": [
    {
      "name": "R1",
      "fbNetwork": {
        "name": "CycleDanglingNet",
        "functionBlocks": [
          {
            "name": "FB_A",
            "fbType": "BASIC",
            "comment": "Part of cycle",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [
              {"name": "EO1", "isInput": false},
              {"name": "EO2", "isInput": false}
            ],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0}],
            "dataOutputs": [
              {"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0},
              {"name": "DO2", "isInput": false, "value": 0, "defaultValue": 0}
            ],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          },
          {
            "name": "FB_B",
            "fbType": "BASIC",
            "comment": "Part of cycle",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0}],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          },
          {
            "name": "FB_C",
            "fbType": "BASIC",
            "comment": "Part of cycle",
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
          },
          {
            "sourceBlock": "FB_B",
            "sourcePort": "EO1",
            "targetBlock": "FB_C",
            "targetPort": "EI1"
          },
          {
            "sourceBlock": "FB_C",
            "sourcePort": "EO1",
            "targetBlock": "FB_A",
            "targetPort": "EI1"
          }
        ],
        "dataConnections": []
      }
    }
  ]
}
