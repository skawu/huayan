## ADDED Requirements

### Requirement: Tree selection shows FB properties
When the user selects a FunctionBlock node in the DeviceTreePanel, the FBPropertyPanel SHALL display the selected FB's event input ports, event output ports, data input ports, and data output ports.

#### Scenario: Select FunctionBlock shows event ports
- **WHEN** user clicks a FunctionBlock node in DeviceTreePanel with type "AIBlock" (which has 1 event input "EI" and 1 event output "EO")
- **THEN** FBPropertyPanel SHALL show "EI" in the event inputs list and "EO" in the event outputs list

#### Scenario: Select FunctionBlock shows data ports
- **WHEN** user clicks a FunctionBlock node in DeviceTreePanel with type "AIBlock" (which has 1 data input "PV" and 1 data output "OUT")
- **THEN** FBPropertyPanel SHALL show "PV" in the data inputs list and "OUT" in the data outputs list

#### Scenario: Select Resource shows empty property panel
- **WHEN** user clicks a Resource node (not a FunctionBlock) in DeviceTreePanel
- **THEN** FBPropertyPanel SHALL clear its display (show empty lists)

### Requirement: DeviceModel creation
The Designer SHALL provide a UI entry point to create a new DeviceModel by calling DeviceModelEditorController::newDeviceModel().

#### Scenario: Create device from toolbar
- **WHEN** user clicks "新建设备" button in the device model editing mode toolbar
- **THEN** a dialog prompts for device name, and after confirmation `deviceModelEditor.newDeviceModel(name)` is called

#### Scenario: Created device appears in tree
- **WHEN** `deviceModelEditor.newDeviceModel("PLC-01")` is called
- **THEN** the tree model SHALL show a new top-level node "PLC-01" of type "Device"

### Requirement: Validation results visible
When the user clicks "运行验证" button in ValidationErrorPanel, the validation results from DeviceModelEditorController SHALL be displayed in the three-tab panel (errors/warnings/infos).

#### Scenario: Run validation on empty device
- **WHEN** user creates a new empty device model and clicks "⟳ 运行验证"
- **THEN** ValidationErrorPanel SHALL show validation results (may include errors about no resources or no FBs, or may pass if valid)
