> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/04-development/user-manual/designer-quickstart.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan Designer Quickstart

## Prerequisites

- Build from source following the project quickstart guide
- Executable at `./build/bin/SCADADesigner`
- Qt 6.8.3 runtime libraries installed and in `LD_LIBRARY_PATH`

## Launching Designer

```bash
./build/bin/SCADADesigner
```

Designer opens with the main window showing "SCADA Designer" in the title bar. In V0.1, Designer defaults to Offline mode and does not require a remote backend connection.

## Creating and Opening .hy Projects

### Create a New Project

1. Select "File -> New Project" from the main menu
2. Enter the project name and description
3. Choose the project save path
4. Click "OK" to create the `.hy` file

### Open an Existing Project

1. Select "File -> Open Project"
2. Browse the filesystem and select a `.hy` file
3. Click "Open". Designer loads the project into the editor

The `.hy` file is Huayan's project document format (ProjectDocument). It contains structured definitions for tags, pages, components, binding models, and action models.

## Page Editor Basics

The page editor provides visual page layout:

- **Left navigation**: DesignSideNavPanel shows the page list; click to switch between pages
- **Center workspace**: DesignerWorkspacePane displays the canvas for the current page
- **Right property panel**: Shows properties of the selected component for live editing

### Page Management

- Right-click in the page list to add, rename, or delete pages
- Drag page entries to reorder them
- Each page has its own canvas and component collection

## Component Palette and Placement

The component palette is organized by category on the left side:

- **Display components**: HyGauge (gauge), HyTrend (trend), labels, indicators
- **Control components**: HyButton (button), switches, sliders
- **Layout components**: Containers, panels, splitters

### Placing a Component

1. Select the desired component from the palette
2. Drag it onto the canvas at the target position
3. Release the mouse to place it
4. Adjust position, size, and style in the right property panel

## Tag Binding to UI Components

Tag binding maps a tag value to a UI component property for real-time display.

### Binding Steps

1. Select a component on the canvas
2. In the property panel, find the "Binding" configuration area
3. Pick the target tag from the project tag list
4. Select the binding mode (e.g. `value`, `quality`, `label`)
5. Confirm. The component will now display the live tag value

The BindingEngine connects tag data sources to UI component properties automatically at Runtime load time.

## Action Configuration

Actions map UI events (like button clicks) to operations.

### Button Action Configuration

1. Select a HyButton component on the canvas
2. In the property panel, find the "Action" configuration area
3. Choose the action type:
   - **Toggle**: Switch between two values
   - **Ramp**: Increase or decrease at a fixed rate
   - **Pulse**: Output a fixed-width pulse
   - **Setpoint**: Write a setpoint value directly
4. Select the target tag (which tag the button controls)
5. Set action parameters (target value, ramp rate, etc.)

### Navigation Action

- Choose action type "Navigate"
- Select the target page
- The button will navigate to the specified page on click

The ActionExecutor writes control commands to `huayan/v1/action/{area}/{device}/{tag}` via MQTT at Runtime.

## Device Model Editing

Designer supports IEC 61499 device model editing:

- DeviceTreePanel: Three-level tree (Device -> Resource -> FBNetwork) with add/delete toolbar
- FBPropertyPanel: Tabbed property editor for Data Inputs and Data Outputs
- ValidationErrorPanel: "Run Validation" button with severity filter (error/warning/info)

## Project Save and Export

### Saving

- Press `Ctrl+S` to save the current project
- Select "File -> Save" or "Save As"
- Designer serializes the project as a `.hy` file (JSON format)

### Exporting

- Select "File -> Export" for alternative formats
- The exported `.hy` file can be loaded directly by Runtime

## Troubleshooting

| Symptom | Likely cause |
|---------|-------------|
| Designer starts with blank window | GPU/driver issue with Qt Quick; check graphics drivers |
| Cannot create new project | No write permission on the save path; try a different directory |
| Component cannot be dragged to canvas | Component palette not initialized; restart Designer |
| Component shows no value after binding | Wrong binding path or tag name mismatch; check the tag list |
