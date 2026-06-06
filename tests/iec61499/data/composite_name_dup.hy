{
  "name": "CompositeDevice",
  "deviceId": "composite-001",
  "description": "Test: CompositeFB with unconnected child port and duplicate FB names",
  "resources": [
    {
      "name": "R1",
      "fbNetwork": {
        "name": "CompositeNet",
        "functionBlocks": [
          {
            "name": "COMP_A",
            "fbType": "COMPOSITE",
            "comment": "Composite FB with children",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0}],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
            "children": [
              {
                "name": "Child1",
                "fbType": "BASIC",
                "comment": "Child with unconnected ports",
                "eventInputs": [{"name": "EI1", "isInput": true}],
                "eventOutputs": [{"name": "EO1", "isInput": false}],
                "dataInputs": [
                  {"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0},
                  {"name": "DI2", "isInput": true, "value": 0, "defaultValue": 0}
                ],
                "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
                "ecc": {"initialState": "START", "states": [], "transitions": []}
              }
            ],
            "eventConnections": [],
            "dataConnections": []
          },
          {
            "name": "COMP_A",
            "fbType": "BASIC",
            "comment": "Duplicate name with COMP_A above",
            "eventInputs": [{"name": "EI1", "isInput": true}],
            "eventOutputs": [{"name": "EO1", "isInput": false}],
            "dataInputs": [{"name": "DI1", "isInput": true, "value": 0, "defaultValue": 0}],
            "dataOutputs": [{"name": "DO1", "isInput": false, "value": 0, "defaultValue": 0}],
            "ecc": {"initialState": "START", "states": [], "transitions": []}
          }
        ],
        "eventConnections": [],
        "dataConnections": []
      }
    }
  ]
}
