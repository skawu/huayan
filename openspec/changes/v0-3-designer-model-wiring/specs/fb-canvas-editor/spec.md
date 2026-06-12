## ADDED Requirements

### Requirement: FBNetwork selection loads canvas
When the user selects an FBNetwork node in DeviceTreePanel, the FBCanvasItem SHALL load and display the FunctionBlocks and connections from that FBNetwork.

#### Scenario: Select FBNetwork shows FBs on canvas
- **WHEN** user clicks an FBNetwork node in DeviceTreePanel that contains FunctionBlocks
- **THEN** FBCanvasItem SHALL display those FunctionBlocks as FBBlockItem instances at their stored positions

#### Scenario: Select empty FBNetwork shows empty canvas
- **WHEN** user clicks an FBNetwork node in DeviceTreePanel that has no FunctionBlocks
- **THEN** FBCanvasItem SHALL display an empty canvas with no FBBlockItem instances

#### Scenario: Connections are visible on canvas
- **WHEN** user clicks an FBNetwork node that has event or data connections between FunctionBlocks
- **THEN** FBCanvasItem SHALL display ConnectionLine instances for each connection

### Requirement: FBCanvasItem uses DeviceModel data
The FBCanvasItem SHALL load its FunctionBlock and connection data from the DeviceModel's FBNetwork (via CanvasController::loadFromFBNetwork), not from independent QVariantList copies.

#### Scenario: Same data source
- **WHEN** FBCanvasItem loads from a FBNetwork in the DeviceModel
- **THEN** the number of FunctionBlocks displayed SHALL equal the number of FBs in that FBNetwork's functionBlocks list

### Requirement: FBComponentLibPanel adds FBs to canvas
When the user drags or double-clicks an FB type from FBComponentLibPanel onto the FBCanvasItem, a new FBBlockItem of that type SHALL appear on the canvas.

#### Scenario: Double-click adds FB to canvas
- **WHEN** user double-clicks "AIBlock" in FBComponentLibPanel
- **THEN** a new FBBlockItem with type "AIBlock" SHALL appear on the FBCanvasItem at a default position

### Requirement: Sidebar section display
When the user clicks "设备模型" or "FB 编辑器" in the sidebar, the section title, description, and icon SHALL display correctly.

#### Scenario: Device model section shows correct info
- **WHEN** user clicks sidebar section with key "deviceModel"
- **THEN** `sidebarSectionTitle` returns "设备模型" and `sidebarSectionDescription` returns "IEC 61499 设备模型编辑"

#### Scenario: FB editor section shows correct info
- **WHEN** user clicks sidebar section with key "fbEditor"
- **THEN** `sidebarSectionTitle` returns "FB 编辑器" and `sidebarSectionDescription` returns "功能块编排与连接"
