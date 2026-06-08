> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/04-development/user-manual/runtime-quickstart.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan Runtime Quickstart

## Prerequisites

- Build from source following the project quickstart guide
- Executable at `./build/bin/SCADARuntime`
- A `.hy` project file (e.g. `examples/runtime-minimal/minimal-demo.hy`)

## Launching Runtime

```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

After launch, Runtime opens the main window and loads the specified project. Without the `--project` flag, Runtime starts with an empty window. Startup logs are written to `/tmp/huayan-runtime-startup.log` for troubleshooting.

## Main UI Layout

The Runtime interface consists of these areas:

- **Top navigation bar**: Shows the project name, current page title, and connection status indicator
- **Main content area**: Renders industrial dashboard components for the current page
- **Status bar**: Displays MQTT broker connection status, data quality indicators, and system time

## Page Navigation

A project can have multiple pages. Navigation depends on project configuration:

- **Side navigation**: If configured, click page names in the sidebar to switch
- **Page links**: Actions can map button clicks to page navigation
- **Default page**: The first page in the project is shown on startup

## Component Interaction

Runtime supports these industrial display components:

- **HyGauge (Analog Gauge)**: Simulated pointer dial showing value, unit, and quality stamp. Supports configurable warning/alarm limits. Needle turns red on limit violation
- **HyTrend (Mini Trend)**: Sparkline showing the last N data points. Hover to see exact values
- **HyButton (Control Button)**: Industrial pushbutton supporting momentary and toggle modes
- **DiagnosticPanel**: Sidebar showing device connection health for MQTT, Modbus, and OPC UA data sources

## Tag Monitoring

Runtime subscribes to real-time tag data via MQTT. Data path format is `huayan/v1/tags/{area}/{device}/{tag}`. Each tag carries three attributes:

- **value**: Current numeric value (double)
- **quality**: Quality stamp (0=Good, 1=Bad, 2=Uncertain)
- **timestamp**: Data update timestamp

In Mock mode (default), Runtime generates 14 simulated tags covering gas monitoring, ventilation, drainage, and other industrial scenarios.

## Data Visualization

Dashboard cards organize tag values for display. Each card shows the tag name, current value, unit, and status color. Green indicates good data, yellow indicates stale data, and red indicates bad data or disconnected source.

## Alarm Viewing and Acknowledgment

When an alarm triggers, a floating notification bar (AlarmNotificationBar) slides in from the top, showing alarm summary and severity.

- **Alarm list panel** (AlarmListPanel): Lists all active alarms with tag name, alarm type, trigger value, threshold, severity, and trigger time
- **Acknowledge**: Click "Acknowledge" on an alarm entry. Use "Acknowledge All" for batch processing
- **Clear**: When the tag value returns to normal range, the alarm can be cleared

## Trend Chart Viewing

The full trend panel (HyTrendPanel) provides historical trend visualization:

- Preset time ranges: 1h, 6h, 24h buttons
- Custom time range: Manual start/end timestamp input
- Multi-tag comparison: Overlaid colored lines, click legend to toggle visibility
- Interaction: Drag to pan the timeline, scroll wheel to zoom
- Auto-refresh: Configurable refresh interval

Trend data is served by the history service (port 8086) via REST API.

## Connection Status Indicators

The status bar shows the MQTT broker connection state:

- **Connected**: Green indicator with broker address
- **Connecting**: Yellow blinking indicator
- **Disconnected**: Red indicator
- **Mock mode**: Blue indicator labeled "Mock"

Use `MqttDataBridge` methods `connectToBroker()` and `disconnectFromBroker()` to toggle connection at runtime.

## Troubleshooting

| Symptom | Likely cause |
|---------|-------------|
| Runtime exits immediately | Project file not found or parse error; check `--project` path |
| Cards show empty values | TagService or binding init failed; check terminal output |
| Connection stuck at "Disconnected" | MQTT broker not running or wrong address; default connects to `tcp://localhost:1883` |
| Trend chart has no data | History service not running; verify service on port 8086 |
